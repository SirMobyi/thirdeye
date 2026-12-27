// The panel is a WKWebView showing the page built into this file. Cocoa is reached through the Objective-C runtime.
#include "gui.h"
#ifdef __APPLE__
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
// small C++ runtime, so the plugin links against the system library only
void*operator new(size_t n){void*p=malloc(n);if(!p)abort();return p;}void operator delete(void*p)noexcept{free(p);}void operator delete(void*p,size_t)noexcept{free(p);}
extern "C" __attribute__((visibility("hidden"))) void __cxa_pure_virtual(){abort();}
extern "C" const char slw_html[];
typedef void*id;typedef void*SEL;typedef void*Class;typedef signed char BOOL_;
struct Rect{double x,y,w,h;};struct Pt{double x,y;};
static struct RT{Class(*cls)(const char*);SEL(*sel)(const char*);Class(*alloc)(Class,const char*,size_t);void(*reg)(Class);
#if defined(__arm64__)
 bool
#else
 BOOL_
#endif
 (*add)(Class,SEL,void*,const char*);void*msg;void*(*push)();void(*pop)(void*);void(*assoc)(id,const void*,id,uintptr_t);id(*getassoc)(id,const void*);bool ok=false;id(*imp)(Class,SEL);Class web=0,han=0;void(*drag)(id,SEL,id)=0,(*up)(id,SEL,id)=0;}rt;
static const char KEY=0;
template<class R,class...A>static R M(id o,const char*s,A...a){return((R(*)(id,SEL,A...))rt.msg)(o,rt.sel(s),a...);}
struct Gui{char file[1024];id web,ctl,han;void(*cb)(void*,const char*);void*ctx;};
static bool no1(id,SEL){return false;}static bool noKey(id,SEL,id){return false;}static bool yesMouse(id,SEL,id){return true;}
static void onMsg(id self,SEL,id,id m){Gui*g=(Gui*)rt.getassoc(self,&KEY);if(!g||!g->cb)return;id b=M<id>(m,"body");if(!b||!M<bool>(b,"isKindOfClass:",rt.cls("NSString")))return;const char*s=M<const char*>(b,"UTF8String");if(s)g->cb(g->ctx,s);}
static id str(const char*s){return M<id>((id)rt.cls("NSString"),"stringWithUTF8String:",s);}
// the web view sees the real mouse events, so an armed file starts a native drag that any host accepts like a file from Finder
static void onDrag(id self,SEL s,id ev){Gui*g=(Gui*)rt.getassoc(self,&KEY);if(!g||!g->file[0]){if(rt.drag)rt.drag(self,s,ev);return;}
 id path=str(g->file);g->file[0]=0;id url=M<id>((id)rt.cls("NSURL"),"fileURLWithPath:",path),icon=M<id>(M<id>((id)rt.cls("NSWorkspace"),"sharedWorkspace"),"iconForFile:",path);
 id it=M<id>(M<id>((id)rt.cls("NSDraggingItem"),"alloc"),"initWithPasteboardWriter:",url);Pt p=M<Pt>(self,"convertPoint:fromView:",M<Pt>(ev,"locationInWindow"),(id)nullptr);
 M<void>(it,"setDraggingFrame:contents:",Rect{p.x-24,p.y-24,48,48},icon);M<id>(self,"beginDraggingSessionWithItems:event:source:",M<id>((id)rt.cls("NSArray"),"arrayWithObject:",it),ev,g->han);M<void>(it,"release");}
static unsigned long dragMask(id,SEL,id,long){return 1;} // copy
static void dragEnd(id self,SEL,id,Pt,unsigned long op){Gui*g=(Gui*)rt.getassoc(self,&KEY);if(!g||!g->web)return;id w=M<id>(g->web,"window");
 // the page never saw the button come up
 if(w&&rt.up){id e=M<id>((id)rt.cls("NSEvent"),"mouseEventWithType:location:modifierFlags:timestamp:windowNumber:context:eventNumber:clickCount:pressure:",2ul,M<Pt>(w,"mouseLocationOutsideOfEventStream"),0ul,M<double>(M<id>((id)rt.cls("NSProcessInfo"),"processInfo"),"systemUptime"),M<long>(w,"windowNumber"),(id)nullptr,0l,1l,0.f);if(e)rt.up(g->web,rt.sel("mouseUp:"),e);}
 gui_eval(g,op?"dropped(1)":"dropped(0)");}
