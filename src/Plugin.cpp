#include "Plugin.h"
#include "BinaryData.h"
namespace meowd
{
static juce::AudioProcessorValueTreeState::ParameterLayout layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l; Patch q; fromText (presets()[0].text, q.p); const auto& t = table();
    for (int i = 0; i < NP; ++i)
    {
        const auto& f = t[(size_t) i]; const float def = q.p[i]; const juce::ParameterID id { f.id, 1 };
        const bool whole = f.integer || (i < P_ROUTE && (i - P_OP) % OPN == oCoarse);
        auto at = juce::AudioParameterFloatAttributes().withAutomatable (f.autom).withStringFromValueFunction ([i] (float v, int) { return juce::String (format (i, v)); }).withValueFromStringFunction ([i] (const juce::String& s) { const auto& c = table()[(size_t) i].ch; for (size_t k = 0; k < c.size(); ++k) if (s.equalsIgnoreCase (juce::String (c[k]))) return (float) k; return s.getFloatValue(); });
        l.add (std::make_unique<juce::AudioParameterFloat> (id, f.name, juce::NormalisableRange<float> (f.mn, f.mx, whole ? 1.f : 0.f), def, at));
    }
    return l;
}
Processor::Processor() : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)), apvts (*this, nullptr, "MEOWDULATOR", layout())
{
    const auto& t = table(); for (int i = 0; i < NP; ++i) { par[i] = apvts.getParameter (t[(size_t) i].id); val[i] = apvts.getRawParameterValue (t[(size_t) i].id); }
    ev.reserve (4096);
}
void Processor::prepareToPlay (double sr, int) { for (int i = 0; i < NP; ++i) engine.p[i] = get (i); engine.prepare (sr); rate = sr; setLatencySamples (engine.latency()); keys.reset(); }
void Processor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& m)
{
    juce::ScopedNoDenormals nd; const int n = b.getNumSamples(); keys.processNextMidiBuffer (m, 0, n, true);
    const int scene = juce::roundToInt (val[P_SCENE]->load()); bool jump = false; if (sceneSync.exchange (false)) lastScene = scene;
    if (scene != lastScene || melNew) { const juce::SpinLock::ScopedTryLockType l (projLock); if (l.isLocked())
    {
        if (melNew) { melNew = false; for (int k = 0; k < MELS; ++k) engine.setMel (k, melBuf[k], melCnt[k]); }
        if (scene != lastScene) { lastScene = scene; if (scene > 0 && scene <= SCENES && scOk[scene - 1]) { for (int i = 0; i < NP; ++i) if (! isGlobal (i)) { ov[i] = scVal[scene - 1][i]; ovAt[i] = val[i]->load(); ovOn[i] = true; } jump = true; sceneHit = scene; } }
    } }
    for (int i = 0; i < NP; ++i) { const float r = val[i]->load (std::memory_order_relaxed); float v = r; if (ovOn[i].load (std::memory_order_relaxed)) { if (r == ovAt[i].load (std::memory_order_relaxed)) v = ov[i].load (std::memory_order_relaxed); else ovOn[i] = false; } engine.p[i] = std::isfinite (v) ? v : table()[(size_t) i].def; }
    if (jump) engine.jump();
    if (auto* ph = getPlayHead()) if (auto ps = ph->getPosition()) { if (auto t = ps->getBpm()) engine.setTempo (*t); if (auto q = ps->getPpqPosition()) engine.setHost (ps->getIsPlaying(), *q); else engine.setHost (false, 0); }
    if (uiPanic.exchange (false)) engine.panic(); { const float w = uiWheel.exchange (-1); if (w >= 0) engine.wheel (w); if (uiBendNew.exchange (false)) engine.bend (uiBend); }
    ev.clear();
    for (const auto x : m)
    {
        const auto q = x.getMessage(); const int t = x.samplePosition, ch = q.getChannel(); if (ev.size() >= 4000) break;
        if (q.isNoteOn()) ev.push_back ({ t, 1, q.getNoteNumber(), q.getFloatVelocity(), ch }); else if (q.isNoteOff()) ev.push_back ({ t, 0, q.getNoteNumber(), 0, ch });
        else if (q.isSustainPedalOn()) ev.push_back ({ t, 2, 0, 1 }); else if (q.isSustainPedalOff()) ev.push_back ({ t, 2, 0, 0 });
        else if (q.isControllerOfType (1)) ev.push_back ({ t, 3, 0, q.getControllerValue() / 127.f });
        else if (q.isChannelPressure()) ev.push_back ({ t, 4, 0, q.getChannelPressureValue() / 127.f, ch }); else if (q.isAftertouch()) ev.push_back ({ t, 4, 0, q.getAfterTouchValue() / 127.f });
        else if (q.isPitchWheel()) ev.push_back ({ t, 5, 0, juce::jlimit (-1.f, 1.f, (q.getPitchWheelValue() - 8192) / 8191.f), ch });
        else if (q.isController() && (q.getControllerNumber() == 6 || q.getControllerNumber() == 100 || q.getControllerNumber() == 101)) ev.push_back ({ t, 8, q.getControllerNumber(), (float) q.getControllerValue(), ch });
        else if (q.isControllerOfType (74)) ev.push_back ({ t, 7, 0, q.getControllerValue() / 127.f, ch });
        else if (q.isAllNotesOff() || q.isAllSoundOff()) ev.push_back ({ t, 6, 0, 0 });
    }
    if (b.getNumChannels() < 2) { b.clear(); return; }
    engine.guard = ! isNonRealtime(); engine.render (b.getWritePointer (0), b.getWritePointer (1), n, ev.data(), (int) ev.size()); for (int c = 2; c < b.getNumChannels(); ++c) b.clear (c, 0, n);
    if (snapWanted.load()) { const juce::SpinLock::ScopedTryLockType l (snapLock); if (l.isLocked()) { snapWanted = false; snap = engine.live; engine.live.pkL = engine.live.pkR = 0; } }
}
void Processor::setProject (const std::string& t)   // scenes and own melodies, from the window or a saved project
{
    Project n; n.read (t); proj = n.text(); auto v = std::make_unique<float[]> ((size_t) (SCENES * NP)); for (int i = 0; i < NP; ++i) for (int k = 0; k < SCENES; ++k) v[(size_t) (k * NP + i)] = table()[(size_t) i].def; for (int k = 0; k < SCENES; ++k) if (! n.sc[k].text.empty()) fromText (n.sc[k].text, v.get() + k * NP);
    { const juce::SpinLock::ScopedLockType l (projLock); for (int k = 0; k < SCENES; ++k) { scOk[k] = ! n.sc[k].text.empty(); std::copy (v.get() + k * NP, v.get() + (k + 1) * NP, scVal[k]); } for (int k = 0; k < MELS; ++k) { melCnt[k] = (int) n.mel[k].size(); std::copy (n.mel[k].begin(), n.mel[k].end(), melBuf[k]); } melNew = true; }
    pj = n;
}
void Processor::nameScene() { const int s = sceneHit.exchange (0); if (s < 1 || s > SCENES) return; soundName = juce::String (pj.sc[s - 1].name); soundId = -1; edited = false; const auto& l = presets(); for (size_t i = 0; i < l.size(); ++i) if (l[i].name == pj.sc[s - 1].name) soundId = (int) i; }
void Processor::getStateInformation (juce::MemoryBlock& d)
{
    nameScene();
    juce::XmlElement x ("MEOWDULATOR"); x.setAttribute ("version", 2); x.setAttribute ("sound", soundName); x.setAttribute ("soundId", soundId); x.setAttribute ("edited", edited); x.setAttribute ("width", editorW); const auto& t = table();
    x.setAttribute ("project", juce::String (proj)); for (int i = 0; i < NP; ++i) x.setAttribute (juce::String (t[(size_t) i].id), (double) get (i)); copyXmlToBinary (x, d);   // every value by name, so later versions can still read it
}
void Processor::setStateInformation (const void* d, int n)
{
    auto x = getXmlFromBinary (d, n); if (x == nullptr || ! x->hasTagName ("MEOWDULATOR")) return; const auto& t = table();
    std::vector<float> in ((size_t) NP); for (int i = 0; i < NP; ++i) in[(size_t) i] = i == P_PLAY ? 0.f : clampP (i, (float) x->getDoubleAttribute (juce::String (t[(size_t) i].id), t[(size_t) i].def)); oldReverb (in.data(), x->hasAttribute ("shwet"), x->hasAttribute ("xrshim")); if (x->getIntAttribute ("version") < 2) oldUnison (in.data()); if (! x->hasAttribute ("xdmmk")) oldPaw (in.data());
    for (int i = 0; i < NP; ++i) { const float v = in[(size_t) i]; ovOn[i] = false; if (par[i] != nullptr) par[i]->setValueNotifyingHost (par[i]->convertTo0to1 (v)); }
    sceneSync = true; sceneHit = 0; setProject (x->getStringAttribute ("project").toStdString());
    soundName = x->getStringAttribute ("sound", "Purr Piano").substring (0, 40); soundId = x->getIntAttribute ("soundId", -1); edited = x->getBoolAttribute ("edited"); editorW = x->getIntAttribute ("width");
}

