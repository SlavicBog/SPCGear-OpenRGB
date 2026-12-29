#pragma once
#include "MouseSubmission.h"
#include <chrono>
// All access under the owner's mutex. Only the newest distinct frame is
// retained; duplicate callbacks never change its original enqueue timestamp.
template<class Color> struct MouseMailbox {
 using Clock=std::chrono::steady_clock;
 using Frame=typename MouseSubmission<Color>::Frame;
 using Time=Clock::time_point;
 enum class Result { Duplicate, Queued, Replaced };
 struct Item {Frame colors{};Time queued{};};
 MouseSubmission<Color> submission;
 bool pending=false;
 Time queued{};
 Result publish(const Frame& frame,Time now){
  if(!submission.accept(frame))return Result::Duplicate;
  const auto result=pending?Result::Replaced:Result::Queued;
  queued=now;pending=true;return result;
 }
 Item take(){pending=false;return {submission.latest,queued};}
 void clear(){pending=false;submission.invalidate();}
};