static bool boot(){if(rt.ok)return true;void*o=dlopen("/usr/lib/libobjc.A.dylib",RTLD_LAZY);dlopen("/System/Library/Frameworks/AppKit.framework/AppKit",RTLD_LAZY);if(!o||!dlopen("/System/Library/Frameworks/WebKit.framework/WebKit",RTLD_LAZY))return false;
#define G(f,n) *(void**)&rt.f=dlsym(o,n);if(!rt.f)return false;
 G(cls,"objc_getClass")G(sel,"sel_registerName")G(alloc,"objc_allocateClassPair")G(reg,"objc_registerClassPair")G(add,"class_addMethod")G(msg,"objc_msgSend")G(push,"objc_autoreleasePoolPush")G(pop,"objc_autoreleasePoolPop")G(assoc,"objc_setAssociatedObject")G(getassoc,"objc_getAssociatedObject")G(imp,"class_getMethodImplementation")
 Class wk=rt.cls("WKWebView");if(!wk)return false;char n[64];                       // unique names, so two builds can coexist in one host
 snprintf(n,64,"ThirdEyeWeb_%p_%08x",(void*)&rt,arc4random());rt.web=rt.alloc(wk,n,0);if(!rt.web)return false;
 rt.add(rt.web,rt.sel("acceptsFirstResponder"),(void*)no1,"B@:");rt.add(rt.web,rt.sel("performKeyEquivalent:"),(void*)noKey,"B@:@");rt.add(rt.web,rt.sel("acceptsFirstMouse:"),(void*)yesMouse,"B@:@");rt.drag=(void(*)(id,SEL,id))rt.imp(wk,rt.sel("mouseDragged:"));rt.up=(void(*)(id,SEL,id))rt.imp(wk,rt.sel("mouseUp:"));rt.add(rt.web,rt.sel("mouseDragged:"),(void*)onDrag,"v@:@");rt.reg(rt.web); // space bar stays with the host
 snprintf(n,64,"ThirdEyeMsg_%p_%08x",(void*)&rt,arc4random());rt.han=rt.alloc(rt.cls("NSObject"),n,0);if(!rt.han)return false;
 rt.add(rt.han,rt.sel("userContentController:didReceiveScriptMessage:"),(void*)onMsg,"v@:@@");rt.add(rt.han,rt.sel("draggingSession:sourceOperationMaskForDraggingContext:"),(void*)dragMask,"Q@:@q");rt.add(rt.han,rt.sel("draggingSession:endedAtPoint:operation:"),(void*)dragEnd,"v@:@{CGPoint=dd}Q");rt.reg(rt.han);return rt.ok=true;}
void*gui_open(void*parent,int w,int h,void(*cb)(void*,const char*),void*ctx){if(!parent||!boot())return nullptr;void*pool=rt.push();
 Gui*g=(Gui*)calloc(1,sizeof(Gui));g->cb=cb;g->ctx=ctx;id cfg=M<id>((id)rt.cls("WKWebViewConfiguration"),"new");g->ctl=M<id>(cfg,"userContentController");M<id>(g->ctl,"retain");
 g->han=M<id>((id)rt.han,"new");rt.assoc(g->han,&KEY,(id)g,0);M<void>(g->ctl,"addScriptMessageHandler:name:",g->han,str("slw"));
 g->web=M<id>(M<id>((id)rt.web,"alloc"),"initWithFrame:configuration:",Rect{0,0,(double)w,(double)h},cfg);M<void>(cfg,"release");
 if(!g->web){rt.pop(pool);gui_close(g);return nullptr;}
 rt.assoc(g->web,&KEY,(id)g,0);
 if(M<bool>(g->web,"respondsToSelector:",rt.sel("_setDrawsBackground:")))M<void>(g->web,"_setDrawsBackground:",(bool)false);
 M<id>(g->web,"loadHTMLString:baseURL:",str(slw_html),(id)nullptr);M<void>((id)parent,"addSubview:",g->web);rt.pop(pool);return g;}
void gui_close(void*p){Gui*g=(Gui*)p;if(!g)return;void*pool=rt.push();g->cb=nullptr;if(g->han)rt.assoc(g->han,&KEY,nullptr,0);
 if(g->ctl){M<void>(g->ctl,"removeScriptMessageHandlerForName:",str("slw"));M<void>(g->ctl,"release");}
 if(g->web){rt.assoc(g->web,&KEY,nullptr,0);M<void>(g->web,"stopLoading");M<void>(g->web,"removeFromSuperview");M<void>(g->web,"release");}if(g->han)M<void>(g->han,"release");rt.pop(pool);free(g);}
void gui_eval(void*p,const char*js){Gui*g=(Gui*)p;if(!g||!g->web)return;void*pool=rt.push();M<void>(g->web,"evaluateJavaScript:completionHandler:",str(js),(void*)nullptr);rt.pop(pool);}
void gui_arm(void*p,const char*f){Gui*g=(Gui*)p;if(!g)return;if(f&&strlen(f)<sizeof g->file)strcpy(g->file,f);else g->file[0]=0;}
#else
void gui_arm(void*,const char*){}
void*gui_open(void*,int,int,void(*)(void*,const char*),void*){return nullptr;}void gui_close(void*){}void gui_eval(void*,const char*){}
#endif
