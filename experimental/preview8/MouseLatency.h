#pragma once
#include <array>
#include <algorithm>
#include <mutex>
#include <cstdint>
// Fixed storage; one sample per attempted frame, no heap allocation.
class MouseLatency {
 std::mutex lock;
 std::array<unsigned,64> samples{};
 unsigned count=0;
public:
 struct Stats { unsigned count=0,p50=0,p95=0,p99=0,peak=0; };
 void add(unsigned us) { std::lock_guard<std::mutex> g(lock); if(count<samples.size()) samples[count++]=us; }
 Stats take() {
  std::array<unsigned,64> copy{}; unsigned n;
  { std::lock_guard<std::mutex> g(lock); n=count; std::copy_n(samples.begin(),n,copy.begin()); count=0; }
  if(!n)return {};
  std::sort(copy.begin(),copy.begin()+n);
  auto p=[&](unsigned q){return copy[(q*n+99)/100-1];};
  return {n,p(50),p(95),p(99),copy[n-1]};
 }
};
