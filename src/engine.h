// Third Eye audio engine: one mono voice (saw to square, clean sub, 4-pole ladder), a 16-step pattern locked to the host, drive, stereo, duck and a guide kick.
#pragma once
#include <math.h>
#include <string.h>
#include <stdint.h>
#include <atomic>
#include "params.h"
static const float TAU=6.28318530718f;
static inline float clampf(float x,float a,float b){return x<a?a:x>b?b:x;}
static inline float tanhq(float x){x=clampf(x,-3,3);return x*(27+x*x)/(27+9*x*x);}
struct Ladder{float s[4]={0,0,0,0};
 inline float run(float x,float g,float k,bool three){float d=1/(1+g),G=g*d,S=((s[0]*G+s[1])*G+s[2])*G+s[3];S*=d;float G4=G*G*G*G,y=(G4*x+S)/(1+k*G4),u=tanhq(x-k*y),y3=0;
  for(int i=0;i<4;i++){float v=(u-s[i])*G,o=v+s[i];s[i]=o+v;u=o;if(i==2)y3=o;}return three?y3:u;}};
struct Half{float z[24]={0};int p=0; // 23-tap half-band, for coming down from double rate
 inline void push(float x){z[p]=x;if(++p>=24)p=0;}
 inline float out(){static const float c[6]={0.320728f,-0.099268f,0.051158f,-0.028693f,0.015730f,-0.009656f};int m=p-12;auto at=[&](int i){i%=24;if(i<0)i+=24;return z[i];};float o=.5f*at(m);for(int k=0;k<6;k++)o+=c[k]*(at(m-2*k-1)+at(m+2*k+1));return o;}};
