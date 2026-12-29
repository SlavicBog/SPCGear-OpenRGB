#include "MouseLatency.h"
#include <cassert>
#include <iostream>
int main(){MouseLatency l;assert(l.take().count==0);for(unsigned j=0;j<10000;j++){for(unsigned i=30;i>0;i--)l.add(i*100);auto s=l.take();assert(s.count==30&&s.p50==1500&&s.p95==2900&&s.p99==3000&&s.peak==3000);assert(l.take().count==0);}std::cout<<"10000 windows passed\n";}
