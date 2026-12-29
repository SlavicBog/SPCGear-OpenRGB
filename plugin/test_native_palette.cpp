#include "MouseModes.h"
#include <cassert>
#include <iostream>
int main(){
 MouseConfig::Profile p(131);p[0]=4;p[1]=0x11;p[54]=0x41;p[53]=2;p[56]=48;
 for(unsigned b=55;b<125;++b)if(b!=56)p[b]=static_cast<unsigned char>(b);
 for(unsigned count=5;count<=7;++count){
  p[61]=static_cast<unsigned char>(count);
  auto modes=lixModes(p,true);assert(modes.size()==11);
  for(unsigned i=0;i<10;++i){
   const auto& m=modes[i];auto l=MouseConfig::layout(i);
   assert(m.value==int(i));assert(m.flags&MODE_FLAG_MANUAL_SAVE);assert(m.flags&MODE_FLAG_REQUIRES_ENTIRE_DEVICE);
   assert(!(m.flags&MODE_FLAG_HAS_PER_LED_COLOR));
   assert(m.color_mode==(l.maxColors?MODE_COLORS_MODE_SPECIFIC:MODE_COLORS_NONE));
   if(l.maxColors){assert(m.colors_min==l.minColors&&m.colors_max==l.maxColors);
    assert(m.colors.size()==(i==3?count:l.maxColors));
    for(unsigned j=0;j<m.colors.size();++j){auto a=l.offset+3*j;assert(m.colors[j]==ToRGBColor(p[a],p[a+1],p[a+2]));}
   }
   if(l.speedOffset)assert(m.flags&MODE_FLAG_HAS_SPEED);
  }
  assert(modes[10].name=="Direct"&&modes[10].color_mode==MODE_COLORS_PER_LED&&!(modes[10].flags&MODE_FLAG_MANUAL_SAVE));
  assert(lixModes(p,false).size()==10);
 }
 std::cout<<"Native OpenRGB header: palette counts, RGB order, Save flags and DR03 gating passed\n";
}
