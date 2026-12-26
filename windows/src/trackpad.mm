// The monitor is local to this game's Cocoa event queue. A physical mouse
// wheel and all play-mode events continue through raylib unchanged.
#import <AppKit/AppKit.h>
#include "trackpad.hpp"
static id token=nil;
static bool enabled=false;
static PadInput pad;
void installPad(){
 if(token)return;
 NSEventMask mask=NSEventMaskMagnify|NSEventMaskSmartMagnify|NSEventMaskRotate|NSEventMaskScrollWheel;
 token=[NSEvent addLocalMonitorForEventsMatchingMask:mask handler:^NSEvent*(NSEvent* e){
  if(!enabled || !e.window || !e.window.isKeyWindow)return e;
  if(e.type==NSEventTypeScrollWheel){
   if(!e.hasPreciseScrollingDeltas)return e;
   if(e.phase & (NSEventPhaseBegan|NSEventPhaseMayBegin))pad.began=true;
   pad.momentum=e.momentumPhase!=NSEventPhaseNone;
   pad.shift=(e.modifierFlags & NSEventModifierFlagShift)!=0;
   pad.dx+=e.scrollingDeltaX;
   pad.dy+=e.scrollingDeltaY;
  }else if(e.type==NSEventTypeMagnify)pad.zoom+=e.magnification;
  else if(e.type==NSEventTypeSmartMagnify)pad.smart=true;
  else if(e.type==NSEventTypeRotate)pad.rotation+=e.rotation;
  return nil;
 }];
}
void enablePad(bool active){enabled=active;if(!active)pad={};}
PadInput readPad(){PadInput result=pad;pad={};return result;}
void uninstallPad(){if(token)[NSEvent removeMonitor:token];token=nil;enablePad(false);}
