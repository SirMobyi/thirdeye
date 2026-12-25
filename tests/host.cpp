#include "pluginterfaces/base/ipluginbase.h"
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivstcomponent.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#include "pluginterfaces/vst/ivstevents.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "pluginterfaces/gui/iplugview.h"
#include "pluginterfaces/vst/ivstprocesscontext.h"
// Offline test host: renders a list of notes and parameter changes to raw float stereo.
// usage: host <plugin binary> in.txt out.raw samplerate [bpm: the host transport runs, starting at beat 0]
#include <dlfcn.h>
#include <vector>
#include <string>
#include <map>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cmath>
#include <chrono>
using namespace Steinberg;using namespace Steinberg::Vst;
#define RC tresult PLUGIN_API queryInterface(const TUID,void**o)override{*o=0;return kNoInterface;}uint32 PLUGIN_API addRef()override{return 1;}uint32 PLUGIN_API release()override{return 1;}
struct EL:IEventList{RC std::vector<Event>e;int32 PLUGIN_API getEventCount()override{return e.size();}tresult PLUGIN_API getEvent(int32 i,Event&x)override{x=e[i];return 0;}tresult PLUGIN_API addEvent(Event&x)override{e.push_back(x);return 0;}};
struct PQ:IParamValueQueue{RC ParamID id;double v;ParamID PLUGIN_API getParameterId()override{return id;}int32 PLUGIN_API getPointCount()override{return 1;}tresult PLUGIN_API getPoint(int32,int32&o,ParamValue&x)override{o=0;x=v;return 0;}tresult PLUGIN_API addPoint(int32,ParamValue,int32&)override{return 0;}};
struct PC:IParameterChanges{RC std::vector<PQ>q;int32 PLUGIN_API getParameterCount()override{return q.size();}IParamValueQueue*PLUGIN_API getParameterData(int32 i)override{return&q[i];}IParamValueQueue*PLUGIN_API addParameterData(const ParamID&,int32&)override{return 0;}};
int main(int c,char**v){ // host mode in.txt out.raw sr
 void*lib=dlopen(v[1],RTLD_NOW);if(!lib){puts(dlerror());return 1;}auto gf=(IPluginFactory*(*)())dlsym(lib,"GetPluginFactory");
 PClassInfo ci;gf()->getClassInfo(0,&ci);IComponent*k=0;gf()->createInstance(ci.cid,(FIDString)IComponent_iid,(void**)&k);IAudioProcessor*ap=0;IEditController*ec=0;k->queryInterface(IAudioProcessor_iid,(void**)&ap);k->queryInterface(IEditController_iid,(void**)&ec);k->initialize(0);double sr=atof(v[4]);int BS=256;ProcessSetup ps{kRealtime,kSample32,BS,sr};ap->setupProcessing(ps);k->setActive(1);ap->setProcessing(1);
 struct It{double t;char ty;double a,b;};std::vector<It>it;FILE*f=fopen(v[2],"r");It x;while(fscanf(f,"%lf %c %lf %lf",&x.t,&x.ty,&x.a,&x.b)==4)it.push_back(x);double end=it.back().t;FILE*o=fopen(v[3],"wb");size_t i=0;std::vector<float>L(BS),R(BS),I(BS*2);auto t0=std::chrono::steady_clock::now();
 for(long n=0;n<end*sr;n+=BS){EL el;PC pc;while(i<it.size()&&it[i].t*sr<n+BS){auto&q=it[i++];Event e{};e.sampleOffset=std::max(0L,(long)(q.t*sr)-n);if(q.ty=='n'){e.type=0;e.noteOn.pitch=(int16)q.a;e.noteOn.velocity=q.b;el.e.push_back(e);}else if(q.ty=='f'){e.type=1;e.noteOff.pitch=(int16)q.a;el.e.push_back(e);}else if(q.ty=='p'){PQ z;z.id=(int)q.a;z.v=q.b;pc.q.push_back(z);}}
  float*ch[2]={L.data(),R.data()};AudioBusBuffers ob;ob.numChannels=2;ob.channelBuffers32=ch;ProcessContext px{};px.state=ProcessContext::kTempoValid;px.tempo=140;if(c>5){px.tempo=atof(v[5]);px.state|=ProcessContext::kPlaying|ProcessContext::kProjectTimeMusicValid;px.projectTimeMusic=n/sr*px.tempo/60;}ProcessData d;d.numSamples=BS;d.symbolicSampleSize=0;d.numOutputs=1;d.outputs=&ob;d.inputEvents=&el;d.inputParameterChanges=&pc;d.processContext=&px;ap->process(d);for(int j=0;j<BS;j++){I[2*j]=L[j];I[2*j+1]=R[j];}fwrite(I.data(),4,BS*2,o);}
 fclose(o);double el=std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count();printf("%.1fs audio, cpu %.2f%%\n",end,100*el/end);
 ap->release();ec->release();k->terminate();k->release();}
