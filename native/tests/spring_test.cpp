#include "../src/spring.hpp"
#include <cmath>
#include <iostream>
int main(){using namespace blossom;for(auto p:{Fast,Knob,Follow,Smooth,Soft,Settle}){Spring s;s.snap(0);for(int i=0;i<240;i++){s.step(1,1.f/60,p);if(!std::isfinite(s.x)||!std::isfinite(s.v)) return 1;}if(std::abs(s.x-1)>.0002f)return 2;Spring a,b;a.snap(0);b.snap(0);for(int i=0;i<12;i++)a.step(1,1.f/60,p);for(int i=0;i<24;i++)b.step(1,1.f/120,p);if(std::abs(a.x-b.x)>.0002f)return 3;}std::cout<<"All six spring presets passed convergence and timestep consistency tests.\n";}
