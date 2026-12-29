#pragma once
#include <chrono>
// Minimum spacing between frame starts; no catch-up bursts after overruns.
struct MousePacing {
 using Clock=std::chrono::steady_clock;
 using Time=Clock::time_point;
 static constexpr auto period=std::chrono::nanoseconds(33333334);
 static Time next(Time start, Time finish) { return finish >= start+period ? finish+period : start+period; }
};
