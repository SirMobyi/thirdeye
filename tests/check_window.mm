// Opens the real plugin panel in a real Mac window, wakes the eye, edits a bead and loads a preset, and saves screenshots.
#import <Cocoa/Cocoa.h>
#import <WebKit/WebKit.h>
#include "pluginterfaces/base/ipluginbase.h"
#include "pluginterfaces/gui/iplugview.h"
#include "pluginterfaces/vst/ivstcomponent.h"
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#include <cmath>
using namespace Steinberg;using namespace Steinberg::Vst;
static int fails=0;static void ok(bool b,const char*n){printf("%s  %s\n",b?"pass":"FAIL",n);fails+=!b;}
// real hosts dispatch events; without that, macOS 26 treats the window as hidden and web views do not draw
static void spin(double s){NSDate*end=[NSDate dateWithTimeIntervalSinceNow:s];do{NSEvent*e=[NSApp nextEventMatchingMask:NSEventMaskAny untilDate:[NSDate dateWithTimeIntervalSinceNow:fmin(s,.02)] inMode:NSDefaultRunLoopMode dequeue:YES];if(e)[NSApp sendEvent:e];}while([end timeIntervalSinceNow]>0);}
static double dark(NSString*f){NSBitmapImageRep*r=[NSBitmapImageRep imageRepWithContentsOfFile:f];if(!r)return -1;double n=0,t=0;for(int y=60;y<r.pixelsHigh-20;y+=9)for(int x=20;x<r.pixelsWide-20;x+=9){NSColor*c=[[r colorAtX:x y:y]colorUsingColorSpace:NSColorSpace.sRGBColorSpace];t++;n+=(c.redComponent+c.greenComponent+c.blueComponent)<1.5;}return n/t;}
static WKWebView*web;static id js(NSString*s){__block id r=nil;__block bool d=false;[web evaluateJavaScript:s completionHandler:^(id x,NSError*e){if(e)NSLog(@"%@",e);r=[x copy];d=true;}];for(int i=0;i<100&&!d;i++)spin(.05);return r;}
static void shot(NSString*f){__block bool d=false;[web takeSnapshotWithConfiguration:nil completionHandler:^(NSImage*im,NSError*){if(im){NSBitmapImageRep*r=[[NSBitmapImageRep alloc]initWithData:im.TIFFRepresentation];[[r representationUsingType:NSBitmapImageFileTypePNG properties:@{}]writeToFile:f atomically:YES];}d=true;}];for(int i=0;i<100&&!d;i++)spin(.05);}
int main(int c,char**v){@autoreleasepool{[NSApplication sharedApplication];[NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];[NSApp finishLaunching];
 CFURLRef u=CFURLCreateFromFileSystemRepresentation(0,(const UInt8*)v[1],strlen(v[1]),true);CFBundleRef b=CFBundleCreate(0,u);ok(b&&CFBundleLoadExecutable(b),"bundle loads");if(!b)return 1;
 auto en=(bool(*)(CFBundleRef))CFBundleGetFunctionPointerForName(b,CFSTR("bundleEntry"));ok(en&&en(b),"bundleEntry");auto gf=(IPluginFactory*(*)())CFBundleGetFunctionPointerForName(b,CFSTR("GetPluginFactory"));PClassInfo ci;gf()->getClassInfo(0,&ci);
 IComponent*k=0;gf()->createInstance(ci.cid,(FIDString)IComponent_iid,(void**)&k);IAudioProcessor*ap=0;IEditController*ec=0;k->queryInterface(IAudioProcessor_iid,(void**)&ap);k->queryInterface(IEditController_iid,(void**)&ec);k->initialize(0);ProcessSetup ps{kRealtime,kSample32,512,48000};ap->setupProcessing(ps);k->setActive(1);
 float L[512],R[512],*ch[2]={L,R};AudioBusBuffers ob;ob.numChannels=2;ob.channelBuffers32=ch;auto play=[&](double sec){double e=0;for(int i=0;i<sec*48000/512;i++){ProcessData d;d.numSamples=512;d.symbolicSampleSize=0;d.numOutputs=1;d.outputs=&ob;ap->process(d);for(float x:L)e+=x*x;if(i%8==0)spin(.02);}return sqrt(e/(sec*48000));};
 for(int pass=0;pass<2;pass++){ // open, use, close, and open again
  IPlugView*w=ec->createView("editor");ViewRect r;w->getSize(&r);NSWindow*win=[[NSWindow alloc]initWithContentRect:NSMakeRect(80,80,r.getWidth(),r.getHeight())styleMask:NSWindowStyleMaskTitled backing:NSBackingStoreBuffered defer:NO];win.releasedWhenClosed=NO;win.title=@"ThirdEye";[win makeKeyAndOrderFront:nil];[NSApp activateIgnoringOtherApps:YES];
  ok(w->isPlatformTypeSupported("NSView")==kResultTrue&&w->attached((__bridge void*)win.contentView,"NSView")==kResultOk,"panel attaches");web=nil;for(NSView*s in win.contentView.subviews)if([s isKindOfClass:[WKWebView class]])web=(WKWebView*)s;ok(web!=nil,"web view present");if(!web)return 1;
  for(int i=0;i<60&&![js(@"document.readyState==='complete'&&typeof S==='function'&&ready===1")boolValue];i++)spin(.25);
  ok([js(@"ready")intValue]==1,"page and plugin talk to each other");ok([js(@"$('iris').getAttribute('transform')!==null")boolValue],"eye draws");ok(![web acceptsFirstResponder],"space bar stays with the host");
  js(@"$('eye').dispatchEvent(new MouseEvent('click'));1");spin(.2);double e=play(1);spin(.4);printf("  level %.4f\n",e);ok(e>.02,"clicking the eye plays the pattern");ok([js(@"step")intValue]>=0,"steps light up");shot([NSString stringWithFormat:@"build/window-%d-play.png",pass]);
  if(pass==0){spin(1);NSTask*t=[NSTask launchedTaskWithLaunchPath:@"/usr/sbin/screencapture" arguments:@[@"-x",@"-o",[NSString stringWithFormat:@"-l%ld",(long)win.windowNumber],@"build/window-screen.png"]];[t waitUntilExit];ok(dark(@"build/window-screen.png")>.2,"panel is really drawn on screen");}
  js(@"$('eye').dispatchEvent(new MouseEvent('click'));1");spin(.2);play(1);double q=play(.3);ok(q<.001,"clicking it again stops");
  js(@"(()=>{cs[0].dispatchEvent(new PointerEvent('pointerdown',{bubbles:true}));dispatchEvent(new PointerEvent('pointerup'))})();1");spin(.3);ok(((int)(ec->getParamNormalized(24)*295+.5)&1)==1,"clicking a step turns the step on");
  js(@"load(2);1");spin(.3);ok(ec->getParamNormalized(16)>.5&&fabs(ec->getParamNormalized(4)-.78)<.001,"preset loads");shot([NSString stringWithFormat:@"build/window-%d-acid.png",pass]);
  ok(ec->getParamNormalized(40)<.001,"older presets keep the original kick");js(@"load(9);1");spin(.3);ok(fabs(ec->getParamNormalized(40)-2/12.)<.001,"kick preset loads");
  js(@"$('kr').click();1");spin(.3);ok(fabs(ec->getParamNormalized(40)-3/12.)<.001,"next kick button");play(.6);
  js(@"load(0);one(14,0);pick;kick(9);1");spin(.3);ok(ec->getParamNormalized(14)>.7,"choosing a kick turns it up");double kq=play(.3);printf("  kick level %.4f\n",kq);ok(kq>.02,"choosing a kick plays it");play(1.5);
  NSString*T=[NSTemporaryDirectory() stringByAppendingPathComponent:@"ThirdEye"];NSFileManager*fm=NSFileManager.defaultManager;for(NSString*x in @[@"Third Eye bass F.mid",@"Third Eye kick Hardstyle F.wav"])[fm removeItemAtPath:[T stringByAppendingPathComponent:x] error:nil];
  for(NSString*x in @[@"dm",@"dk"]){js([NSString stringWithFormat:@"$('%@').dispatchEvent(new PointerEvent('pointerdown',{bubbles:true}));1",x]);spin(.2);js(@"dispatchEvent(new PointerEvent('pointerup'));1");spin(.1);}
  NSData*md=[NSData dataWithContentsOfFile:[T stringByAppendingPathComponent:@"Third Eye bass F.mid"]],*wd=[NSData dataWithContentsOfFile:[T stringByAppendingPathComponent:@"Third Eye kick Hardstyle F.wav"]];ok(md.length>100&&!memcmp(md.bytes,"MThd",4),"pressing Drag bassline writes a MIDI file");ok(wd.length>20000&&!memcmp(wd.bytes,"RIFF",4),"pressing Drag kick writes a WAV");shot([NSString stringWithFormat:@"build/window-%d-kick.png",pass]);js(@"$('kb').click();1");spin(.2);shot([NSString stringWithFormat:@"build/window-%d-kickmenu.png",pass]);
  js(@"load(0);1");spin(.2);ok(w->removed()==kResultOk,"panel closes");w->release();[win close];spin(.3);}
 k->setActive(0);ap->release();ec->release();k->terminate();k->release();printf("%d failed\n",fails);return fails!=0;}}
