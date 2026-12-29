#include "MouseSubmission.h"
#include "MouseSession.h"
#include "MousePlan.h"
#include "MouseBudget.h"
#include "MouseConfig.h"
#include "MouseModeState.h"
#include "MouseModes.h"
#include <QStringList>
#include <QInputDialog>
// SPDX-License-Identifier: GPL-2.0-only
// Keyboard protocol and Endorfy LED slot mapping adapted from the OpenRGB
// EVisionV2KeyboardController by Le Philousophe (25 Dec 2022), GPL-2.0-only.
// Upstream: https://gitlab.com/CalcProgrammer1/OpenRGB
// Reference revision: 6eac59cea47a2f5cfb5da0d00d6cb7793905807b.
// Modified for SPC Gear GK650K during this project, December 2026:
// HID detection, bounded query/response handling, calibrated ANSI layout,
// virtual controller integration, refresh scheduling and worker logic.
// See THIRD_PARTY.md for the full acknowledgement and reference provenance.
#include "OpenRGBPluginInterface.h"
#include <hidapi.h>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <winioctl.h>
#include <hidsdi.h>
#include <QTimer>
#include <QCheckBox>
#include <QSignalBlocker>
#include <QElapsedTimer>
#include <cmath>
#include <QComboBox>
#include <QSettings>
#include <QPushButton>
#include <QVBoxLayout>
#include <QColorDialog>
#include <QFile>
#include <QStandardPaths>
#include <QDir>
#include <QThread>
#include <QCoreApplication>
#include <QEventLoop>
#include <atomic>
#include <condition_variable>
#include <chrono>
#include <QSaveFile>
#include <QSpinBox>
#include <thread>
#include <array>
#include <mutex>
#include <algorithm>
#include <cctype>
#include "MousePacing.h"
#include "MouseLatency.h"

static constexpr unsigned hardwareSlots[] = {0, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 76, 80, 81, 82, 84, 86, 87, 88, 89, 90, 91, 92, 93, 94, 95, 97, 99, 101, 102, 103, 104, 105, 106, 107, 111, 115, 116, 117, 118, 119, 120, 121, 123, 124};
static const char* const keyNames[] = {
 "Esc",
 "F1",
 "F2",
 "F3",
 "F4",
 "F5",
 "F6",
 "F7",
 "F8",
 "F9",
 "F10",
 "F11",
 "F12",
 "PrtSc",
 "ScrLk",
 "Pause",
 "` / ~",
 "1",
 "2",
 "3",
 "4",
 "5",
 "6",
 "7",
 "8",
 "9",
 "0",
 "-",
 "=",
 "Backspace",
 "Ins",
 "Home",
 "PgUp",
 "Num Lock",
 "Numpad /",
 "Numpad *",
 "Numpad -",
 "Tab",
 "q",
 "w",
 "e",
 "r",
 "t",
 "y",
 "u",
 "i",
 "o",
 "p",
 "[",
 "]",
 "\\",
 "Del",
 "End",
 "PgDn",
 "Numpad7",
 "Numpad8",
 "Numpad9",
 "Numpad+",
 "Caps Lock",
 "a",
 "s",
 "d",
 "f",
 "g",
 "h",
 "j",
 "k",
 "l",
 ";",
 "'",
 "Enter",
 "Numpad4",
 "Numpad5",
 "Numpad6",
 "Left Shift",
 "z",
 "x",
 "c",
 "v",
 "b",
 "n",
 "m",
 ",",
 ".",
 "/",
 "Right Shift",
 "ArrowUp",
 "Numpad1",
 "Numpad2",
 "Numpad3",
 "NumpadEnter",
 "Left Ctrl",
 "Left Win",
 "Left Alt",
 "Space",
 "Right Alt",
 "Lighting Function",
 "Fn",
 "Right Ctrl",
 "LeftArrow",
 "DownArrow",
 "RightArrow",
 "Numpad0",
 "Numpad."
};
static const unsigned keyMatrix[] = {
 0, 0xFFFFFFFFu, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu,
 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36,
 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57,
 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 0xFFFFFFFFu, 70, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 71, 72, 73, 0xFFFFFFFFu,
 74, 0xFFFFFFFFu, 75, 76, 77, 78, 79, 80, 81, 82, 83, 84, 0xFFFFFFFFu, 85, 0xFFFFFFFFu, 86, 0xFFFFFFFFu, 87, 88, 89, 90,
 91, 92, 93, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 94, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 95, 96, 97, 98, 99, 100, 101, 0xFFFFFFFFu, 102, 103, 0xFFFFFFFFu
};
static constexpr unsigned keyCount = sizeof(hardwareSlots)/sizeof(hardwareSlots[0]);
// Orientation affects spatial coordinates only, never the USB slot order.
static void setOrientation(zone& z, int orientation) {
 const bool swap = orientation == 3 || orientation == 5;
 const unsigned h = swap ? 21 : 6, w = swap ? 6 : 21;
 std::array<unsigned,126> map{};
 for(unsigned r=0;r<6;r++) for(unsigned c=0;c<21;c++) {
  unsigned y=r,x=c;
  switch(orientation) {
   case 1: x=20-c; break;
   case 2: y=5-r; break;
   case 3: y=c; x=5-r; break;
   case 4: y=5-r; x=20-c; break;
   case 5: y=20-c; x=r; break;
  }
  map[y*w+x]=keyMatrix[r*21+c];
 }
 z.matrix_map.Set(h,w,map.data());
}
static QString orientationFile() {
 const auto dir=QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
 QDir().mkpath(dir);
 return dir+"/spc-gear-orientation.ini";
}


