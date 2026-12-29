#include "MouseSession.h"
#include <cassert>
#include <iostream>
int main(){MouseSession s;for(unsigned i=1;i<=100000;++i)s.record((i%100)*100,20000,100,true,true,false);s.replace();s.skip();s.record(40000,40000,0,false,false,true);auto a=s.get();assert(a.n==100000&&a.p95==9400&&a.p99==9800&&a.peak==9900&&a.end95==20000&&a.jitter95==100&&a.replaced==1&&a.skipped==1&&a.errors==1&&a.overruns==1);assert(a.queue95==19500&&a.queue99==19900&&a.queuePeak==20000);s.reset();assert(s.get().n==0&&s.get().errors==0);s.record(250000,300000,0,false,true,true);assert(s.get().p99==200000&&s.get().peak==250000);std::cout<<"Session tests passed\n";}
