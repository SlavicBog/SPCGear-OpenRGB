#include "MouseConfig.h"
#include <cassert>
#include <iostream>
#include <random>
int main(){
 using namespace MouseConfig;
 std::mt19937 r(123);
 for(unsigned k=0;k<10000;++k){
  Profile p(131); for(auto& c:p)c=r();p[0]=4;p[1]=0x11;p[2]=0;p[53]=2;p[54]=0x41;
  for(int m=0;m<10;++m){
   Settings s;s.mode=m;s.brightness=4;s.speed=3;auto l=layout(m);
   s.count=l.minColors+(k%(l.maxColors-l.minColors+1));for(auto& c:s.colors)c=r()&0xffffff;
   auto q=p;assert(encode(q,s));assert(q[53]==m);assert(protectedEqual(p,q));
   if(l.speedOffset)assert(q[l.speedOffset]==0x43);
   if(m==2)assert(q[56]==64);
   if(m==3)assert(q[61]==s.count);
   for(unsigned i=0;i<s.count;++i)for(unsigned j=0;j<3;++j)assert(q[l.offset+3*i+j]==static_cast<unsigned char>(s.colors[i]>>(8*j)));
   auto again=q;assert(encode(again,s)&&equal(q,again));
   again[3]^=0xff;assert(equal(q,again));again[10]^=1;assert(!equal(q,again)&&!protectedEqual(q,again));
   assert(restoreLighting(q,p)&&equal(q,p));
   s.count=l.maxColors+1;assert(!encode(q,s)&&equal(q,p));
  }
 }
 std::cout<<"100000 mode encodes, round trips, restore and protected-byte checks passed\n";
}
