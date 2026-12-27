// Third Eye VST3: one object acts as processor and controller. No network, no accounts. The only files it writes are the ones you drag out, in the temporary folder.
#include "pluginterfaces/base/funknown.h"
#include "pluginterfaces/base/ipluginbase.h"
#include "pluginterfaces/base/ibstream.h"
#include "pluginterfaces/gui/iplugview.h"
#include "pluginterfaces/vst/ivstcomponent.h"
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "pluginterfaces/vst/ivstevents.h"
#include "pluginterfaces/vst/ivstmidicontrollers.h"
#include "pluginterfaces/vst/ivstprocesscontext.h"
#include <stdio.h>
#include <stdlib.h>
#include "engine.h"
#include "gui.h"
#include "export.h"
#ifdef __APPLE__
#include <sys/stat.h>
#include <unistd.h>
#endif
using namespace Steinberg;using namespace Steinberg::Vst;
#define SAME(a,b) FUnknownPrivate::iidEqual(a,b##_iid)
static const TUID CID=INLINE_UID(0x37B1E0A4,0x5D2C4E8B,0xA16F92C3,0x3E7E0E7E);
static void u16(char16*d,const char*s,int n=128){int i=0;for(;s[i]&&i<n-1;i++)d[i]=(char16)(unsigned char)s[i];d[i]=0;}
static float a01(double v){return v>0?(v<1?(float)v:1.f):0.f;}   // also turns NaN into 0

