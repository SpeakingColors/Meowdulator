// Prints every control, routing and sound as JSON for the manual.
#include "../core/Presets.h"
#include <iostream>
using namespace meowd; static std::string q(const std::string&s){std::string o="\"";for(char c:s){if(c=='"'||c=='\\')o+='\\';o+=c;}return o+"\"";}
int main(){const auto&t=table();std::cout<<"{\"c\":[";for(int i=0;i<NP;i++){const auto&f=t[i];std::string r;if(f.ch.empty())r=format(i,f.mn)+" to "+format(i,f.mx);else for(size_t k=0;k<f.ch.size();k++)r+=(k?", ":"")+f.ch[k];std::cout<<(i?",":"")<<"["<<q(f.id)<<","<<q(f.name)<<","<<q(r)<<","<<q(format(i,f.def))<<","<<q(f.tip)<<"]";}std::cout<<"],\"p\":[";int n=0;for(auto&p:presets())std::cout<<(n++?",":"")<<"["<<q(p.name)<<","<<q(p.cat)<<","<<q(p.tip)<<"]";std::cout<<"]}";}
