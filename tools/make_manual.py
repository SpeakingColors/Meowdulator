# Builds the PDF manual from the program's own control table (tools/info.cpp) and docs/tour pictures. Needs g++ and reportlab.
import json,subprocess,sys,os,tempfile
from reportlab.platypus import *
from reportlab.lib.styles import ParagraphStyle as S
from reportlab.lib import colors
from reportlab.lib.pagesizes import A4
exe=os.path.join(tempfile.mkdtemp(),'info'); subprocess.check_call(['g++','-std=c++17','-O0','tools/info.cpp','-o',exe]); d=json.loads(subprocess.check_output([exe]))
N=colors.HexColor('#1f1f4d'); b=S('b',fontName='Helvetica',fontSize=9.5,leading=13); h=S('h',fontName='Helvetica-Bold',fontSize=17,leading=22,textColor=N,spaceBefore=8,spaceAfter=6); s=S('s',fontName='Helvetica',fontSize=8,leading=10); H=S('H',parent=s,fontName='Helvetica-Bold',textColor=colors.white)
esc=lambda x:x.replace('&','&amp;').replace('<','&lt;'); W=A4[0]-80
def table(rows,head,w): return Table([[Paragraph(x,H) for x in head]]+[[Paragraph(esc(c),s) for c in r] for r in rows],colWidths=w,repeatRows=1,style=[('BACKGROUND',(0,0),(-1,0),N),('ROWBACKGROUNDS',(0,1),(-1,-1),[colors.white,colors.HexColor('#f2f0fa')]),('VALIGN',(0,0),(-1,-1),'TOP'),('LINEBELOW',(0,0),(-1,-1),.25,colors.HexColor('#c9c6de'))])
def pic(n): return Image(f'docs/tour/{n}.png',W,W*860/1400)
c=d['c']; pick=lambda f:[(x[1],x[2],x[3],x[4]) for x in c if f(x[0])]
import re
c=[[a,b_,(r if len(r)<200 else 'See the menu'),v,t] for a,b_,r,v,t in c]
op=[(n.replace('Op 1 ',''),r,v,t) for n,r,v,t in pick(lambda i:re.match(r'o1\w',i))]
fl=[Paragraph('Meowdulator',S('t',parent=h,fontSize=30,leading=36)),Paragraph('Six operator synthesizer by Studio 87. Manual for version 0.1.',b),Spacer(1,8),pic('ops'),Spacer(1,8),Paragraph('Quick start',h)]
for x in ['Pick a sound with the arrows or on the SOUNDS page and play.','Turn <b>FM Amount</b>, <b>Attack</b> and <b>Decay</b> at the bottom left. These three change almost everything.','On the OPERATORS page, drag from one circle to another in the Patch map to connect operators. Drag the number on a cable for its depth, double click it to remove the cable, drag a circle to OUT to hear it directly.','Knobs: drag up or down, Shift for fine moves, double click to reset, mouse wheel works too. Undo takes back up to 100 changes.','Hover over anything for a second to read what it does. Bubbles can be switched off in Settings.']: fl.append(Paragraph('• '+x,b))
fl+=[Paragraph('How the sound flows',h),Paragraph('Operators (patched in any order, loops allowed) → voice filter → voice level, unison and pan → Drive → EQ → Opto → Chorus → Delay → Reverb → Upward squeeze → Multiband → safety limiter (always on, ceiling about -0.3 dB).',b),Paragraph('Recommendations',h)]
for x in ['Soft highs: give modulators a negative Key Scale so high notes do not get sharp.','Punchy bass: keep Phase on Restart, one operator at ratio 0.5 or 1 as a clean sine, and let a second pair make the attack.','Wide leads: Unison 4 to 7 with Detune around 30 to 50%, Phase on Random.','Velocity on a modulator makes hard notes brighter, which feels more alive than volume alone.','Internal oversampling is 2x. Choose High 4x in Settings for extreme Fold, Drive or feedback sounds, at about twice the CPU.']: fl.append(Paragraph('• '+x,b))
w=[80,120,60,W-260]; hd=['Control','Range','Start','What it does']
def sec(t,p,txt,rows): fl.extend([PageBreak(),Paragraph(t,h),pic(p),Spacer(1,6),Paragraph(txt,b),Spacer(1,6),table(rows,hd,w)])
sec('Operators','ops','Six identical lanes on the left (wave, mode, ratio, level, output), the patch map in the middle with a live scope below it, and the selected operator on the right.',op+pick(lambda i:i in('r11','r21','fmamt','gatk','gdec')))
sec('Shape','shape','The voice filter with a draggable curve, three envelopes with draggable points, three LFOs and the voice settings.',pick(lambda i:i[0]=='f' and i!='fmamt' or i in('uni','udet','uspr','glide','gleg','drift','bend','oct','phase','vel','vmode','poly','tune','qual','trim','vol','penv','l1p','l2c'))+pick(lambda i:re.match(r'g1|l1(sh|rt|sy|dv|md|fd)',i)))
sec('Matrix','matrix','Twelve slots: a source, an optional second source that scales it, a target and an amount. On the right every cable as a number, and the four macros.',pick(lambda i:re.match(r'm1[svda]$|mac1$',i)))
sec('Steps','steps','Hold a note or chord. The sequencer plays its pattern on what you hold, the arpeggiator picks single notes, and with both on the arp follows the rhythm of the sequencer. Motion lanes are sources on the MATRIX page.',pick(lambda i:i in('arp','amode','aoct','arate','agate','swing','latch','seq','slen','smode','ls1','s1o','s1p','s1v','s1g','n1_1')))
sec('FX','fx','Effects run in a fixed order. Each one is off when its Mix is at zero.',pick(lambda i:i[0]=='x' or i.startswith('q1')))
fl+=[PageBreak(),Paragraph('Sounds',h),pic('sounds'),Spacer(1,6),Paragraph('Your own sounds are kept in the Studio 87/Meowdulator folder of your user data. Export and Import use small text files; imports are checked and never replace anything.',b),Spacer(1,6),table([(a,k,t) for a,k,t in d['p']],['Sound','Type','About'],[130,70,W-200]),Paragraph('Privacy',h),Paragraph('Meowdulator is free and open source (AGPL-3.0). It never goes online and collects nothing. The Ko-fi button only opens your browser when you click it.',b)]
SimpleDocTemplate(sys.argv[1],pagesize=A4,leftMargin=40,rightMargin=40,topMargin=36,bottomMargin=36,title='Meowdulator manual',author='Studio 87').build(fl)
