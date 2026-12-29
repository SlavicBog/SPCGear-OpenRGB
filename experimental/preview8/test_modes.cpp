#include "MouseModeState.h"
#include <cassert>
#include <iostream>
int main(){
 using A=MouseModeState::Action;
 MouseModeState s;s.sync(2);
 for(int i=0;i<10000;++i)assert(s.select(2)==A::None&&!s.due(2));
 assert(s.select(3)==A::Hardware&&s.due(3));
 assert(s.select(6)==A::Hardware&&!s.due(3)&&s.due(6));
 for(int i=0;i<10000;++i)assert(s.select(6)==A::None&&s.due(6));
 s.sync(6);assert(!s.due(6));
 assert(s.select(10)==A::Direct&&!s.due(10));
 assert(s.select(10)==A::None);
 assert(s.select(7)==A::Hardware&&s.due(7));
 assert(s.select(10)==A::Direct&&!s.due(7));
 s.sync(2);assert(s.select(2)==A::None&&!s.due(2)); // failed Direct entry
 assert(s.select(-1)==A::None&&s.select(11)==A::None&&!s.due(2));
 std::cout<<"Mode policy: native edits, debounce, stale timer, Direct and failure reset passed\n";
}
