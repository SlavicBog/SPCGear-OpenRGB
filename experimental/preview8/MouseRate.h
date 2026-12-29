#pragma once
#include <atomic>
#include <cstdint>
// Publish completed frames and successful reports together. The GUI cannot
// split the accounting of a single batch across two sampling windows.
class MouseRate {
 std::atomic<uint64_t> packed{0};
public:
 struct Counts {unsigned frames,reports;};
 void add(bool complete,unsigned reports){
  packed.fetch_add((uint64_t(complete)<<32)|reports,std::memory_order_relaxed);
 }
 Counts take(){
  const auto n=packed.exchange(0,std::memory_order_relaxed);
  return {static_cast<unsigned>(n>>32),static_cast<unsigned>(n)};
 }
};
