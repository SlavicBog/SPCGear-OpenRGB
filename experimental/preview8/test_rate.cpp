#include "MouseRate.h"
#include <cassert>
#include <thread>
#include <iostream>
int main(){
 MouseRate r;
 r.add(true,8);r.add(false,3);auto a=r.take();assert(a.frames==1&&a.reports==11);
 assert(r.take().reports==0);
 std::atomic<bool> done{false};std::thread t([&]{for(unsigned i=0;i<200000;++i)r.add(true,8);done=true;});
 unsigned frames=0,reports=0;
 do {a=r.take();assert(a.reports==8*a.frames);frames+=a.frames;reports+=a.reports;}while(!done);
 t.join();a=r.take();frames+=a.frames;reports+=a.reports;
 assert(frames==200000&&reports==1600000);
 std::cout<<"Rate: atomic frame/report batches and concurrent sampling passed\n";
}
