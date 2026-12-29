#pragma once
#include <array>
// Prefer differential writes on ties to avoid unnecessary transient changes.
template<class Color> struct MousePlan {
 struct Packet { unsigned char command,index; Color color; };
 std::array<Packet,8> packets{}; unsigned count=0;
 static MousePlan make(const std::array<Color,8>& current,const std::array<Color,8>& last,bool valid,bool indexed,bool mixedFill=true){
  MousePlan p;
  if(!indexed){if(!valid||current[0]!=last[0])p.packets[p.count++]={0xd0,1,current[0]};return p;}
  unsigned changed=0;bool uniform=true;
  for(unsigned i=0;i<8;++i){changed+=!valid||current[i]!=last[i];uniform&=current[i]==current[0];}
  if(!changed)return p;
  // Preserve differential writes on ties (a one-LED update is already optimal).
  if(uniform&&changed>1){p.packets[p.count++]={0xd0,1,current[0]};return p;}
  unsigned best=changed;bool fill=false;Color base{};
  // No mixed fill can beat one or two differential writes for a nonuniform
  // frame. Count distinct colors only if it can actually save a report.
  if(mixedFill&&changed>2)for(unsigned i=0;i<8;++i){
   bool seen=false;for(unsigned j=0;j<i;++j)if(current[j]==current[i]){seen=true;break;}
   if(seen)continue;
   unsigned cost=1;for(auto c:current)cost+=c!=current[i];
   if(cost<best){best=cost;fill=true;base=current[i];if(best==2)break;}
  }
  if(fill)p.packets[p.count++]={0xd0,1,base};
  for(unsigned i=0;i<8;++i)if(fill?current[i]!=base:(!valid||current[i]!=last[i]))p.packets[p.count++]={0xd1,static_cast<unsigned char>(i),current[i]};
  return p;
 }
};
