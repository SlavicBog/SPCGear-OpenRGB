#include "MouseBudget.h"
#include <cassert>
#include <iostream>
int main(){
 using namespace std::chrono;
 MouseBudget b; MouseBudget::Time t{};
 for(unsigned n=0;n<1000;++n){
  for(unsigned i=0;i<8;++i)b.observe(3000);
  auto end=t+milliseconds(24), next=b.next(t,end);
  assert(next==t+MousePacing::period); t=next;
 }
 b.observe(5000); assert(b.reserveUs()==10000);
 assert(b.next(t,t+milliseconds(30))==t+milliseconds(40));
 b.observe(90000); assert(b.reserveUs()==12000);
 assert(b.next(t,t+milliseconds(90))==t+milliseconds(90)+MousePacing::period);
 for(unsigned i=0;i<300;++i)b.observe(3000);
 assert(b.reserveUs()==6000);
 assert(b.next(t,t+milliseconds(3))==t+MousePacing::period);
 std::cout<<"Budget: 1000 normal full frames, slow-bus reserve, overrun and decay passed\n";
}
