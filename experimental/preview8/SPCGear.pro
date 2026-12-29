QT += core gui widgets
TEMPLATE = lib
CONFIG += plugin c++17 release
TARGET = OpenRGBSPCGearPlugin
SOURCES += SPCGear.cpp
OPENRGB = $$PWD/OpenRGB-master
INCLUDEPATH += $$OPENRGB $$OPENRGB/RGBController $$OPENRGB/dependencies/json $$OPENRGB/dependencies/hidapi-hotplug-win/include
LIBS += -L$$OPENRGB/dependencies/hidapi-hotplug-win/x64 -lhidapi-hotplug

win32: LIBS += -lhid

HEADERS += MouseMailbox.h MouseBatch.h MouseRate.h MouseBudget.h MouseConfig.h MouseModeState.h MouseModes.h MouseLatency.h MousePacing.h MousePlan.h MouseSession.h MouseSubmission.h