class SPCGear : public QObject, public OpenRGBPluginInterface {
 Q_OBJECT
 Q_PLUGIN_METADATA(IID OpenRGBPluginInterface_IID FILE "SPCGear.json")
 Q_INTERFACES(OpenRGBPluginInterface)
 OpenRGBPluginAPIInterface* api=nullptr;
 RGBControllerInterface* keyboard=nullptr;
 RGBControllerInterface* mouseController=nullptr;
 hid_device *kb=nullptr,*mouse=nullptr;
 std::string mousePath;
 std::mutex directLock;
 std::condition_variable directWake;
 std::thread directWorker;
 bool directStop=false, directEnabled=false, directPending=false;
 MouseSubmission<RGBColor> submission;
 bool indexedMouse=false;

 std::atomic<bool> mixedFill{false};
 std::atomic<bool> modeCheckQueued{false};
 QString firmwareVersion;
 std::atomic<unsigned> mouseSentReports{0};
 std::atomic<unsigned> mouseMaxUs{0}, mouseOverruns{0};
 MouseLatency mouseLatency;
 MouseSession session;
 std::chrono::steady_clock::time_point queuedAt;
 QLabel* sessionStatus=nullptr;
 QCheckBox* directOpt=nullptr;
 QTimer mouseRateTimer;
 QElapsedTimer mouseRateClock;
 QLabel* mouseRateStatus=nullptr;
 std::atomic<unsigned> mouseSentFrames{0};
 std::atomic<bool> mouseDirectFailed{false};
 int lastHardwareMode=2, returnHardwareMode=2;
 MouseModeState modeState;
 bool runtimeOverride=false;
 QTimer hardwareCommitTimer;
 std::atomic<unsigned> mouseBudgetUs{6000};
 HANDLE openControl05(){
  std::string path;int matches=0;
  auto* list=hid_enumerate(0x3299,0x4e52);
  for(auto* p=list;p;p=p->next){std::string low=p->path;for(auto& c:low)c=char(std::tolower((unsigned char)c));
   if(p->usage_page==0xff00 && low.find("mi_01")!=std::string::npos && low.find("col05")!=std::string::npos){path=p->path;++matches;}}
  hid_free_enumeration(list);if(matches!=1)return INVALID_HANDLE_VALUE;
  return CreateFileA(path.c_str(),GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_EXISTING,0,nullptr);
 }
 bool control05(unsigned char (&b)[6]){
  HANDLE h=openControl05();if(h==INVALID_HANDLE_VALUE)return false;
  bool ok=HidD_SetFeature(h,b,6)!=FALSE;CloseHandle(h);return ok;
 }
 QString identifyMouse(){
  HANDLE h=openControl05();if(h==INVALID_HANDLE_VALUE)return {};
  unsigned char b[6]={5,1,0,0,0,0};
  bool ok=HidD_SetFeature(h,b,6)!=FALSE;
  if(ok){QThread::msleep(150);unsigned char r[6]={5,0,0,0,0,0};
   ok=HidD_GetFeature(h,r,6)!=FALSE && r[0]==5 && r[1]==1;
   if(ok)std::copy_n(r,6,b);}
  CloseHandle(h);return ok?QString::fromLatin1(reinterpret_cast<const char*>(b+2),4):QString();
 }
 static void mouseUpdate(void* ptr){
  auto* s=static_cast<SPCGear*>(ptr);
  std::lock_guard<std::mutex> g(s->directLock);
  if(!s->directEnabled || !s->mouseController)return;
  if(s->mouseController->GetActiveMode()!=10){s->directPending=false;s->submission.invalidate();return;}
  std::array<RGBColor,8> incoming{};
  if(s->indexedMouse){for(unsigned i=0;i<8;i++)incoming[i]=s->mouseController->GetColor(i);}
  else incoming.fill(s->mouseController->GetColor(0));
  if(!s->submission.accept(incoming)){s->session.skip();return;}
  if(s->directPending)s->session.replace();
  s->queuedAt=std::chrono::steady_clock::now();const bool wake=!s->directPending;s->directPending=true;if(wake)s->directWake.notify_one();
 }
 static void mouseUpdateIndex(void* ptr,int){mouseUpdate(ptr);}
 static void mouseModeUpdate(void* ptr){
  auto* s=static_cast<SPCGear*>(ptr);mouseUpdate(ptr);
  if(s->modeCheckQueued.exchange(true))return;
  QMetaObject::invokeMethod(s,[s]{
   s->modeCheckQueued=false;
   if(s->unloading||!s->mouseReadReady||!s->mouseController)return;
   s->handleMouseMode();
  },Qt::QueuedConnection);
 }
 static void mouseSaveMode(void* ptr){
  auto* s=static_cast<SPCGear*>(ptr);
  if(!s->mouseController)return;
  const int requested=s->mouseController->GetActiveMode();
  QMetaObject::invokeMethod(s,[s,requested]{
   if(!s->unloading&&s->mouseReadReady&&s->mouseController&&requested==s->mouseController->GetActiveMode()&&requested>=0&&requested<10)s->applyMouse();
  },Qt::QueuedConnection);
 }
 void stopDirect(){
  {std::lock_guard<std::mutex> g(directLock);directEnabled=false;directStop=true;directPending=false;submission.invalidate();}
  directWake.notify_all();if(directWorker.joinable())directWorker.join();
 }
 bool startDirect(){
  stopDirect();HANDLE h=openControl05();
  if(h==INVALID_HANDLE_VALUE)return false;
  {std::lock_guard<std::mutex> g(directLock);directStop=false;directEnabled=true;}
  mouseDirectFailed=false;mouseSentFrames=0;mouseSentReports=0;mouseMaxUs=0;mouseOverruns=0;mouseLatency.take();mouseBudgetUs=6000;
  const bool indexed=indexedMouse;
  directWorker=std::thread([this,h,indexed]{
   MouseBudget budget;std::array<RGBColor,8> last{};bool sent=false;auto next=std::chrono::steady_clock::now();
   std::unique_lock<std::mutex> g(directLock);
   while(!directStop){
    directWake.wait(g,[this]{return directStop||directPending;});if(directStop)break;
    directWake.wait_until(g,next,[this]{return directStop;});if(directStop)break;
    if(!directPending)continue;auto c=submission.latest;auto queued=queuedAt;directPending=false;
    if(sent&&c==last){session.skip();continue;}
    auto start=std::chrono::steady_clock::now();g.unlock();
    auto micros=[](auto d){return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(d).count());};
    bool ok=true;
    auto send=[&](unsigned char cmd,RGBColor color,unsigned char index){
     unsigned char b[]={5,cmd,static_cast<unsigned char>(RGBGetRValue(color)),static_cast<unsigned char>(RGBGetGValue(color)),static_cast<unsigned char>(RGBGetBValue(color)),index};
     if(HidD_SetFeature(h,b,6)==FALSE)return false;
     return true;
    };
    const auto plan=MousePlan<RGBColor>::make(c,last,sent,indexed,mixedFill.load());
    unsigned reports=0;bool cancelled=false;
    for(unsigned i=0;i<plan.count&&ok;++i){
     {std::lock_guard<std::mutex> guard(directLock);if(directStop){cancelled=true;break;}}
     const auto& p=plan.packets[i];auto packetStart=MousePacing::Clock::now();ok=send(p.command,p.color,p.index);
     if(ok){++reports;budget.observe(static_cast<unsigned>(micros(MousePacing::Clock::now()-packetStart)));}
    }
    mouseSentReports.fetch_add(reports,std::memory_order_relaxed);
    auto finish=std::chrono::steady_clock::now();
    if(cancelled){g.lock();break;}
    auto us=static_cast<unsigned>(std::chrono::duration_cast<std::chrono::microseconds>(finish-start).count());
    session.record(us,micros(finish-queued),start>next?micros(start-next):0,queued<=next,ok,finish-start>=MousePacing::period);
    mouseLatency.add(us);
    auto peak=mouseMaxUs.load();while(peak<us&&!mouseMaxUs.compare_exchange_weak(peak,us)){}
    if(finish-start>=MousePacing::period)++mouseOverruns;
    g.lock();if(!ok){directEnabled=false;mouseDirectFailed=true;break;}
    mouseSentFrames.fetch_add(1,std::memory_order_relaxed);last=c;sent=true;next=budget.next(start,finish);mouseBudgetUs=budget.reserveUs();
   }g.unlock();CloseHandle(h);
  });return true;
 }

 QTimer timer;
 QElapsedTimer rateClock;
 std::atomic<unsigned> sentFrames{0};
 std::thread usbWorker;
 std::condition_variable usbWake;
 std::atomic<bool> usbStop{false};
 std::atomic<int> targetFps{30};
 std::atomic<bool> failed{false};
 QElapsedTimer keepAliveClock;
 std::array<RGBColor,126> lastSent{};
 bool hasSent=false;
 static constexpr int keepAliveMs=250;
 QLabel* rateStatus=nullptr;
 QTimer registrationStart;
 QTimer mouseRetry;
 QString mouseReadError;
 bool mouseReadReady=false;
 QPushButton* mouseApply=nullptr;
 std::thread registrationWorker;
 std::atomic<bool> registrationDone{false};
 bool registered=false;
 bool unloading=false;
 QWidget* widget=nullptr;
 QLabel* status=nullptr;
 std::mutex lock;
 std::array<RGBColor,126> frame{};
 bool active=false;
 QLabel* mouseStatus=nullptr;
 QSpinBox* brightness=nullptr;
 QComboBox* mouseMode=nullptr;
 QSpinBox* mouseSpeed=nullptr;
 QSpinBox* paletteCount=nullptr;
 std::vector<unsigned char> original;
 bool mouseChanged=false;
 hid_device* open(unsigned pid,unsigned page,bool col3) {
  auto* list=hid_enumerate(0x3299,pid); hid_device* result=nullptr;
  for(auto* p=list;p;p=p->next) {
   std::string path=p->path; for(auto& c:path)c=char(std::tolower((unsigned char)c));
   if(p->usage_page==page && (col3 ? path.find("col03")!=std::string::npos : p->interface_number==1)) {if(col3)mousePath=p->path;result=hid_open_path(p->path);break;}
  } hid_free_enumeration(list);return result;
 }
 bool query(unsigned cmd,unsigned offset=0,const unsigned char* data=nullptr,unsigned n=0,std::vector<unsigned char>* reply=nullptr) {
  unsigned char p[64]={},r[64]={}; p[0]=4;p[3]=cmd;p[4]=n;p[5]=offset&255;p[6]=offset>>8;
  if(data)std::copy_n(data,n,p+8); unsigned sum=0;for(int i=3;i<64;i++)sum+=p[i];p[1]=sum&255;p[2]=sum>>8;
  if(hid_write(kb,p,64)!=64)return false;
  for(int i=0;i<4;i++){int len=hid_read_timeout(kb,r,64,100);if(len<0)return false;if(len!=64 || !std::equal(p,p+4,r) || r[5]!=p[5] || r[6]!=p[6])continue;if(r[7] || r[4]>56)return false;if(reply)reply->assign(r+8,r+8+r[4]);return true;}return false;
 }
 static void update(void* ptr){auto* s=static_cast<SPCGear*>(ptr);std::lock_guard<std::mutex> g(s->lock);if(!s->keyboard)return;s->frame.fill(0);for(unsigned i=0;i<keyCount;i++)s->frame[hardwareSlots[i]]=s->keyboard->GetColor(i);s->active=true;s->usbWake.notify_one();}
 static void updateIndex(void* ptr,int){update(ptr);}
 void tick(){std::array<RGBColor,126> copy;{std::lock_guard<std::mutex> g(lock);if(!active||failed)return;copy=frame;}if(hasSent && copy==lastSent && keepAliveClock.elapsed()<keepAliveMs)return;unsigned char bytes[378];for(unsigned i=0;i<126;i++){bytes[3*i]=RGBGetRValue(copy[i]);bytes[3*i+1]=RGBGetGValue(copy[i]);bytes[3*i+2]=RGBGetBValue(copy[i]);}for(unsigned i=0;i<378;i+=54)if(!query(0x12,i,bytes+i,54)){failed=true;query(0x13);break;}if(!failed){++sentFrames;lastSent=copy;hasSent=true;keepAliveClock.start();}}
 void usbLoop(){
  using namespace std::chrono;
  while(!usbStop.load()){
   auto start=steady_clock::now();
   tick();
   std::unique_lock<std::mutex> g(lock);
   usbWake.wait_until(g,start+microseconds(1000000/targetFps.load()),[this]{return usbStop.load();});
  }
  bool wasActive;{std::lock_guard<std::mutex> g(lock);wasActive=active;}if(wasActive && !failed.load())query(0x13);
 }
 void stopUsb(){usbStop.store(true);usbWake.notify_all();if(usbWorker.joinable())usbWorker.join();}
 QString backupPath(){return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)+"/spc-lix-backup.hex";}
 bool loadBackup(){QFile f(backupPath());if(!f.open(QIODevice::ReadOnly))return false;auto b=QByteArray::fromHex(f.readAll());if(b.size()!=131 || (unsigned char)b[0]!=4 || (unsigned char)b[1]!=0x11 || b[2]!=0 || (unsigned char)b[54]!=0x41)return false;original.assign(b.begin(),b.end());return true;}
 HANDLE openMouseNative(){
  return CreateFileA(mousePath.c_str(),GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_EXISTING,0,nullptr);
 }
 bool writeMouse(std::vector<unsigned char> p){
  if(!mouse||p.size()!=131)return false;
  p.resize(520,0);p[3]=0x7b;
  HANDLE h=openMouseNative();if(h==INVALID_HANDLE_VALUE){mouseReadError=QString("Native open error %1").arg(GetLastError());return false;}
  bool ok=HidD_SetFeature(h,p.data(),ULONG(p.size()))!=FALSE;
  DWORD err=ok?0:GetLastError();CloseHandle(h);
  if(!ok)mouseReadError=QString("Native SET_FEATURE error %1").arg(err);
  return ok;
 }
 bool readMouse(std::vector<unsigned char>& p){
  if(!mouse){mouseReadError="HID handle unavailable";return false;}
  // COL05 commands can change the pending feature response; explicitly select profile 1.
  unsigned char select[]={5,0x11,0,0,0,0};
  if(!control05(select)){mouseReadError="COL05 profile selection failed";return false;}
  std::this_thread::sleep_for(std::chrono::milliseconds(150));
  HANDLE h=openMouseNative();if(h==INVALID_HANDLE_VALUE){mouseReadError=QString("Native open error %1").arg(GetLastError());return false;}
  // Use the Windows feature IOCTL directly, not the OpenRGB HIDAPI wrapper.
  constexpr DWORD getFeature=CTL_CODE(FILE_DEVICE_KEYBOARD,100,METHOD_OUT_DIRECT,FILE_ANY_ACCESS);
  QString errors; bool valid=false;
  for(DWORD size : {520ul,131ul}){
   p.assign(520,0);p[0]=4;DWORD n=0;
   BOOL ok=DeviceIoControl(h,getFeature,p.data(),size,p.data(),size,&n,nullptr);
   DWORD err=ok?0:GetLastError();
   errors+=QString(" [request %1, returned %2, error %3, header %4]").arg(size).arg(n).arg(err).arg(QString::fromLatin1(QByteArray(reinterpret_cast<const char*>(p.data()),8).toHex(' ')));
   if(ok && (n==131||n==520) && p[0]==4 && p[1]==0x11 && p[2]==0 && p[54]==0x41 && p[53]<=9 && (n==131||std::all_of(p.begin()+131,p.end(),[](unsigned char v){return v==0;}))){valid=true;break;}
  }
  CloseHandle(h);mouseReadError="Native GET_FEATURE"+errors;
  if(!valid)return false;p.resize(131);return true;
 }
 void checkMouse(){
  if(unloading||!mouse||!mouseController||!registrationDone.load())return;
  std::vector<unsigned char> p;
  if(!readMouse(p)){mouseStatus->setText("LIX+ read failed: "+mouseReadError);return;}
  lastHardwareMode=returnHardwareMode=p[53];modeState.sync(p[53]);
  auto setup=mouseSetup(p);api->UpdateVirtualRGBController(mouseController,&setup);
  mouseReadReady=true;mouseRetry.stop();mouseApply->setEnabled(true);directOpt->setEnabled(indexedMouse);
  mouseStatus->setText(QString("LIX+ firmware %1; %2. Select hardware modes in Devices; Save commits palette edits.").arg(firmwareVersion.isEmpty()?QString("unknown"):firmwareVersion).arg(indexedMouse?"8 LEDs detected":"single-color legacy mode"));
 }

 bool saveMouseBackup(const std::vector<unsigned char>& before){
  if(!mouseChanged){
   if(QFile::exists(backupPath())){if(!loadBackup()){mouseStatus->setText("Invalid existing backup; no write sent.");return false;}}
   else {original=before;QDir().mkpath(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation));QSaveFile f(backupPath());auto hex=QByteArray(reinterpret_cast<const char*>(before.data()),int(before.size())).toHex(' ');if(!f.open(QIODevice::WriteOnly)||f.write(hex)!=hex.size()||!f.commit()){mouseStatus->setText("Backup failed; no write sent.");return false;}}
  }
  return true;
 }
 // All profile IO runs on the GUI thread with the Direct worker stopped.
 // Write exactly once, and verify every meaningful byte (including DPI/polling).
 bool commitProfile(const MouseConfig::Profile& before,const MouseConfig::Profile& target){
  using Result=MouseConfig::Result;
  const auto result=MouseConfig::commit(before,target,
   [this](const auto& p){return saveMouseBackup(p);},
   [this](const auto& p){mouseChanged=true;return writeMouse(p);},
   [this](auto& p){return readMouse(p);});
  switch(result){
   case Result::Unchanged:case Result::Saved:return true;
   case Result::ProtectedMismatch:mouseStatus->setText("Protected settings mismatch; no write sent.");break;
   case Result::BackupFailed:break; // backup routine supplies the error
   case Result::WriteFailed:mouseStatus->setText("Mouse write failed; backup retained: "+mouseReadError);break;
   case Result::VerifyFailed:mouseStatus->setText("Mouse write could not be verified; backup retained. Check settings in SPC software, then retry.");break;
  }
  return false;
 }
 void setDirectCheck(bool on){const QSignalBlocker block(directOpt);directOpt->setChecked(on);}
 bool applyMouse(){
  hardwareCommitTimer.stop();
  if(unloading||!mouseReadReady||!mouseController)return false;
  const int m=mouseController->GetActiveMode();
  if(m<0||m>9){mouseStatus->setText("Direct uses volatile RGB; no hardware Save needed.");return false;}
  stopDirect();setDirectCheck(false);modeState.sync(m);mouseDirectFailed=false;
  MouseConfig::Settings settings;settings.mode=m;
  settings.speed=mouseController->GetModeSpeed(m);
  settings.brightness=mouseController->GetModeBrightness(m);
  settings.count=mouseController->GetModeColorsCount(m);
  if(settings.count>8){mouseStatus->setText("Invalid palette size; no write sent.");return false;}
  for(unsigned i=0;i<settings.count;++i)settings.colors[i]=mouseController->GetModeColor(m,i);
  MouseConfig::Profile before;
  if(!readMouse(before)){mouseStatus->setText("Mouse read failed; no write sent: "+mouseReadError);return false;}
  auto target=before;
  if(!MouseConfig::encode(target,settings)){mouseStatus->setText("Invalid palette or mode; no write sent.");return false;}
  if(!commitProfile(before,target))return false;
  lastHardwareMode=returnHardwareMode=m;
  // No persistent change may be necessary when exiting Direct into Steady.
  // Restore the stored RGB even in that case, since D0/D1 change only RAM.
  if(runtimeOverride&&m==2){
   unsigned char restore[]={5,0xd0,target[57],target[58],target[59],1};
   if(!control05(restore)){mouseStatus->setText("Steady saved; volatile color restore failed. Retry Save.");return false;}
  }
  runtimeOverride=false;
  mouseStatus->setText(MouseConfig::equal(before,target)?"Hardware mode already saved; no profile write.":"Hardware mode saved and verified.");
  return true;
 }
 void enterDirect(){
  hardwareCommitTimer.stop();stopDirect();setDirectCheck(false);
  if(!indexedMouse){mouseStatus->setText("Direct requires verified DR03 firmware.");modeState.sync(lastHardwareMode);mouseController->SetActiveMode(lastHardwareMode);return;}
  MouseConfig::Profile before;
  bool ready=readMouse(before);
  if(ready){
   if(!runtimeOverride)returnHardwareMode=before[53];
   lastHardwareMode=before[53];
   auto target=before;target[53]=2;
   ready=commitProfile(before,target);
   if(ready)lastHardwareMode=2;
  }
  if(!ready||!startDirect()){
   // The write may already have changed the hardware. Re-read rather than
   // advertising the old mode or issuing an unverified second write.
   MouseConfig::Profile actual;
   if(readMouse(actual))lastHardwareMode=actual[53];
   modeState.sync(lastHardwareMode);mouseController->SetActiveMode(lastHardwareMode);
   mouseStatus->setText("Direct unavailable; preparation or COL05 open failed. Verify hardware settings and retry.");return;
  }
  runtimeOverride=true;modeState.sync(10);setDirectCheck(true);mouseRateClock.restart();
  if(mouseController->GetActiveMode()!=10)mouseController->SetActiveMode(10);
  mouseStatus->setText("Direct enabled: volatile RGB only.");mouseUpdate(this);
 }
 void handleMouseMode(){
  const int m=mouseController->GetActiveMode();
  const auto action=modeState.select(m);
  if(action==MouseModeState::Action::None)return;
  if(action==MouseModeState::Action::Direct){enterDirect();return;}
  stopDirect();setDirectCheck(false);mouseDirectFailed=false;
  // Collapse rapid mode browsing to one persistent write. Color changes in
  // an already selected mode do not arm or extend this timer.
  hardwareCommitTimer.start();
  mouseStatus->setText("Hardware mode selected; committing after selection settles.");
 }
 RGBController_Setup mouseSetup(const std::vector<unsigned char>& p){
  RGBController_Setup s{};s.name="SPC Gear LIX+";s.vendor="SPC Gear";s.description="Hardware modes: native Save for palette edits; DR03 Direct";s.location="USB 3299:4E52";s.type=DEVICE_TYPE_MOUSE;s.flags=CONTROLLER_FLAG_VIRTUAL;s.object_ptr=this;
  s.DeviceUpdateLEDs=mouseUpdate;s.DeviceUpdateZoneLEDs=mouseUpdateIndex;s.DeviceUpdateSingleLED=mouseUpdateIndex;s.DeviceUpdateMode=mouseModeUpdate;s.DeviceSaveMode=mouseSaveMode;
  s.modes=lixModes(p,indexedMouse);s.active_mode=p[53];
  if(indexedMouse){
   const char* zoneNames[]={"Scroll Wheel","Logo","RGB Strip"};
   for(unsigned i=0;i<3;i++){zone z{};z.name=zoneNames[i];z.type=i==2?ZONE_TYPE_LINEAR:ZONE_TYPE_SINGLE;z.leds_count=z.leds_min=z.leds_max=i==2?6:1;s.zones.push_back(z);}
   const char* ledNames[]={"Scroll Wheel","Logo","Strip Far Left","Strip Left","Strip Center Left","Strip Center Right","Strip Right","Strip Far Right"};
   for(unsigned i=0;i<8;i++){led l{};l.name=ledNames[i];l.value=i;s.leds.push_back(l);}
  }else{zone z{};z.name="Mouse lighting";z.type=ZONE_TYPE_SINGLE;z.leds_count=z.leds_min=z.leds_max=1;s.zones.push_back(z);led l{};l.name="Mouse";l.value=0;s.leds.push_back(l);}return s;
 }
 void editPalette(){
  if(!mouseReadReady||!mouseController)return;
  int m=mouseController->GetActiveMode();
  if(m!=2&&m!=3&&m!=6&&m!=7){mouseStatus->setText("Select Steady, Breathing, Colorful Steady or Flicker in Devices first.");return;}
  const unsigned n=mouseController->GetModeColorsCount(m);
  QStringList entries;
  for(unsigned i=0;i<n;++i){auto c=mouseController->GetModeColor(m,i);entries<<QString("%1: %2").arg(i+1).arg(QColor(RGBGetRValue(c),RGBGetGValue(c),RGBGetBValue(c)).name());}
  if(entries.isEmpty())return;
  bool ok=false;
  const auto entry=QInputDialog::getItem(widget,"Hardware palette","Color slot",entries,0,false,&ok);
  if(!ok||unloading||!mouseController||mouseController->GetActiveMode()!=m)return;
  const int i=entries.indexOf(entry);if(i<0||unsigned(i)>=mouseController->GetModeColorsCount(m))return;
  auto c=mouseController->GetModeColor(m,i);
  auto picked=QColorDialog::getColor(QColor(RGBGetRValue(c),RGBGetGValue(c),RGBGetBValue(c)),widget,"Edit palette color");
  if(!picked.isValid()||unloading||!mouseController||mouseController->GetActiveMode()!=m||unsigned(i)>=mouseController->GetModeColorsCount(m))return;
  mouseController->SetModeColor(m,i,ToRGBColor(picked.red(),picked.green(),picked.blue()));
  mouseController->UpdateMode();
  mouseStatus->setText("Palette edited; use Devices Save or Apply lighting.");
 }
 void restoreMouse(){
  if(!mouseReadReady||!mouseController)return;
  if(!mouseChanged&&!QFile::exists(backupPath())){mouseStatus->setText("No saved lighting to restore.");return;}
  if(!mouseChanged&&!loadBackup()){mouseStatus->setText("Invalid backup; no write sent.");return;}
  hardwareCommitTimer.stop();stopDirect();setDirectCheck(false);mouseDirectFailed=false;
  // Restore is explicit; leave Direct before attempting profile IO, even on failure.
  if(mouseController->GetActiveMode()==10){modeState.sync(lastHardwareMode);mouseController->SetActiveMode(lastHardwareMode);}
  else modeState.sync(mouseController->GetActiveMode());
  MouseConfig::Profile before;
  if(!readMouse(before)){mouseStatus->setText("Restore read failed; backup retained: "+mouseReadError);return;}
  auto target=before;
  if(!MouseConfig::restoreLighting(target,original)||!commitProfile(before,target))return;
  if(runtimeOverride&&target[53]==2){
   unsigned char restore[]={5,0xd0,target[57],target[58],target[59],1};
   if(!control05(restore)){mouseStatus->setText("Stored profile restored; RAM color restore failed. Retry Restore.");return;}
  }
  runtimeOverride=false;mouseChanged=false;QFile::remove(backupPath());
  returnHardwareMode=lastHardwareMode=target[53];modeState.sync(target[53]);
  auto setup=mouseSetup(target);api->UpdateVirtualRGBController(mouseController,&setup);
  mouseStatus->setText("Original lighting restored and verified; current DPI and polling preserved.");
 }
 RGBController_Setup keyboardSetup(int orientation) {
  RGBController_Setup s{};s.name="SPC Gear GK650K";s.vendor="SPC Gear";s.description="EVision V2 direct RGB";s.location="USB 3299:4E93";s.type=DEVICE_TYPE_KEYBOARD;s.flags=CONTROLLER_FLAG_VIRTUAL;s.object_ptr=this;s.DeviceUpdateLEDs=update;s.DeviceUpdateZoneLEDs=updateIndex;s.DeviceUpdateSingleLED=updateIndex;s.DeviceUpdateMode=update;mode m;m.name="Direct";m.flags=MODE_FLAG_HAS_PER_LED_COLOR;m.color_mode=MODE_COLORS_PER_LED;s.modes.push_back(m);zone z;z.name="Keyboard";z.type=ZONE_TYPE_MATRIX;z.leds_count=z.leds_min=z.leds_max=keyCount;setOrientation(z,orientation);s.zones.push_back(z);for(unsigned i=0;i<keyCount;i++){led l;l.name=keyNames[i];l.value=hardwareSlots[i];s.leds.push_back(l);}
  return s;
 }
 // Run the synchronous API on an owned worker, rather than the API's detached thread.
 // Queue startup until the GUI event loop can service blocking device-list callbacks.
 void beginRegistration() {
  if(unloading || (!keyboard && !mouseController) || registrationWorker.joinable()) return;
  registrationDone.store(false);
  registered=true;
  registrationWorker=std::thread([this]{
   if(keyboard)api->RegisterVirtualRGBController(keyboard);
   if(mouseController)api->RegisterVirtualRGBController(mouseController);
   registrationDone.store(true);
  });
 }
 void finishRegistration() {
  if(!registrationWorker.joinable()) return;
  // The host and Effects may synchronously dispatch to the GUI thread.
  // Keep that thread responsive until the worker has returned.
  while(!registrationDone.load()) {
   QCoreApplication::processEvents(QEventLoop::ExcludeUserInputEvents, 10);
   QThread::msleep(1);
  }
  registrationWorker.join();
 }
 public:
 OpenRGBPluginInfo GetPluginInfo() override {OpenRGBPluginInfo i{};i.Name="SPC Gear";i.Description="GK650K and patched LIX+ direct RGB and hardware effects";i.Version="0.12-preview7";i.Location=OPENRGB_PLUGIN_LOCATION_TOP;i.Label="SPC Gear";return i;}
 unsigned GetPluginAPIVersion() override{return OPENRGB_PLUGIN_API_VERSION;}
 void Load(OpenRGBPluginAPIInterface* a) override {api=a;unloading=false;registered=false;modeCheckQueued=false;modeState.sync(2);runtimeOverride=false;usbStop.store(false);mouseChanged=false;hasSent=false;active=false;failed=false;keepAliveClock.invalidate();registrationDone.store(false);widget=new QWidget;auto* layout=new QVBoxLayout(widget);status=new QLabel("Set keyboard to Static in SPC software first.");layout->addWidget(status);
 QSettings settings(orientationFile(),QSettings::IniFormat);
 const int orientation=std::clamp(settings.value("keyboard/orientation",0).toInt(),0,5);
 auto* orientationLabel=new QLabel("Keyboard effect orientation (stop effects before changing)");layout->addWidget(orientationLabel);
 auto* orientationBox=new QComboBox(widget);
 orientationBox->addItems({"Normal","Flip horizontal","Flip vertical","Rotate 90 degrees clockwise","Rotate 180 degrees","Rotate 270 degrees clockwise"});
 orientationBox->setCurrentIndex(orientation);layout->addWidget(orientationBox);
 auto* orientationStatus=new QLabel("Current orientation: "+orientationBox->currentText());layout->addWidget(orientationStatus);
 connect(orientationBox,&QComboBox::currentIndexChanged,this,[this,orientationStatus,orientationBox](int index){
  if(index<0 || index>5 || unloading)return;
  if(registrationWorker.joinable() && !registrationDone.load()) return;
  if(keyboard){
   auto setup=keyboardSetup(index);
   // Same LED count and order: OpenRGB SetupColors retains the color buffer.
   // Do not hold our frame mutex across the API call or its notifications.
   api->UpdateVirtualRGBController(keyboard,&setup);
  }
  QSettings config(orientationFile(),QSettings::IniFormat);config.setValue("keyboard/orientation",index);config.sync();
  if(config.status()!=QSettings::NoError)orientationStatus->setText("Orientation changed, but could not save setting.");
  else if(keyboard)orientationStatus->setText("Applied: "+orientationBox->currentText()+". Restart effect if needed.");
  else orientationStatus->setText("Saved; keyboard not connected.");
 });
 auto* rateBox=new QComboBox(widget);
 layout->addWidget(new QLabel("Keyboard refresh rate (experimental above 10 FPS)"));
 for(int fps : {10,15,20,30,60}) rateBox->addItem(QString::number(fps)+" FPS",fps);
 int rateIndex=rateBox->findData(settings.value("keyboard/fps",30).toInt());
 rateBox->setCurrentIndex(rateIndex<0?3:rateIndex);layout->addWidget(rateBox);
 rateStatus=new QLabel("Waiting for RGB updates");layout->addWidget(rateStatus);
 timer.setTimerType(Qt::PreciseTimer);
 connect(rateBox,&QComboBox::currentIndexChanged,this,[this,rateBox](int index){
  if(index<0 || unloading)return;
  int fps=rateBox->itemData(index).toInt();
  QSettings config(orientationFile(),QSettings::IniFormat);config.setValue("keyboard/fps",fps);config.sync();
  targetFps.store(fps);
  sentFrames=0;rateClock.restart();rateStatus->setText("Measuring refresh rate...");
 });
 mouseStatus=new QLabel("Checking LIX+...");mouseStatus->setWordWrap(true);layout->addWidget(mouseStatus);layout->addWidget(new QLabel("Devices: select a hardware mode; use Save for palette edits. Direct streams RAM colors only."));auto* button=new QPushButton("Apply LIX+ lighting from Devices");layout->addWidget(button);connect(button,&QPushButton::clicked,this,[this]{applyMouse();});auto* palette=new QPushButton("Edit selected hardware mode palette");layout->addWidget(palette);connect(palette,&QPushButton::clicked,this,[this]{editPalette();});auto* restore=new QPushButton("Restore mouse lighting");layout->addWidget(restore);connect(restore,&QPushButton::clicked,this,[this]{restoreMouse();});directOpt=new QCheckBox("Enable Direct (patched firmware only; prepares Steady automatically)",widget);layout->addWidget(directOpt);directOpt->setEnabled(false);
 auto* fillOpt=new QCheckBox("Allow mixed-color fill optimization (may briefly show base color)",widget);layout->addWidget(fillOpt);connect(fillOpt,&QCheckBox::toggled,this,[this](bool on){mixedFill=on;});
 layout->addWidget(new QLabel("Mouse Direct: 30 FPS cap; adaptive USB idle reserve",widget));
 mouseRateStatus=new QLabel("Mouse USB refresh: Direct disabled",widget);mouseRateStatus->setWordWrap(true);layout->addWidget(mouseRateStatus);
 sessionStatus=new QLabel("Session: no samples",widget);sessionStatus->setWordWrap(true);layout->addWidget(sessionStatus);
 auto* resetStats=new QPushButton("Reset session statistics",widget);layout->addWidget(resetStats);connect(resetStats,&QPushButton::clicked,this,[this]{session.reset();});
 mouseRateClock.start();mouseSentFrames=0;mouseDirectFailed=false;
 connect(&mouseRateTimer,&QTimer::timeout,this,[this]{
  auto ms=mouseRateClock.restart();auto frames=mouseSentFrames.exchange(0);auto reports=mouseSentReports.exchange(0);auto peak=mouseMaxUs.exchange(0);auto overruns=mouseOverruns.exchange(0);auto latency=mouseLatency.take();
  if(mouseDirectFailed.load())mouseRateStatus->setText("Mouse Direct transfer failed; toggle Direct off/on.");
  else if(!directOpt->isChecked())mouseRateStatus->setText("Mouse USB refresh: Direct disabled");
  else if(ms>0)mouseRateStatus->setText(QString("Mouse complete frames: %1 FPS | USB reports: %2/s | peak: %3 ms | overruns: %4 | p50/p95/p99: %5/%6/%7 ms (n=%8) | idle reserve: %9 ms").arg(1000.0*frames/ms,0,'f',1).arg(1000.0*reports/ms,0,'f',1).arg(peak/1000.0,0,'f',2).arg(overruns).arg(latency.p50/1000.0,0,'f',2).arg(latency.p95/1000.0,0,'f',2).arg(latency.p99/1000.0,0,'f',2).arg(latency.count).arg(mouseBudgetUs.load()/1000.0,0,'f',1));
   auto a=session.get();
  sessionStatus->setText(QString("Session: %1 frames | transfer p95/p99/peak: %2/%3/%4 ms | queue-to-completion p95/p99/peak: %5/%6/%7 ms | paced wake lateness p95: %8 ms | superseded: %9 | skipped: %10 | errors: %11 | overruns: %12").arg(qulonglong(a.n)).arg(a.p95/1000.0).arg(a.p99/1000.0).arg(a.peak/1000.0).arg(a.end95/1000.0).arg(a.end99/1000.0).arg(a.endPeak/1000.0).arg(a.jitter95/1000.0).arg(qulonglong(a.replaced)).arg(qulonglong(a.skipped)).arg(qulonglong(a.errors)).arg(qulonglong(a.overruns)));
 });mouseRateTimer.start(1000);
 hardwareCommitTimer.setSingleShot(true);hardwareCommitTimer.setInterval(450);
 connect(&hardwareCommitTimer,&QTimer::timeout,this,[this]{if(!unloading&&mouseReadReady&&mouseController&&modeState.due(mouseController->GetActiveMode()))applyMouse();});
 connect(directOpt,&QCheckBox::toggled,this,[this](bool on){
  if(unloading||!mouseReadReady||!mouseController)return;
  if(on){enterDirect();return;}
  hardwareCommitTimer.stop();stopDirect();
  if(mouseController->GetActiveMode()==10){
   modeState.sync(returnHardwareMode);mouseController->SetActiveMode(returnHardwareMode);
  }
  applyMouse();
 });layout->addStretch();kb=open(0x4e93,0xff1c,false);mouse=open(0x4e52,0xff00,true);mouseApply=button;mouseReadReady=false;button->setEnabled(false);restore->setEnabled(mouse!=nullptr);
 if(mouse){
  firmwareVersion=identifyMouse();indexedMouse=firmwareVersion=="DR03";
  std::vector<unsigned char> mp(131,0);mp[53]=2;mp[56]=32;mp[61]=7;mp[57]=mp[58]=mp[59]=255;
  auto ms=mouseSetup(mp);mouseController=api->CreateVirtualRGBController(&ms);
  if(mouseController){mouseController->SetActiveMode(2);mouseStatus->setText("LIX+ detected; waiting for configuration read. Device colors are placeholders until selected.");
   mouseRetry.setInterval(1500);connect(&mouseRetry,&QTimer::timeout,this,[this]{checkMouse();});mouseRetry.start();
  }else mouseStatus->setText("LIX+ virtual controller creation failed.");
 }else mouseStatus->setText("LIX+ HID interface not found or could not open.");
 std::vector<unsigned char> caps;if(kb&&query(3,0,nullptr,34,&caps)&&caps.size()>=7&&caps[0]==0xaa&&caps[1]==0x55&&caps[5]==126){auto s=keyboardSetup(orientation);keyboard=api->CreateVirtualRGBController(&s);orientationBox->setEnabled(false);registrationStart.setSingleShot(true);connect(&registrationStart,&QTimer::timeout,this,[this]{beginRegistration();});registrationStart.start(0);connect(&timer,&QTimer::timeout,this,[this,orientationBox]{if(registrationDone.load() && registrationWorker.joinable()){registrationWorker.join();orientationBox->setEnabled(true);} if(registered && registrationDone.load() && !usbWorker.joinable()){usbWorker=std::thread([this]{usbLoop();});}
 if(rateClock.elapsed()>=1000){const auto ms=rateClock.restart();rateStatus->setText(failed?"Keyboard communication failed; reload plugin.":QString("Actual USB refresh: %1 FPS (unchanged frames skipped)").arg(1000.0*sentFrames.exchange(0)/ms,0,'f',1));sentFrames=0;}
 });sentFrames=0;rateClock.start();targetFps.store(rateBox->currentData().toInt());timer.start(50);}else {status->setText("Keyboard not found or capabilities mismatch.");if(mouseController){registrationStart.setSingleShot(true);connect(&registrationStart,&QTimer::timeout,this,[this]{beginRegistration();});registrationStart.start(0);}}}
 QWidget* GetWidget() override{return widget;} QMenu* GetTrayMenu() override{return nullptr;}
 void Unload() override {unloading=true;hardwareCommitTimer.stop();hardwareCommitTimer.disconnect(this);mouseRateTimer.stop();mouseRateTimer.disconnect(this);stopDirect();mouseRetry.stop();mouseRetry.disconnect(this);registrationStart.stop();timer.stop();registrationStart.disconnect(this);timer.disconnect(this);finishRegistration();stopUsb();if(mouseController){if(registered)api->UnregisterVirtualRGBController(mouseController);api->DeleteVirtualRGBController(mouseController);mouseController=nullptr;}if(keyboard){if(registered)api->UnregisterVirtualRGBController(keyboard);api->DeleteVirtualRGBController(keyboard);keyboard=nullptr;}if(kb){hid_close(kb);kb=nullptr;}if(mouse){hid_close(mouse);mouse=nullptr;}}
 void OnProfileAboutToLoad() override{} void OnProfileLoad(nlohmann::json) override{} nlohmann::json OnProfileSave() override{return nullptr;} unsigned char* OnSDKCommand(unsigned int,unsigned char*,unsigned int*) override{return nullptr;}
 void ProfileManagerUpdated(unsigned int) override{} void ResourceManagerUpdated(unsigned int) override{} void SettingsManagerUpdated(unsigned int) override{}
};
#include "SPCGear.moc"
