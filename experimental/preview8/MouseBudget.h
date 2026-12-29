#pragma once
#include "MousePacing.h"
#include <algorithm>
#include <chrono>
// Frame-level feedback: never truncate a frame or try to catch up.
// Reserve at least 5 ms of USB idle time after each frame. A slowly
// decaying per-report high-water estimate increases the reserve on slow buses.
struct MouseBudget {
 using Clock=MousePacing::Clock;
 using Time=MousePacing::Time;
 using Us=std::chrono::microseconds;
 unsigned highUs=3000;
 unsigned reserveUs() const { return std::clamp(2u*highUs,5000u,12000u); }
 void observe(unsigned reportUs) {
  highUs=std::max(std::min(reportUs,100000u),highUs-(highUs+31)/32);
 }
 Time next(Time start,Time finish) const {
  return std::max(MousePacing::next(start,finish),finish+Us(reserveUs()));
 }
};