class Engine{
public:
 std::atomic<float> p[P_COUNT];std::atomic<uint8_t> lit[128];std::atomic<float> level{0},envOut{0};std::atomic<int> stepOut{-1},baseOut{-1};std::atomic<bool> tryKick{false};float tempo=140;
 Engine(){for(int i=0;i<P_COUNT;i++)p[i]=PI[i].def;for(auto&l:lit)l=0;setRate(44100);}
 void setRate(double r){sr=(float)r;reset();}
 void reset(){for(int i=0;i<P_COUNT;i++)s[i]=p[i];lad=Ladder();hb=Half();ph=0;amp=0;fe=0;gate=false;tail=0;tailv=0;last=0;nheld=0;pos=0;lastStep=-1;kt=9;kv=KickVoice();run_=false;f0=f1=29;vis=0;lo1=lo2=dc=0;memset(ap,0,sizeof ap);memset(aw,0,sizeof aw);memset(sh,0,sizeof sh);memset(th,0,sizeof th);sub=0;level=0;envOut=0;stepOut=-1;for(auto&l:lit)l=0;}
 // called once per host block, before render
 void transport(bool playing,bool valid,double ppq){if(playing&&valid){if(!hostPlay||fabs(ppq-pos)>.003){if(!hostPlay||fabs(ppq-pos)>.05)lastStep=stepAt(ppq)-1;pos=ppq;}hostPlay=true;}else hostPlay=false;}
 void noteOn(int k,float vel){if(k<0||k>255)return;k&=127;if(vel<=0){noteOff(k);return;}bool first=!nheld;drop(k);if(nheld<128)held[nheld++]=k;hv=vel;lit[k]=1;
  if(p[P_MODE]>.5f)trig(k,vel>.8f,!first&&gate,true);else if(first)startPattern();}
 void noteOff(int k){k&=127;drop(k);lit[k]=0;if(p[P_MODE]>.5f){if(nheld){if(gate)trig(held[nheld-1],false,true,true);}else gate=false;}}
 static float kickHz(int key){float f=440*powf(2,(key-69)/12.f);while(f<40)f*=2;while(f>70)f*=.5f;return f;}
 int root()const{int r=(int)(p[P_ROOT]*11+.5f);return 24+r+(r<3?12:0);}int code(int i)const{return (int)(p[P_ST0+((i%16)+16)%16]*STEPN+.5f);}
 void render(float*L,float*R,int n){while(n>0){int c=n<16?n:16;block(L,R,c);L+=c;R+=c;n-=c;}}
private:
 float sr=44100,s[P_COUNT];Ladder lad;Half hb;double ph=0;float sub=0,amp=0,fe=0,tail=0,last=0,tailv=0,f0=29,f1=29,acc=0,pe=0,hv=1,vis=0,lo1=0,lo2=0,dc=0,ap[2][4],aw[2]={0,0},sh[3]={0,0,0},th[2][3];bool gate=false,run_=false,hostPlay=false;int held[128],nheld=0;double pos=0,offAt=0;int lastStep=-1;float kt=9,kph=0;KickVoice kv;
 void drop(int k){int j=0;for(int i=0;i<nheld;i++)if(held[i]!=k)held[j++]=held[i];nheld=j;}
 static int stepAt(double q){return (int)floor(q*4+1e-4);}
 void startPattern(){if(!hostPlay){pos=0;lastStep=-1;kt=9;}else{int c=stepAt(pos);lastStep=pos*4-c<.25?c-1:c;}} // joins at the next step when the host is already mid-step
 int base(){return nheld?held[nheld-1]:root();}
 void trig(float note,bool accent,bool slide,bool keys){f1=note;if(slide&&gate&&amp>.01f){if(accent)acc=1;return;}
  f0=note;tail=last;ph=0;sub=0;amp=0;fe=1;pe=1;acc=accent?1:0;gate=true;if(keys)offAt=1e18;}
 void block(float*L,float*R,int n){
  float dt=n/sr;for(int i=0;i<P_ST0;i++){float t=p[i];s[i]+=(t-s[i])*(1-expf(-dt/.012f));}
  bool pat=p[P_MODE]<.5f,play=p[P_PLAY]>.5f,active=pat&&(nheld||play);
  if(active&&!run_&&!nheld)startPattern();if(!active&&run_){gate=false;stepOut=-1;}run_=active;baseOut=active?base():-1;
  int ks=(int)(p[P_KSTY]*(NKICK-1)+.5f);if(tryKick.exchange(false)){if(ks)kv.hit(ks);else kt=kph=0;}
  bool acid=p[P_TYPE]>.5f;double inc=tempo/60./sr;
  // values that hold for this short block
  float trip=s[P_TRIP],lfo=sinf((float)(TAU*fmod(pos/16,1.))),A=s[P_ACC]*acc;
  float dec=expf(-1/(sr*(.012f+.75f*s[P_DECAY]*s[P_DECAY])*(acid&&acc>0?.6f:1))),pd=expf(-1/(sr*.007f)),gl=1-expf(-1/(sr*(.002f+.14f*s[P_GLIDE]*s[P_GLIDE])));
  float k=acid?s[P_RES]*4.5f+A*.5f:s[P_RES]*3.5f;k=clampf(k,0,4.9f);float comp=1+k*(acid?.42f:.34f);
  float base_=5.32f+s[P_CUT]*8+trip*1.3f*lfo+s[P_MOD]*3+(f1-36)/12*.35f,eamt=s[P_ENV]*5.5f+A*1.5f;
  float dr=s[P_DRIVE],pre=1+16*dr*dr,post=1/(1+2.4f*dr),wv=s[P_WAVE],bend=(s[P_BEND]-.5f)*4,punch=s[P_PUNCH]*24;
  float vol=s[P_VOL]<.002f?0:powf(10,(-40+48*s[P_VOL]*(2-s[P_VOL])-5)/20)*.8f,lc=1-expf(-TAU*170/sr),lh=1-expf(-TAU*260/sr),w=s[P_WIDTH],kk=s[P_KICK];
  float sweep=.5f+.5f*sinf((float)(TAU*fmod(pos/8,1.))),ac[2];for(int c=0;c<2;c++){float f=tanf(3.14159f*clampf(250*powf(2,4.2f*(c?1-sweep:sweep)),20,sr*.4f)/sr);ac[c]=(f-1)/(f+1);}
  float wc=tanf(3.14159f*900/sr);wc=(wc-1)/(wc+1);float pk=0;double sr2=sr*2.;float kf=kickHz(base());   // guide kick settles on the root
  for(int i=0;i<n;i++){
   if(active){int st=stepAt(pos);if(st!=lastStep){lastStep=st;int c=code(st);stepOut=((st%16)+16)%16;if(c&1){int nx=code(st+1);bool tie=(nx&1)&&(nx&4);trig(base()+(c>>3)-12,c&2,c&4,false);offAt=tie?st*.25+.27:st*.25+.25*(.12f+1.0f*s[P_LEN]);}
      if(((st%4)+4)%4==0){if(ks)kv.hit(ks);else kt=kph=0;}}
    if(gate&&pos>=offAt)gate=false;}
   pos+=inc;
   f0+=(f1-f0)*gl;fe*=dec;pe*=pd;amp+=((gate?1:0)-amp)*(gate?1-expf(-1/(sr*.0006f)):1-expf(-1/(sr*.0035f)));
   float nt=f0+bend+punch*pe,hz=440*powf(2,(nt-69)/12);double di=hz/sr2;float fc=powf(2,clampf(base_+eamt*fe,4,14.2f)),g=tanf(3.14159f*clampf(fc,20,(float)sr2*.45f)/(float)sr2),y=0;
   for(int o=0;o<2;o++){ph+=di;if(ph>=1)ph-=1;auto saw=[&](double q){float x=(float)(1-2*q);if(q<di){float t=(float)(q/di);x+=t+t-t*t-1;}else if(q>1-di){float t=(float)((q-1)/di);x+=t*t+t+t+1;}return x;};
     double q=ph+.5;if(q>=1)q-=1;float a=saw(ph),b=saw(q);float x=a-(wv*b);x*=.62f;x=lad.run(x*(1+.7f*dr),g,k,acid)*comp;x=tanhq(x*pre)*post;hb.push(x);}
   y=hb.out();sub+=hz/sr;if(sub>=1)sub-=1;y=y*(.9f+.35f*A)+sinf(TAU*sub)*s[P_SUB]*.7f;y*=amp*(.62f+.38f*(pat?1:hv));
   y+=tail;tail*=expf(-1/(sr*.0007f));last=y;
   lo1+=lc*(y-lo1);lo2+=lc*(lo1-lo2);float hi=y-lo2;   // everything below stays mono and unphased
   float o[2];float q=wc*hi+aw[0];aw[0]=hi-wc*q;float q2=wc*q+aw[1];aw[1]=q-wc*q2;for(int j=0;j<3;j++){sh[j]+=lh*(q2-sh[j]);q2-=sh[j];}
   for(int c=0;c<2;c++){float h=hi;if(trip>.002f){float x=hi;for(int j=0;j<4;j++){float z=ac[c]*x+ap[c][j];ap[c][j]=x-ac[c]*z;x=z;}for(int j=0;j<3;j++){th[c][j]+=lh*(x-th[c][j]);x-=th[c][j];}h=hi+x*trip*.75f;}o[c]=lo2+h+(c?-1:1)*w*.7f*q2;}
   float b=(float)(pos-floor(pos)),du=1;if(active||hostPlay){float z=clampf(1-b/.5f,0,1);du=1-s[P_DUCK]*z*sqrtf(z);}
   float K=0;if(kk>.002f&&kt<.6f){kph+=(kf+230*expf(-kt/.028f)+1500*expf(-kt/.004f))/sr;K=sinf(TAU*kph)*expf(-kt/.062f)*kk*1.05f;}kt+=1/sr;if(kk>.002f)K+=kv.run(sr,kf,15/tempo)*kk*1.05f;
   for(int c=0;c<2;c++){float x=(o[c]*du*.95f+K)*vol,a=fabsf(x);if(a>.7f){a=.7f+.29f*tanhf((a-.7f)/.29f);x=x<0?-a:a;}(c?R:L)[i]=x;if(a>pk)pk=a;}}
  float lv=level;level=pk>lv?pk:lv*expf(-dt/.15f);vis=fe*amp;envOut=vis;}
};
