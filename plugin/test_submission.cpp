#include "MouseSubmission.h"
#include <cassert>
#include <random>
#include <iostream>
int main(){MouseSubmission<unsigned> s; MouseSubmission<unsigned>::Frame f{}; assert(s.accept(f)); for(int i=0;i<100000;i++)assert(!s.accept(f)); s.invalidate();assert(s.accept(f));std::mt19937 rng(42);for(int i=0;i<100000;i++){auto next=f;if(rng()%2)next[rng()%8]=rng();assert(s.accept(next)==(next!=f));f=next;}std::cout<<"200000 duplicate/random checks passed\n";}