class Plug;
class View:public IPlugView{
 std::atomic<int32> rc{1};Plug*pl;void*gui=nullptr;IPlugFrame*fr=nullptr;
public:
 View(Plug*p);virtual ~View();
 tresult PLUGIN_API queryInterface(const TUID i,void**o)override{if(SAME(i,FUnknown)||SAME(i,IPlugView)){addRef();*o=(IPlugView*)this;return kResultOk;}*o=nullptr;return kNoInterface;}
 uint32 PLUGIN_API addRef()override{return ++rc;}uint32 PLUGIN_API release()override{int32 r=--rc;if(!r)delete this;return r;}
 tresult PLUGIN_API isPlatformTypeSupported(FIDString t)override{
#ifdef __APPLE__
  return t&&!strcmp(t,kPlatformTypeNSView)?kResultTrue:kResultFalse;
#else
  (void)t;return kResultFalse;
#endif
 }
 tresult PLUGIN_API attached(void*parent,FIDString t)override{if(isPlatformTypeSupported(t)!=kResultTrue||gui)return kResultFalse;gui=gui_open(parent,GUI_W,GUI_H,cb,this);return gui?kResultOk:kResultFalse;}
 tresult PLUGIN_API removed()override{if(gui){gui_close(gui);gui=nullptr;silence();}return kResultOk;}
 tresult PLUGIN_API onWheel(float)override{return kResultFalse;}
 tresult PLUGIN_API onKeyDown(char16,int16,int16)override{return kResultFalse;}
 tresult PLUGIN_API onKeyUp(char16,int16,int16)override{return kResultFalse;}
 tresult PLUGIN_API getSize(ViewRect*r)override{if(!r)return kInvalidArgument;*r=ViewRect(0,0,GUI_W,GUI_H);return kResultOk;}
 tresult PLUGIN_API onSize(ViewRect*r)override{return r?kResultOk:kInvalidArgument;}
 tresult PLUGIN_API onFocus(TBool)override{return kResultOk;}
 tresult PLUGIN_API setFrame(IPlugFrame*f)override{fr=f;return kResultOk;}
 tresult PLUGIN_API canResize()override{return kResultFalse;}
 tresult PLUGIN_API checkSizeConstraint(ViewRect*r)override{if(!r)return kInvalidArgument;r->right=r->left+GUI_W;r->bottom=r->top+GUI_H;return kResultOk;}
 static void cb(void*self,const char*m){((View*)self)->msg(m);}
 void msg(const char*m);void silence();void carry(char what);
};
class Plug:public IComponent,public IAudioProcessor,public IEditController,public IMidiMapping,public IProcessContextRequirements{
 std::atomic<int32> rc{1};IComponentHandler*h=nullptr;
public:
 Engine E;
 // clicks on the panel reach the audio thread through a one-writer, one-reader queue
 std::atomic<uint32_t> qw{0},qr{0};struct{uint8_t n,v;}q[64];int uiNote=-1;
 void push(int n,int v){uint32_t w=qw;if(w-qr.load()>=64)return;q[w&63]={(uint8_t)n,(uint8_t)v};qw=w+1;}
 virtual ~Plug(){if(h)h->release();}
 tresult PLUGIN_API queryInterface(const TUID i,void**o)override{*o=nullptr;
  if(SAME(i,FUnknown)||SAME(i,IPluginBase)||SAME(i,IComponent))*o=(IComponent*)this;else if(SAME(i,IAudioProcessor))*o=(IAudioProcessor*)this;else if(SAME(i,IEditController))*o=(IEditController*)this;
  else if(SAME(i,IMidiMapping))*o=(IMidiMapping*)this;else if(SAME(i,IProcessContextRequirements))*o=(IProcessContextRequirements*)this;
  if(!*o)return kNoInterface;addRef();return kResultOk;}
 uint32 PLUGIN_API addRef()override{return ++rc;}uint32 PLUGIN_API release()override{int32 r=--rc;if(!r)delete this;return r;}
 tresult PLUGIN_API initialize(FUnknown*)override{return kResultOk;}
 tresult PLUGIN_API terminate()override{if(h){h->release();h=nullptr;}return kResultOk;}
 // component
 tresult PLUGIN_API getControllerClassId(TUID)override{return kNotImplemented;}
 tresult PLUGIN_API setIoMode(IoMode)override{return kNotImplemented;}
 int32 PLUGIN_API getBusCount(MediaType t,BusDirection d)override{return(t==kAudio&&d==kOutput)||(t==kEvent&&d==kInput)?1:0;}
 tresult PLUGIN_API getBusInfo(MediaType t,BusDirection d,int32 i,BusInfo&b)override{if(i||!getBusCount(t,d))return kInvalidArgument;b.mediaType=t;b.direction=d;b.busType=kMain;b.flags=BusInfo::kDefaultActive;
  b.channelCount=t==kAudio?2:16;u16(b.name,t==kAudio?"Stereo Out":"MIDI In");return kResultOk;}
 tresult PLUGIN_API getRoutingInfo(RoutingInfo&,RoutingInfo&)override{return kNotImplemented;}
 tresult PLUGIN_API activateBus(MediaType t,BusDirection d,int32 i,TBool)override{return i==0&&getBusCount(t,d)?kResultOk:kInvalidArgument;}
 tresult PLUGIN_API setActive(TBool a)override{if(a)E.reset();return kResultOk;}
 tresult PLUGIN_API setState(IBStream*s)override{if(!s)return kInvalidArgument;char m[4];int32 n=0;uint32_t c=0;if(s->read(m,4,&n)!=kResultOk||n!=4||memcmp(m,"3EY1",4))return kResultFalse;
  if(s->read(&c,4,&n)!=kResultOk||n!=4||c>512)return kResultFalse;for(uint32_t i=0;i<c;i++){float f;if(s->read(&f,4,&n)!=kResultOk||n!=4)return kResultFalse;if(P_SAVED(i))E.p[i]=a01(f);}
  for(int i=c;i<P_COUNT;i++)if(P_SAVED(i))E.p[i]=PI[i].def;return kResultOk;}   // a set saved by an older version
 tresult PLUGIN_API getState(IBStream*s)override{if(!s)return kInvalidArgument;uint32_t c=P_COUNT;s->write((void*)"3EY1",4);s->write(&c,4);for(uint32_t i=0;i<c;i++){float f=E.p[i];s->write(&f,4);}return kResultOk;}
 // processor
 tresult PLUGIN_API setBusArrangements(SpeakerArrangement*,int32 ni,SpeakerArrangement*o,int32 no)override{return ni==0&&no==1&&o&&o[0]==SpeakerArr::kStereo?kResultTrue:kResultFalse;}
 tresult PLUGIN_API getBusArrangement(BusDirection d,int32 i,SpeakerArrangement&a)override{if(d!=kOutput||i)return kInvalidArgument;a=SpeakerArr::kStereo;return kResultOk;}
 tresult PLUGIN_API canProcessSampleSize(int32 s)override{return s==kSample32?kResultTrue:kResultFalse;}
 uint32 PLUGIN_API getLatencySamples()override{return 0;}
 tresult PLUGIN_API setupProcessing(ProcessSetup&s)override{if(s.symbolicSampleSize!=kSample32||s.sampleRate<8000)return kResultFalse;E.setRate(s.sampleRate);return kResultOk;}
 tresult PLUGIN_API setProcessing(TBool)override{return kResultOk;}
 uint32 PLUGIN_API getTailSamples()override{return 48000;}
 uint32 PLUGIN_API getProcessContextRequirements()override{return kNeedTempo|kNeedProjectTimeMusic|kNeedTransportState;}
 tresult PLUGIN_API process(ProcessData&d)override{
  if(d.processContext&&(d.processContext->state&ProcessContext::kTempoValid)&&d.processContext->tempo>0)E.tempo=(float)d.processContext->tempo;
  {auto*c=d.processContext;E.transport(c&&(c->state&ProcessContext::kPlaying),c&&(c->state&ProcessContext::kProjectTimeMusicValid),c?c->projectTimeMusic:0);}
  // automation is applied at its own sample position, merged with the notes
  struct Pt{int32 at;uint32 id;float v;}pt[256];int np=0;
  if(d.inputParameterChanges)for(int32 i=0,n=d.inputParameterChanges->getParameterCount();i<n;i++)if(auto*pq=d.inputParameterChanges->getParameterData(i)){int32 c=pq->getPointCount(),of;ParamValue v;ParamID id=pq->getParameterId();if(id>=P_COUNT)continue;
   for(int32 k=0;k<c;k++)if(pq->getPoint(k,of,v)==kResultOk){if(np<256)pt[np++]={of<0?0:of>d.numSamples?d.numSamples:of,id,a01(v)};else if(k==c-1)E.p[id]=a01(v);}}
  for(int i=1;i<np;i++){Pt t=pt[i];int j=i;for(;j>0&&pt[j-1].at>t.at;j--)pt[j]=pt[j-1];pt[j]=t;}
  while(qr!=qw){uint32_t r=qr;auto k=q[r&63];qr=r+1;if(k.v)E.noteOn(k.n,k.v/127.f);else E.noteOff(k.n);}
  float*L=nullptr,*R=nullptr;float dump[2][64];int32 N=d.numSamples;
  if(d.numOutputs>0&&d.outputs&&d.outputs[0].channelBuffers32&&d.outputs[0].numChannels>0){L=d.outputs[0].channelBuffers32[0];if(d.outputs[0].numChannels>1)R=d.outputs[0].channelBuffers32[1];}
  int32 at=0,ne=d.inputEvents?d.inputEvents->getEventCount():0;
  int ip=0;auto fill=[&](int32 to){while(at<to){int32 c=to-at;if(!L||!R)c=c<64?c:64;E.render(L?L+at:dump[0],R?R+at:dump[1],c);at+=c;}};
  auto run=[&](int32 to){while(ip<np&&pt[ip].at<=to){fill(pt[ip].at);E.p[pt[ip].id]=pt[ip].v;ip++;}fill(to);};
  for(int32 i=0;i<ne;i++){Event e;if(d.inputEvents->getEvent(i,e)!=kResultOk)continue;int32 o=e.sampleOffset<0?0:e.sampleOffset>N?N:e.sampleOffset;run(o);
   if(e.type==Event::kNoteOnEvent)E.noteOn(e.noteOn.pitch,e.noteOn.velocity);else if(e.type==Event::kNoteOffEvent)E.noteOff(e.noteOff.pitch);}
  run(N);if(d.numOutputs>0&&d.outputs)d.outputs[0].silenceFlags=0;return kResultOk;}
 // controller
 tresult PLUGIN_API setComponentState(IBStream*s)override{return setState(s);}
 int32 PLUGIN_API getParameterCount()override{return P_COUNT;}
 tresult PLUGIN_API getParameterInfo(int32 i,ParameterInfo&o)override{if(i<0||i>=P_COUNT)return kInvalidArgument;memset(&o,0,sizeof o);o.id=i;u16(o.title,PI[i].name);u16(o.shortTitle,PI[i].name);u16(o.units,PI[i].unit);o.stepCount=PI[i].steps;o.defaultNormalizedValue=PI[i].def;o.unitId=0;
  o.flags=PI[i].hidden?(int32)ParameterInfo::kIsHidden:(int32)ParameterInfo::kCanAutomate;return kResultOk;}
 tresult PLUGIN_API getParamStringByValue(ParamID i,ParamValue v,String128 s)override{if(i>=P_COUNT)return kInvalidArgument;char b[64];double x=a01(v);static const char*SA[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
  if(P_STEP(i)){int c=(int)(x*STEPN+.5);snprintf(b,64,"%s%s%s %+d",c&1?"On":"Off",c&2?" accent":"",c&4?" slide":"",(c>>3)-12);}
  else if(i==P_SCALE)snprintf(b,64,"%s",SCALE_NAME[(int)(x*(NSCALE-1)+.5)]);else if(i==P_KSTY)snprintf(b,64,"%s",KICK[(int)(x*(NKICK-1)+.5)].name);else if(i==P_ROOT)snprintf(b,64,"%s",SA[(int)(x*11+.5)]);
  else if(PI[i].steps)snprintf(b,64,"%s",i==P_TYPE?(x>.5?"Acid":"Psy"):i==P_MODE?(x>.5?"Keys":"Pattern"):i==P_LABELS?(x>.5?"Sargam":"C D E"):(x>.5?"On":"Off"));
  else if(i==P_CUT)snprintf(b,64,"%.0f",pow(2,5.32+8*x));else if(i==P_DECAY)snprintf(b,64,"%.0f",12+750*x*x);else if(i==P_GLIDE)snprintf(b,64,"%.0f",2+140*x*x);else if(i==P_LEN)snprintf(b,64,"%.0f",12+100*x);
  else if(i==P_VOL){if(x<.002)snprintf(b,64,"-inf");else snprintf(b,64,"%.1f",-45+48*x*(2-x));}else snprintf(b,64,"%.0f",x*100);u16(s,b);return kResultOk;}
 tresult PLUGIN_API getParamValueByString(ParamID i,TChar*s,ParamValue&v)override{if(i>=P_COUNT||!s)return kInvalidArgument;char b[64];int k=0;for(;s[k]&&k<63;k++)b[k]=(char)s[k];b[k]=0;
  if(PI[i].steps){for(int q=0;q<=PI[i].steps;q++){String128 t;getParamStringByValue(i,(double)q/PI[i].steps,t);int z=0;for(;t[z]&&(char)t[z]==b[z];z++);if(!t[z]&&!b[z]){v=(double)q/PI[i].steps;return kResultOk;}}return kResultFalse;}
  double x=atof(b);if(i==P_CUT)x=(log2(fmax(x,1))-5.32)/8;else if(i==P_DECAY)x=sqrt(fmax(0,(x-12)/750));else if(i==P_GLIDE)x=sqrt(fmax(0,(x-2)/140));else if(i==P_LEN)x=(x-12)/100;else if(i==P_VOL)x=b[0]=='-'&&b[1]=='i'?0:1-sqrt(fmax(0,1-(x+45)/48));else x/=100;v=a01(x);return kResultOk;}
 ParamValue PLUGIN_API normalizedParamToPlain(ParamID,ParamValue v)override{return v;}
 ParamValue PLUGIN_API plainParamToNormalized(ParamID,ParamValue v)override{return v;}
 ParamValue PLUGIN_API getParamNormalized(ParamID i)override{return i<P_COUNT?(double)E.p[i].load():0;}
 tresult PLUGIN_API setParamNormalized(ParamID i,ParamValue v)override{if(i>=P_COUNT)return kInvalidArgument;E.p[i]=a01(v);return kResultOk;}
 tresult PLUGIN_API setComponentHandler(IComponentHandler*n)override{if(n)n->addRef();if(h)h->release();h=n;return kResultOk;}
 IPlugView*PLUGIN_API createView(FIDString n)override{return n&&!strcmp(n,ViewType::kEditor)?new View(this):nullptr;}
 tresult PLUGIN_API getMidiControllerAssignment(int32 b,int16,CtrlNumber c,ParamID&id)override{if(b)return kResultFalse;if(c==kCtrlModWheel)id=P_MOD;else if(c==kPitchBend)id=P_BEND;else return kResultFalse;return kResultTrue;}
 void begin(int i){if(h)h->beginEdit(i);}void end(int i){if(h)h->endEdit(i);}void edit(int i,float v){E.p[i]=a01(v);if(h)h->performEdit(i,a01(v));}
};
View::View(Plug*p):pl(p){pl->addRef();}
View::~View(){if(gui)gui_close(gui);pl->release();}
void View::silence(){if(pl->E.p[P_PLAY]>.5f)pl->edit(P_PLAY,0);if(pl->uiNote>=0){pl->push(pl->uiNote,0);pl->uiNote=-1;}}
// writes the file and arms the panel, so the next mouse move starts a normal macOS file drag. The file stays: Live reads it after the drop has ended.
void View::carry(char what){
#ifdef __APPLE__
 char d[700],f[1000];size_t n=confstr(_CS_DARWIN_USER_TEMP_DIR,d,600);if(!n||n>600)return;strcat(d,"ThirdEye");mkdir(d,0700);
 static const char*NN[]={"C","Csharp","D","Dsharp","E","F","Fsharp","G","Gsharp","A","Asharp","B"};Engine&E=pl->E;int b=E.baseOut;if(b<0)b=E.root();bool ok=false;
 if(what=='m'){int c[16];for(int i=0;i<16;i++)c[i]=E.code(i);MidiNote v[16];int k=pattern_notes(c,b,E.p[P_LEN],v);snprintf(f,sizeof f,"%s/Third Eye bass %s.mid",d,NN[b%12]);unlink(f);ok=k&&write_midi(f,"Third Eye bass",v,k);}
 else if(what=='k'){enum{SR=48000,N=SR*8/5};float*x=(float*)calloc(N,sizeof(float));if(!x)return;int s=(int)(E.p[P_KSTY]*(NKICK-1)+.5f),e=0;float hz=Engine::kickHz(b);
  if(s){KickVoice v;v.hit(s);for(int i=0;i<N;i++)x[i]=v.run(SR,hz,15/E.tempo)*.9f;}else{float ph=0;for(int i=0;i<N;i++){float t=i/(float)SR;ph+=(hz+230*expf(-t/.028f)+1500*expf(-t/.004f))/SR;x[i]=sinf(TAU*ph)*expf(-t/.062f)*.9f;}}
  for(int i=0;i<N;i++)if(fabsf(x[i])>.0005f)e=i;e=e+480<N?e+480:N;for(int i=0;i<480&&e-1-i>=0;i++)x[e-1-i]*=i/480.f;
  snprintf(f,sizeof f,"%s/Third Eye kick %s %s.wav",d,KICK[s].name,NN[b%12]);unlink(f);ok=write_wav(f,x,e,SR);free(x);}
 if(gui)gui_arm(gui,ok?f:nullptr);
#else
 (void)what;
#endif
}
void View::msg(const char*m){int i=0,v=0;float f=0;
 switch(m[0]){
 case'p':{char b[1800];int n=snprintf(b,sizeof b,"S([");for(int k=0;k<P_COUNT;k++)n+=snprintf(b+n,sizeof b-n,"%s%d.%05d",k?",":"",(int)pl->E.p[k].load(),(int)((pl->E.p[k].load()-(int)pl->E.p[k].load())*100000+.5f)%100000);
  n+=snprintf(b+n,sizeof b-n,"],[");int c=0;for(int k=0;k<128;k++)if(pl->E.lit[k])n+=snprintf(b+n,sizeof b-n,"%s%d",c++?",":"",k);int lv=(int)(pl->E.level*100);snprintf(b+n,sizeof b-n,"],%d.%02d,%d,%d)",lv/100,lv%100,pl->E.stepOut.load(),(int)(pl->E.envOut*1000));if(gui)gui_eval(gui,b);break;}
 case'D':carry(m[1]);break;case'd':if(gui)gui_arm(gui,nullptr);break;case'k':pl->E.tryKick=true;break;
 case'b':if(sscanf(m+1,"%d",&i)==1&&i>=0&&(P_SAVED(i)||i==P_PLAY))pl->begin(i);break;
 case'e':if(sscanf(m+1,"%d",&i)==1&&i>=0&&(P_SAVED(i)||i==P_PLAY))pl->end(i);break;
 case's':{const char*sp=m+1;char*e;i=(int)strtol(sp,&e,10);long w=strtol(e,&e,10);f=(float)w;if(*e=='.'){float d=.1f;for(e++;*e>='0'&&*e<='9';e++,d*=.1f)f+=(*e-'0')*d;}if(P_SAVED(i)||i==P_PLAY)pl->edit(i,f);break;} // locale-proof
 case'n':if(sscanf(m+1,"%d %d",&i,&v)==2&&i>=0&&i<128&&v>0&&v<128){pl->push(i+128,v);pl->uiNote=i+128;}break;
 case'f':if(sscanf(m+1,"%d",&i)==1&&i>=0&&i<128){pl->push(i+128,0);if(pl->uiNote==i+128)pl->uiNote=-1;}break;}}
class Factory:public IPluginFactory2{public:
 tresult PLUGIN_API queryInterface(const TUID i,void**o)override{if(SAME(i,FUnknown)||SAME(i,IPluginFactory)||SAME(i,IPluginFactory2)){*o=this;return kResultOk;}*o=nullptr;return kNoInterface;}
 uint32 PLUGIN_API addRef()override{return 1;}uint32 PLUGIN_API release()override{return 1;}
 tresult PLUGIN_API getFactoryInfo(PFactoryInfo*i)override{if(!i)return kInvalidArgument;*i=PFactoryInfo("Third Eye","","",PFactoryInfo::kUnicode);return kResultOk;}
 int32 PLUGIN_API countClasses()override{return 1;}
 tresult PLUGIN_API getClassInfo(int32 n,PClassInfo*i)override{if(n||!i)return kInvalidArgument;*i=PClassInfo(CID,PClassInfo::kManyInstances,kVstAudioEffectClass,"Third Eye");return kResultOk;}
 tresult PLUGIN_API getClassInfo2(int32 n,PClassInfo2*i)override{if(n||!i)return kInvalidArgument;*i=PClassInfo2(CID,PClassInfo::kManyInstances,kVstAudioEffectClass,"Third Eye",0,"Instrument|Synth","Third Eye","1.2.0",kVstVersionString);return kResultOk;}
 tresult PLUGIN_API createInstance(FIDString c,FIDString i,void**o)override{*o=nullptr;if(!c||memcmp(c,CID,16))return kNoInterface;auto*p=new Plug;tresult r=p->queryInterface(*(const TUID*)i,o);p->release();return r;}
};
static Factory FAC;
extern "C"{
SMTG_EXPORT_SYMBOL IPluginFactory*PLUGIN_API GetPluginFactory(){return &FAC;}
#ifdef __APPLE__
SMTG_EXPORT_SYMBOL bool bundleEntry(void*){return true;}SMTG_EXPORT_SYMBOL bool bundleExit(){return true;}
#else
SMTG_EXPORT_SYMBOL bool ModuleEntry(void*){return true;}SMTG_EXPORT_SYMBOL bool ModuleExit(){return true;}
#endif
}
