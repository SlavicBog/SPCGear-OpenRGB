#pragma once
#include <array>
// Prefer differential writes on ties to avoid unnecessary transient changes.
template<class Color> struct MousePlan {
 struct Packet { unsigned char command,index; Color color; };
 std::array<Packet,8> packets{}; unsigned count=0;
 static MousePlan make(const std::array<Color,8>& current,const std::array<Color,8>& last,bool valid,bool indexed,bool mixedFill=true){
  MousePlan p;
  if(!indexed){if(!valid||current[0]!=last[0])p.packets[p.count++]={0xd0,1,current[0]};return p;}
  unsigned changed=0; for(unsigned i=0;i<8;++i)changed+=!valid||current[i]!=last[i];
  if(!changed)return p;
  // A uniform fill plus overrides can only beat differential writes if
  // the base occurs at least twice. Count each distinct candidate once.
  unsigned best=changed; bool fill=false; Color base{};
  if(changed>1)for(unsigned i=0;i<8;++i){
   bool seen=false;for(unsigned j=0;j<i;++j)if(current[j]==current[i]){seen=true;break;}
   if(seen)continue;
   unsigned cost=1;for(auto c:current)cost+=c!=current[i];
   if(cost<best && (mixedFill||cost==1)){best=cost;fill=true;base=current[i];if(best==1)break;}
  }
  if(fill)p.packets[p.count++]={0xd0,1,base};
  for(unsigned i=0;i<8;++i)if(fill?current[i]!=base:(!valid||current[i]!=last[i]))p.packets[p.count++]={0xd1,static_cast<unsigned char>(i),current[i]};
  return p;
 }
};
