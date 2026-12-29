#pragma once
// Shared by the actual HID worker and failure-injection tests. A partial batch
// is never reported as a complete frame. Cancellation is checked between packets.
namespace MouseBatch {
 enum class Status { Complete, Cancelled, Failed };
 struct Result {Status status;unsigned reports;};
 template<class Plan,class Stop,class Send>
 Result run(const Plan& plan,Stop stop,Send send){
  unsigned reports=0;
  for(unsigned i=0;i<plan.count;++i){
   if(stop())return {Status::Cancelled,reports};
   if(!send(plan.packets[i]))return {Status::Failed,reports};
   ++reports;
  }
  return {Status::Complete,reports};
 }
}
