// Web build: the plugin's own engine and window, compiled to WebAssembly.
#include "../ui/Ui.h"
using namespace meowd;
#define EX extern "C" __attribute__((visibility("default")))
#define IM(n) extern "C" __attribute__((import_module("env"), import_name(#n)))
IM(rr) void rr(float,float,float,float,float,uint32_t,uint32_t,float); IM(pa) void pa(const float*,int,int,uint32_t,uint32_t,float); IM(ar) void ar(float,float,float,float,float,uint32_t,float); IM(ci) void ci(float,float,float,uint32_t,uint32_t,float); IM(tx) void tx(const char*,int,float,float,float,float,int,float,int,uint32_t); IM(wd) void wd(int,float,float,float,float);
IM(hset) void hset(int,float); IM(hnote) void hnote(int,float); IM(hwheel) void hwheel(float); IM(hbend) void hbend(float); IM(hsave) void hsave(const char*,int); IM(hexp) void hexp(const char*,int,const char*,int); IM(himp) void himp(); IM(hsize) void hsize(); IM(hlink) void hlink(); IM(hpanic) void hpanic();
struct G : Gfx { void rrect(float x,float y,float w,float h,float r,Col f,Col l,float lw)override{rr(x,y,w,h,r,f,l,lw);} void path(const float*p,int n,bool c,Col f,Col l,float lw)override{pa(p,n,c,f,l,lw);} void arc(float x,float y,float r,float a,float b,Col c,float lw)override{ar(x,y,r,a,b,c,lw);} void circle(float x,float y,float r,Col f,Col l,float lw)override{ci(x,y,r,f,l,lw);} void text(const char*s,float x,float y,float w,float h,int a,float z,bool b,Col c)override{tx(s,(int)std::strlen(s),x,y,w,h,a,z,b,c);} void wood(bool r,float x,float y,float w,float h)override{wd(r,x,y,w,h);} };
static std::string blob;
struct Ho : Host { void set(int i,float v)override{hset(i,v);} void note(int n,float v)override{hnote(n,v);} void wheel(float v)override{hwheel(v);} void bend(float v)override{hbend(v);} void saveBlob(const std::string&s)override{hsave(s.data(),(int)s.size());} std::string loadBlob()override{return blob;} void exportText(const std::string&n,const std::string&s)override{hexp(n.data(),(int)n.size(),s.data(),(int)s.size());} void askImport()override{himp();} void resetSize()override{hsize();} void openLink()override{hlink();} void panic()override{hpanic();} };
static Engine* e; static Ui* u; static G g; static Ho h; static float oL[1024], oR[1024], lv[2048+32]; static std::vector<char> buf;
EX void eng_init(float sr){ e=new Engine(); e->prepare(sr); }
EX void eng_set(int i,float v){ if(i>=0&&i<NP) e->p[i]=v; }
EX void eng_note(int n,float v){ if(v>0) e->noteOn(n,v); else e->noteOff(n); }
EX void eng_ctl(int k,float v){ if(k==0)e->wheel(v); else if(k==1)e->bend(v); else if(k==2)e->panic(); else if(k==3)e->sustain(v>.5f); else e->setTempo(v); }
EX float* eng_render(int n){ e->render(oL,oR,n); return oL; } EX float* eng_r(){ return oR; }
static void pack(Live& L,bool out){ float* q=lv; auto x=[&](float& f){ if(out)*q=f; else f=*q; ++q; }; auto xi=[&](int& f){ if(out)*q=(float)f; else f=(int)*q; ++q; }; for(auto&f:L.lev)x(f); for(auto&f:L.eg)x(f); for(auto&f:L.lfo)x(f); for(auto&f:L.lanes)x(f); x(L.pkL);x(L.pkR);x(L.cut);xi(L.voices);xi(L.step);x(L.opGR);x(L.limGR);for(auto&f:L.dmGR)x(f);x(L.hz); xi(L.sw); std::memcpy(out?(void*)(lv+32):(void*)L.scope,out?(void*)L.scope:(void*)(lv+32),2048*4); }
EX float* eng_live(){ pack(e->live,true); e->live.pkL=e->live.pkR=0; return lv; }
EX int live_size(){ return 2080; } EX float* ui_live(){ return lv; } EX void ui_live_in(){ pack(u->live,false); }
EX char* mem(int n){ buf.resize((size_t)n+1); return buf.data(); }
EX void ui_init(int n,float sr){ if(n) blob.assign(buf.data(),(size_t)n); u=new Ui(h); u->webSr=sr; u->loadSettings(); u->load(0); }
EX void ui_sr(float sr){u->webSr=sr;} EX void ui_mouse(int t,float x,float y,int s,int c,int r){u->mouse(t,x,y,s,c,r);} EX void ui_scroll(float d,float x,float y){u->scroll(d,x,y);} EX int ui_key(int c){return u->key(c);} EX int ui_typing(){return u->typing();} EX int ui_tick(float d){return u->tick(d);} EX void ui_draw(){u->draw(g);} EX void ui_undo(int d){u->undo(d);} EX void ui_leave(){u->leave();} EX void ui_import(int n){u->importText(std::string(buf.data(),(size_t)n));} EX void ui_ext(int n,int on){u->extNote(n,on);} EX void ui_zoom(int z){u->zoomPct=z;} EX int np(){return NP;} EX float ui_p(int i){return u->p[i];} EX void ui_load(int i){u->load(i);} EX void ui_page(int i){u->page=i;u->dirty=true;} EX void ui_all(){for(int i=0;i<NP;++i)hset(i,u->p[i]);}
