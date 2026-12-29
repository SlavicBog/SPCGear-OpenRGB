#include "MouseBatch.h"
#include "MousePlan.h"
#include <cassert>
#include <iostream>
int main(){
 using namespace MouseBatch;
 std::array<unsigned,8>a{1,2,3,4,5,6,7,8},b{};
 const auto plan=MousePlan<unsigned>::make(a,b,false,true,false);
 for(unsigned limit=0;limit<8;++limit){
  unsigned calls=0;
  auto r=run(plan,[&]{return calls==limit;},[&](auto){++calls;return true;});
  assert(r.status==Status::Cancelled&&r.reports==limit&&calls==limit);
  calls=0;r=run(plan,[]{return false;},[&](auto){return calls++!=limit;});
  assert(r.status==Status::Failed&&r.reports==limit&&calls==limit+1);
 }
 auto r=run(plan,[]{return false;},[&](auto p){b[p.index]=p.color;return true;});
 assert(r.status==Status::Complete&&r.reports==8&&a==b);
 std::cout<<"Batch: every cancellation/failure boundary and full frame passed\n";
}
