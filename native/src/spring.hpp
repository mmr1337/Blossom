#pragma once
#include <algorithm>
#include <cmath>
namespace blossom {
struct Preset { float w,z; };
inline constexpr Preset Fast{42,1}, Knob{44,.86f}, Follow{34,1}, Smooth{26,1}, Soft{19,1}, Settle{24,.8f};
struct Spring {
 float x=0,v=0; bool ready=false;
 void snap(float n) { x=n; v=0; ready=true; }
 float step(float goal, float dt, Preset p=Smooth) {
  if(!ready){snap(goal);return x;}
  dt=std::clamp(dt,0.f,.05f);float w=p.w,z=p.z,d=x-goal,a,b,c,e;
  if(z>=1){float k=std::exp(-w*dt);a=k*(1+w*dt);b=k*dt;c=-k*w*w*dt;e=k*(1-w*dt);}
  else{float wd=w*std::sqrt(1-z*z),k=std::exp(-z*w*dt),cs=std::cos(wd*dt),sn=std::sin(wd*dt);a=k*(cs+z*w/wd*sn);b=k*sn/wd;c=-k*w*w*sn/wd;e=k*(cs-z*w/wd*sn);}
  x=goal+a*d+b*v;v=c*d+e*v;
  if(std::abs(x-goal)<.0001f&&std::abs(v)<.0001f) snap(goal);
  return x;
 }
};
}
