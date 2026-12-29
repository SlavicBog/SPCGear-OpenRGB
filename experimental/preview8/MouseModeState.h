#pragma once
// GUI-thread policy for mode selection. A native Save is explicit; repeated
// UpdateMode notifications (palette edits) never arm another automatic write.
struct MouseModeState {
 enum class Action { None, Direct, Hardware };
 int observed=2;
 bool pending=false;
 void sync(int mode){observed=mode;pending=false;}
 Action select(int mode){
  if(mode<0||mode>10||mode==observed)return Action::None;
  observed=mode;pending=mode<10;
  return pending?Action::Hardware:Action::Direct;
 }
 bool due(int active) const {return pending&&active==observed&&active>=0&&active<10;}
};
