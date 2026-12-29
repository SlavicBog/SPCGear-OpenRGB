#include "MousePlan.h"
#include <cassert>
#include <random>
#include <iostream>
int main(){std::mt19937 rng(42);for(unsigned n=0;n<200000;++n){std::array<unsigned,8>a{},b{};for(auto& x:a)x=rng()%16;for(auto& x:b)x=rng()%16;bool valid=n%2;auto p=MousePlan<unsigned>::make(a,b,valid,true);unsigned best=0;for(unsigned i=0;i<8;++i)best+=!valid||a[i]!=b[i];for(auto x:a){unsigned cost=1;for(auto y:a)cost+=x!=y;if(cost<best)best=cost;}assert(p.count==best);for(unsigned i=0;i<p.count;++i){auto q=p.packets[i];if(q.command==0xd0)b.fill(q.color);else b[q.index]=q.color;}assert(a==b);}std::cout<<"200000 planner cases passed\n";}
