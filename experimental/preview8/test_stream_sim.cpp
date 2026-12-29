#include "MouseMailbox.h"
#include "MouseBudget.h"
#include "MousePlan.h"
#include "MouseBatch.h"
#include "MouseRate.h"
#include <cassert>
#include <iostream>
int main(){
 using namespace std::chrono;
 using Mail=MouseMailbox<unsigned>;
 Mail m; MouseBudget budget; MouseRate rate;
 Mail::Time now{},lastStart{};Mail::Frame last{},device{};bool valid=false;
 unsigned maxAge=0,sourceFrame=0;
 constexpr auto input=milliseconds(16); // simulated 62.5 Hz producer with phase drift
 auto nextProducer=now;
 for(unsigned i=0;i<300;++i){
  // At each eligible start retain only newest producer frame.
  while(nextProducer<=now){
   Mail::Frame c{};for(unsigned j=0;j<8;++j)c[j]=++sourceFrame;
   m.publish(c,nextProducer);nextProducer+=input;
  }
  assert(m.pending);
  auto item=m.take();
  const auto age=duration_cast<microseconds>(now-item.queued).count();
  assert(age>=0&&age<=16000);maxAge=std::max(maxAge,static_cast<unsigned>(age));
  if(i)assert(now-lastStart>=MousePacing::period);
  lastStart=now;
  const auto plan=MousePlan<unsigned>::make(item.colors,last,valid,true,false);
  auto r=MouseBatch::run(plan,[]{return false;},[&](auto p){
   now+=milliseconds(3);budget.observe(3000);
   if(p.command==0xd0)device.fill(p.color);else device[p.index]=p.color;return true;
  });
  assert(r.status==MouseBatch::Status::Complete&&r.reports==8&&device==item.colors);
  rate.add(true,r.reports);last=item.colors;valid=true;
  const auto next=budget.next(lastStart,now);
  assert(next==lastStart+MousePacing::period);
  assert(next-now>=microseconds(budget.reserveUs()));now=next;
 }
 const auto count=rate.take();assert(count.frames==300&&count.reports==2400);
 assert(m.publish(last,now)==Mail::Result::Duplicate&&!m.pending);
 // A failed partial frame must be repaired from scratch on restart.
 auto desired=last;for(auto& x:desired)x+=1000;
 auto p=MousePlan<unsigned>::make(desired,last,true,true,false);
 unsigned calls=0;
 auto failed=MouseBatch::run(p,[]{return false;},[&](auto q){if(calls++==3)return false;device[q.index]=q.color;return true;});
 assert(failed.status==MouseBatch::Status::Failed&&device!=desired);
 m.clear();assert(m.publish(desired,now)==Mail::Result::Queued);
 p=MousePlan<unsigned>::make(m.take().colors,{},false,true,false);
 auto repaired=MouseBatch::run(p,[]{return false;},[&](auto q){device[q.index]=q.color;return true;});
 assert(repaired.status==MouseBatch::Status::Complete&&repaired.reports==8&&device==desired);
 std::cout<<"Simulated stream: 300 full frames, 2400 reports, static idle, partial-failure full resync passed; max queue age "<<maxAge<<" us\n";
}
