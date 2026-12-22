#include "../core/Engine.h"
#include <chrono>
using namespace meowd;
int main(){ auto e=std::make_unique<Engine>(); e->prepare(48000); std::vector<float> L(480),R(480);
 auto T=[&](const char*n,int notes){ e->panic(); for(int i=0;i<notes;i++) e->noteOn(36+i*2,.9f); double en=0,pk=0; auto a=std::chrono::steady_clock::now(); for(int b=0;b<200;b++){ e->render(L.data(),R.data(),480); for(float x:L){en+=x*x;pk=std::max(pk,(double)std::fabs(x));} } double s=std::chrono::duration<double>(std::chrono::steady_clock::now()-a).count(); printf("%-14s voices %d cpu %.1f%% rms %.1f dB pk %.2f\n",n,e->live.voices,s/2*100,10*log10(en/96000+1e-12),pk); };
 T("init 1",1); T("init 16",16); float r[36],o[6];
 for(int m=0;m<7;m++){ algoRoutes(0,r,o); for(int i=0;i<36;i++) e->p[P_ROUTE+i]=r[i]; for(int i=0;i<6;i++){ e->p[op(i,oOut)]=o[i]; e->p[op(i,oMode)]=i%2?0:m; } T(table()[1].ch[m].c_str(),16);} 
 e->p[P_FON]=1; for(int f=0;f<9;f++){ e->p[P_FTYPE]=f; e->p[P_FRES]=1; T(table()[P_FTYPE].ch[f].c_str(),16);} }
