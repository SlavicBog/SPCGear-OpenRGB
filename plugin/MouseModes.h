#pragma once
#include "MouseConfig.h"
#include "RGBControllerInterface.h"
// Native OpenRGB mode metadata and color palette slots, derived from the same layout as the encoder.
inline std::vector<mode> lixModes(const MouseConfig::Profile& p,bool indexedMouse){
 std::vector<mode> modes;
  const char* names[]={"LED OFF","Colorful Streaming","Steady","Breathing","Tail","Neon","Colorful Steady","Flicker","Stars twinkle","Wave"};
  for(int i=0;i<10;i++){
   mode m{};m.color_mode=MODE_COLORS_NONE;m.name=names[i];m.value=i;
   m.flags=MODE_FLAG_REQUIRES_ENTIRE_DEVICE|MODE_FLAG_MANUAL_SAVE;
   const auto l=MouseConfig::layout(i);
   if(i==2){m.flags|=MODE_FLAG_HAS_BRIGHTNESS;m.brightness_min=2;m.brightness_max=4;m.brightness=std::clamp(unsigned(p[56]/16),2u,4u);}
   if(l.speedOffset){m.flags|=MODE_FLAG_HAS_SPEED;m.speed_min=1;m.speed_max=3;m.speed=std::clamp(int(p[l.speedOffset])-64,1,3);}
   if(l.maxColors){
    m.flags|=MODE_FLAG_HAS_MODE_SPECIFIC_COLOR;m.color_mode=MODE_COLORS_MODE_SPECIFIC;
    m.colors_min=l.minColors;m.colors_max=l.maxColors;
    const unsigned n=i==3?std::clamp(unsigned(p[61]),l.minColors,l.maxColors):l.maxColors;
    for(unsigned j=0;j<n;++j)m.colors.push_back(ToRGBColor(p[l.offset+3*j],p[l.offset+3*j+1],p[l.offset+3*j+2]));
   }
   modes.push_back(m);
  }
  if(indexedMouse){mode m{};m.name="Direct";m.value=10;m.flags=MODE_FLAG_HAS_PER_LED_COLOR;m.color_mode=MODE_COLORS_PER_LED;modes.push_back(m);}
 return modes;
}
