#pragma once
#include <algorithm>
#include <array>
#include <vector>
// Profile 1, 131 meaningful bytes. Byte 3 is a transport length on write
// and is not included in comparison. Only observed lighting fields may change.
namespace MouseConfig {
 using Profile=std::vector<unsigned char>;
 struct Layout { unsigned offset, minColors, maxColors, speedOffset; };
 constexpr Layout layout(int mode) {
  switch(mode){
   case 2:return {57,1,1,0};
   case 3:return {62,5,7,60};
   case 4:return {0,0,0,83};
   case 5:return {0,0,0,84};
   case 6:return {86,8,8,0};
   case 7:return {117,2,2,0};
   case 8:return {0,0,0,123};
   case 9:return {0,0,0,124};
   default:return {};
  }
 }
 inline bool valid(const Profile& p) {
  return p.size()==131&&p[0]==4&&p[1]==0x11&&p[2]==0&&p[54]==0x41&&p[53]<=9;
 }
 inline bool equal(const Profile& a,const Profile& b) {
  if(!valid(a)||!valid(b))return false;
  for(unsigned i=0;i<131;++i)if(i!=3&&a[i]!=b[i])return false;
  return true;
 }
 inline bool lighting(unsigned i){
  return i==53||i==56||(i>=57&&i<=82)||i==83||i==84||
         (i>=86&&i<=109)||(i>=117&&i<=124);
 }
 inline bool protectedEqual(const Profile& a,const Profile& b){
  if(!valid(a)||!valid(b))return false;
  for(unsigned i=0;i<131;++i)if(i!=3&&!lighting(i)&&a[i]!=b[i])return false;
  return true;
 }
 struct Settings {
  int mode=2;
  unsigned brightness=2,speed=1,count=0;
  std::array<unsigned,8> colors{}; // OpenRGB's 0x00BBGGRR format
 };
 inline bool encode(Profile& p,const Settings& s){
  if(!valid(p)||s.mode<0||s.mode>9)return false;
  const auto l=layout(s.mode);
  if(s.count<l.minColors||s.count>l.maxColors)return false;
  p[53]=static_cast<unsigned char>(s.mode);
  if(s.mode==2)p[56]=static_cast<unsigned char>(16*std::clamp(s.brightness,2u,4u));
  if(l.speedOffset)p[l.speedOffset]=static_cast<unsigned char>(0x40+std::clamp(s.speed,1u,3u));
  if(s.mode==3)p[61]=static_cast<unsigned char>(s.count);
  for(unsigned i=0;i<s.count;++i)
   for(unsigned j=0;j<3;++j)p[l.offset+3*i+j]=static_cast<unsigned char>(s.colors[i]>>(8*j));
  return true;
 }
 inline bool restoreLighting(Profile& p,const Profile& backup){
  if(!valid(p)||!valid(backup))return false;
  for(unsigned i=0;i<131;++i)if(lighting(i))p[i]=backup[i];
  return true;
 }
 // Transaction policy shared by the plugin and offline failure-injection tests.
 enum class Result { Unchanged, Saved, ProtectedMismatch, BackupFailed, WriteFailed, VerifyFailed };
 template<class Backup,class Write,class Read>
 Result commit(const Profile& before,const Profile& target,Backup backup,Write write,Read read){
  if(!protectedEqual(before,target))return Result::ProtectedMismatch;
  if(equal(before,target))return Result::Unchanged;
  if(!backup(before))return Result::BackupFailed;
  if(!write(target))return Result::WriteFailed;
  Profile check;
  if(!read(check)||!equal(check,target))return Result::VerifyFailed;
  return Result::Saved;
 }
}
