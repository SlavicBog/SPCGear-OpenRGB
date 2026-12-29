#include "MouseMailbox.h"
#include <cassert>
#include <iostream>
int main(){
 using M=MouseMailbox<unsigned>;using R=M::Result;using namespace std::chrono;
 M m;M::Time t{};M::Frame a{},b{},c{};b[3]=3;c[5]=7;
 assert(m.publish(a,t)==R::Queued);
 assert(m.publish(a,t+milliseconds(1))==R::Duplicate);
 assert(m.publish(b,t+milliseconds(2))==R::Replaced);
 assert(m.publish(c,t+milliseconds(3))==R::Replaced);
 assert(m.publish(c,t+milliseconds(4))==R::Duplicate);
 auto x=m.take();assert(x.colors==c&&x.queued==t+milliseconds(3)&&!m.pending);
 for(unsigned i=0;i<100000;++i)assert(m.publish(c,t)==R::Duplicate&&!m.pending);
 assert(m.publish(a,t)==R::Queued);m.clear();assert(!m.pending);
 assert(m.publish(a,t)==R::Queued);assert(m.take().colors==a);
 std::cout<<"Mailbox: coalescing, timestamps, static deduplication and reset passed\n";
}
