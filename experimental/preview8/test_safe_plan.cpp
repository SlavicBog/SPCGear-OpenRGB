#include "MousePlan.h"
#include <cassert>
#include <random>
#include <iostream>
int main(){std::mt19937 r(43);for(unsigned n=0;n<200000;++n){std::array<unsigned,8>a{},b{};for(auto& x:a)x=r()%4;for(auto& x:b)x=r()%4;bool valid=n%2;auto p=MousePlan<unsigned>::make(a,b,valid,true,false);unsigned changed=0;for(unsigned i=0;i<8;++i)changed+=!valid||a[i]!=b[i];bool uniform=true;for(auto x:a)uniform&=x==a[0];assert(p.count==(uniform&&changed?1:changed));for(unsigned i=0;i<p.count;++i){auto q=p.packets[i];if(q.command==0xd0){assert(uniform);b.fill(q.color);}else b[q.index]=q.color;}assert(a==b);}std::cout<<"200000 conservative planner cases passed\n";}
