// CPU per factory sound: six held notes, sustained part and release part.
#include "../core/Engine.h"
#include "../core/Presets.h"
#include <chrono>
using namespace meowd;
int main(int c,char**){ double sum=0; int n=0; std::vector<float> L(256),R(256); for(auto&P:presets()){ auto e=std::make_unique<Engine>(); Patch q; fromText(P.text,q.p); std::copy(q.p,q.p+NP,e->p); e->prepare(48000); for(int i=0;i<6;i++)e->noteOn(48+i*4,.8f); auto a=std::chrono::steady_clock::now(); for(int b=0;b<375;b++)e->render(L.data(),R.data(),256); double t=std::chrono::duration<double>(std::chrono::steady_clock::now()-a).count()/2*100; if(c>1)printf("%-20s %5.1f%% voices %d\n",P.name.c_str(),t,e->live.voices); sum+=t;n++; } printf("average %.2f%% of one core\n",sum/n); }