struct JGfx : Gfx
{
    juce::Graphics& g; juce::Typeface::Ptr a, b; juce::Image &wl, &wr;
    JGfx (juce::Graphics& x, juce::Typeface::Ptr m, juce::Typeface::Ptr s, juce::Image& l, juce::Image& r) : g (x), a (m), b (s), wl (l), wr (r) {}
    static bool vis (Col c) { return (c >> 24) != 0; } bool out (float x, float y, float w, float h) { return ! g.clipRegionIntersects (juce::Rectangle<float> (x, y, w, h).expanded (4).getSmallestIntegerContainer()); }
    void rrect (float x, float y, float w, float h, float r, Col f, Col l, float lw) override { if (w <= 0 || h <= 0 || out (x, y, w, h)) return; if (vis (l)) { x += .5f; y += .5f; w -= 1; h -= 1; } r = std::min ({ r, w / 2, h / 2 }); if (vis (f)) { g.setColour (juce::Colour (f)); if (r > 0) g.fillRoundedRectangle (x, y, w, h, r); else g.fillRect (juce::Rectangle<float> (x, y, w, h)); } if (vis (l) && lw > 0) { g.setColour (juce::Colour (l)); g.drawRoundedRectangle (x, y, w, h, std::max (r, .01f), lw); } }
    void path (const float* p, int n, bool c, Col f, Col l, float lw) override { if (n < 2) return; float x0 = p[0], x1 = p[0], y0 = p[1], y1 = p[1]; for (int i = 1; i < n; ++i) { x0 = std::min (x0, p[i * 2]); x1 = std::max (x1, p[i * 2]); y0 = std::min (y0, p[i * 2 + 1]); y1 = std::max (y1, p[i * 2 + 1]); } if (out (x0, y0, x1 - x0, y1 - y0)) return; juce::Path q; q.startNewSubPath (p[0], p[1]); for (int i = 1; i < n; ++i) q.lineTo (p[i * 2], p[i * 2 + 1]); if (c) q.closeSubPath(); if (vis (f)) { g.setColour (juce::Colour (f)); g.fillPath (q); } if (vis (l) && lw > 0) { g.setColour (juce::Colour (l)); g.strokePath (q, juce::PathStrokeType (lw, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); } }
    void arc (float x, float y, float r, float s, float e, Col c, float lw) override { if (out (x - r, y - r, r * 2, r * 2)) return; juce::Path q; q.addCentredArc (x, y, r, r, 0, s, e, true); g.setColour (juce::Colour (c)); g.strokePath (q, juce::PathStrokeType (lw, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
    void circle (float x, float y, float r, Col f, Col l, float lw) override { if (out (x - r, y - r, r * 2, r * 2)) return; if (vis (f)) { g.setColour (juce::Colour (f)); g.fillEllipse (x - r, y - r, r * 2, r * 2); } if (vis (l) && lw > 0) { g.setColour (juce::Colour (l)); g.drawEllipse (x - r, y - r, r * 2, r * 2, lw); } }
    void text (const char* s, float x, float y, float w, float h, int al_, float z, bool bold, Col c) override
    {
        if (out (x, y, w, h) || ! *s) return; auto fo = juce::Font (juce::FontOptions (bold ? b : a).withPointHeight (z)); g.setColour (juce::Colour (c)); const juce::String t (s); float tw = juce::GlyphArrangement::getStringWidth (fo, t);
        if (tw > w && w > 4) { fo.setHorizontalScale (w / tw); tw = w; } juce::GlyphArrangement ga; ga.addLineOfText (fo, t, al_ < 0 ? x : al_ ? x + w - tw : x + (w - tw) / 2, y + h / 2 + z * .35f); ga.draw (g);
    }
    void wood (bool r, float x, float y, float w, float h) override { if (! out (x, y, w, h)) g.drawImage (r ? wr : wl, juce::Rectangle<float> (x, y, w, h)); }
};

class Editor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private Host, private juce::Timer
{
public:
    explicit Editor (Processor& q) : AudioProcessorEditor (q), pr (q), ui (*this)
    {
        med = juce::Typeface::createSystemTypefaceFor (BinaryData::BarlowCondensedMedium_ttf, BinaryData::BarlowCondensedMedium_ttfSize); semi = juce::Typeface::createSystemTypefaceFor (BinaryData::BarlowCondensedSemiBold_ttf, BinaryData::BarlowCondensedSemiBold_ttfSize);
        wl = juce::ImageFileFormat::loadFrom (BinaryData::woodleft_jpg, (size_t) BinaryData::woodleft_jpgSize); wr = juce::ImageFileFormat::loadFrom (BinaryData::woodright_jpg, (size_t) BinaryData::woodright_jpgSize);
        ui.loadSettings(); pull(); ui.curName = pr.soundName.toStdString(); ui.cur = pr.soundId; ui.edited = pr.edited; setOpaque (true); setWantsKeyboardFocus (true); setMouseClickGrabsKeyboardFocus (true);
        border = std::make_unique<juce::ResizableBorderComponent> (this, getConstrainer()); setResizable (true, false); getConstrainer()->setFixedAspectRatio (ui.winW() / ui.winH()); setResizeLimits (700, 430, 2800, 1720); addAndMakeVisible (*border); border->setBorderThickness (juce::BorderSize<int> (5)); const int w = pr.editorW >= 700 && pr.editorW <= 2800 ? pr.editorW : defW(); shapeW = ui.winW(); setSize (w, juce::roundToInt (w * ui.winH() / ui.winW())); ready = true; startTimerHz (30);
    }
    ~Editor() override { stopTimer(); for (int k = 0; k < 128; ++k) if (comp[k]) pr.keys.noteOff (1, k, 0); }
    void paint (juce::Graphics& g) override { const float s = (float) getWidth() / ui.winW(); g.addTransform (juce::AffineTransform::scale (s)); g.setImageResamplingQuality (juce::Graphics::mediumResamplingQuality); JGfx x (g, med, semi, wl, wr); ui.zoomPct = juce::roundToInt (s * 100); ui.draw (x); }
    void resized() override { border->setBounds (getLocalBounds()); if (ready) pr.editorW = getWidth(); }
    void mouseMove (const juce::MouseEvent& e) override { ev (0, e); } void mouseDown (const juce::MouseEvent& e) override { grabKeyboardFocus(); ev (1, e); } void mouseDrag (const juce::MouseEvent& e) override { ev (3, e); } void mouseUp (const juce::MouseEvent& e) override { ev (2, e); } void mouseExit (const juce::MouseEvent&) override { ui.leave(); }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override { const float s = ui.winW() / (float) getWidth(); const float d = w.deltaY * (w.isReversed ? -1.f : 1.f); if (d != 0) { ui.scroll (juce::jlimit (-2.f, 2.f, d * 5), e.position.x * s, e.position.y * s); after(); } }
    bool keyPressed (const juce::KeyPress& k) override
    {
        if (k.getModifiers().isCommandDown()) { if (k.getKeyCode() == 'Z' || k.getKeyCode() == 'z') { ui.undo (k.getModifiers().isShiftDown() ? 1 : -1); after(); return true; } return false; }
        if (ui.typing()) { const int c = k == juce::KeyPress::backspaceKey ? 8 : k == juce::KeyPress::returnKey ? 13 : k == juce::KeyPress::escapeKey ? 27 : (int) k.getTextCharacter(); const bool r = c > 0 && ui.key (c); after(); return r; }
        return false;
    }
private:
    Processor& pr; Ui ui; juce::Typeface::Ptr med, semi; juce::Image wl, wr; std::unique_ptr<juce::ResizableBorderComponent> border; std::unique_ptr<juce::FileChooser> chooser; bool ready = false; bool comp[128] {}; bool held[NP] {};
    int defW() const { if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) { const auto a = d->userArea; return juce::jlimit (700, (int) ui.winW(), std::min ((int) (a.getWidth() * .92), (int) ((a.getHeight() * .88) * ui.winW() / ui.winH()))); } return 1200; }
    void ev (int t, const juce::MouseEvent& e) { const float s = ui.winW() / (float) getWidth(); ui.mouse (t, e.position.x * s, e.position.y * s, e.mods.isShiftDown(), e.getNumberOfClicks() == 2 ? 2 : 1, e.mods.isRightButtonDown()); after(); }
    void fit()   // the extra large text has a slightly larger window
    {
        if (std::fabs (ui.winW() - shapeW) < .5f) return; const float k = ui.winW() / shapeW; shapeW = ui.winW(); getConstrainer()->setFixedAspectRatio (ui.winW() / ui.winH()); const int w = juce::jlimit (700, 2800, juce::roundToInt (getWidth() * k));
        juce::Component::SafePointer<Editor> me (this); juce::MessageManager::callAsync ([me, w] { if (me != nullptr) me->setSize (w, juce::roundToInt (w * me->ui.winH() / me->ui.winW())); });
    }
    float shapeW = Ui::W;
    void after() { fit(); pr.soundName = juce::String (ui.curName); pr.soundId = ui.cur; pr.edited = ui.edited; repaint(); }
    bool pull() { bool ch = false; for (int i = 0; i < NP; ++i) { const float v = pr.get (i); if (std::fabs (v - ui.p[i]) > 1e-6f) { ui.p[i] = v; ch = true; } } return ch; }
    void timerCallback() override
    {
        if (! isShowing()) return; if (auto* pe = getPeer()) if (pe->isMinimised()) return;   // no drawing when nobody can see it
        ui.webSr = (float) pr.rate.load(); pr.nameScene(); bool d = pull(); if (ui.curName != pr.soundName.toStdString()) { ui.curName = pr.soundName.toStdString(); ui.cur = pr.soundId; ui.edited = pr.edited; d = true; }
        { const juce::SpinLock::ScopedLockType l (pr.snapLock); ui.live = pr.snap; pr.snapWanted = true; } for (int n = 0; n < 128; ++n) { const bool o = pr.keys.isNoteOnForChannels (0xffff, n); if (o != lit[n]) { lit[n] = o; ui.extNote (n, o); d = true; } }
        const bool quiet = ui.live.voices == 0 && ui.live.pkL < 1e-6f; if (ui.tick (1 / 30.f) || d) { repaint(); idle = 0; return; } idle = quiet ? idle + 1 : 0; if (idle > 45) return;   // still for a while: stop animating
        const float s = (float) getWidth() / ui.winW(), sx = s * ui.kx(), sy = s * ui.ky(); for (auto& r : ui.dyn) repaint (juce::Rectangle<float> (r.x * sx, r.y * sy, r.w * sx, r.h * sy).getSmallestIntegerContainer().expanded (1));
    }
    bool lit[128] {}; int idle = 0;
    // ----- Host -----
    void begin (int i) override { if (! held[i]) { held[i] = true; pr.par[i]->beginChangeGesture(); } } void end (int i) override { if (held[i]) { held[i] = false; pr.par[i]->endChangeGesture(); } }
    void set (int i, float v) override { pr.take (i); pr.par[i]->setValueNotifyingHost (pr.par[i]->convertTo0to1 (v)); }
    void note (int n, float v) override { comp[n] = v > 0; if (v > 0) pr.keys.noteOn (1, n, v); else pr.keys.noteOff (1, n, 0); } void wheel (float v) override { pr.uiWheel = v; } void bend (float v) override { pr.uiBend = v; pr.uiBendNew = true; } void panic() override { pr.uiPanic = true; pr.keys.allNotesOff (0); }
    bool hasProject() const override { return true; } std::string loadProject() override { return pr.project(); } void saveProject (const std::string& s) override { pr.setProject (s); }
    static juce::File folder() { return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile (
       #if JUCE_MAC
        "Application Support/"
       #endif
        "Studio 87/Meowdulator"); }
    void saveBlob (const std::string& s) override { auto f = folder().getChildFile ("sounds.txt"); if (folder().createDirectory().wasOk()) f.replaceWithText (juce::String::fromUTF8 (s.data(), (int) s.size())); } std::string loadBlob() override { auto f = folder().getChildFile ("sounds.txt"); return f.existsAsFile() && f.getSize() < 32000000 ? f.loadFileAsString().toStdString() : std::string(); }
    void exportText (const std::string& n, const std::string& s) override { chooser = std::make_unique<juce::FileChooser> ("Export", juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile (juce::File::createLegalFileName (juce::String (n)) + ".meow.txt"), "*.txt"); const juce::String t (s); chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [t] (const juce::FileChooser& c) { if (c.getResult() != juce::File()) c.getResult().replaceWithText (t); }); }
    static bool readable (const juce::File& f) { return f.existsAsFile() && f.getSize() > 0 && f.getSize() < 32000000 && f.hasFileExtension ("syx;dx7x;op6program;op6lib;op6all;scl;txt;dx7;bin"); }
    void take (const juce::Array<juce::File>& l) { int n = 0; for (auto& f : l) { if (! readable (f) || n >= 64) continue; ++n; juce::MemoryBlock m; if (f.loadFileAsData (m)) ui.importData (std::string ((const char*) m.getData(), m.getSize())); } if (n == 0) ui.importData ("x"); after(); }
    bool isInterestedInFileDrag (const juce::StringArray& l) override { for (auto& s : l) if (readable (juce::File (s))) return true; return false; } void filesDropped (const juce::StringArray& l, int, int) override { juce::Array<juce::File> a; for (auto& s : l) a.add (juce::File (s)); take (a); }
    void askImport() override { chooser = std::make_unique<juce::FileChooser> ("Import sounds", juce::File::getSpecialLocation (juce::File::userDocumentsDirectory), "*.syx;*.op6program;*.op6lib;*.dx7x;*.op6all;*.scl;*.dx7;*.bin;*.txt"); juce::Component::SafePointer<Editor> me (this); chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::canSelectMultipleItems, [me] (const juce::FileChooser& c) { if (me != nullptr && c.getResults().size() > 0) me->take (c.getResults()); }); }
    void resetSize() override { const int w = defW(); juce::Component::SafePointer<Editor> me (this); juce::MessageManager::callAsync ([me, w] { if (me != nullptr) me->setSize (w, juce::roundToInt (w * me->ui.winH() / me->ui.winW())); }); } void openLink() override { juce::URL ("https://ko-fi.com/studio87").launchInDefaultBrowser(); } void openGitHub() override { studio87link::openGitHub ("Meowdulator"); } bool openUpdater() override { return studio87link::openUpdater ("Meowdulator", false); }
};
juce::AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new meowd::Processor(); }
