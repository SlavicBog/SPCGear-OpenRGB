#pragma once
#include <array>
// Called under the worker's existing mutex. Remember the most recent submission
// even after consumption, so repeated static callbacks never wake the worker.
template<class Color> struct MouseSubmission {
 using Frame=std::array<Color,8>;
 Frame latest{};
 bool valid=false;
 bool accept(const Frame& frame){if(valid && latest==frame)return false;latest=frame;valid=true;return true;}
 void invalidate(){valid=false;}
};
