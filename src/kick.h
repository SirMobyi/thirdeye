// The kicks. One swept sine per hit, then FM, click, two drive stages with a resonant boost between them, and an optional rumble.
// Style 0 is the original guide kick and lives in engine.h, so older sets sound the same.
#pragma once
#include <math.h>
#include <stdint.h>
struct KickStyle{const char*name;
 float a1,t1,a2,t2;        // two pitch drops added to the root: Hz, seconds
 float att,hold,dec;       // loudness: rise, hold, fall in seconds
 float clk,ct;             // click level and length
 float fr,fi,ft;           // FM ratio, depth, length
 float d1,d2;int shape;    // first and second drive, 0 soft 1 clip 2 fold
 float eq,eqf,eqs;         // boost between the drives: amount, Hz, how far it falls during the hit
 float sub,rum,crush,oct,gain; // clean low sine, rumble, sample-and-hold rate in Hz, octave factor, level
 // everything below is off at 0
 float a3=0,t3=1;          // third, slow pitch drop: the glide you feel as weight
 float soft=0,st=1;        // how much quieter the hit starts, and how fast it swells to full
 float clean=0;            // seconds for the drive to fade, so the tail ends as a pure sine
 float hat=0,ht=1;         // bright hat-like layer on the front, level and length
 int cr=0;                 // crunch: 1 one long tail, 2 a hit on each sixteenth, 3 triplets, 4 a tail right under the punch
 float cg=0,cd=1,cf=500,cl=5000; // crunch level, drive, formant Hz, top end Hz
 float len=0;};            // seconds: after hold, slope down to silence exactly here instead of fading
enum{NKICK=13};
static const KickStyle KICK[NKICK]={
//name        a1    t1    a2   t2     att    hold  dec   clk  ct     fr   fi  ft    d1  d2 sh eq  eqf  eqs sub rum crush oct gain
{"Guide",     0,    1,    0,   1,     0,     0,    0,    0,   1,     0,   0,  1,    0,  0, 0, 0,  0,   0,  0,  0,  0,    1,  1},
{"Full-on",   3200, .0032f,290,.021f, .0003f,.075f,.026f,.30f,.0035f,0,   0,  1,    1.5f,0,0, 0,  0,   0,  0,  0,  0,    1,  1},
{"Forest",    1700, .0045f,210,.015f, .0004f,.042f,.020f,.22f,.006f, 1.5f,1.9f,.018f,2.2f,0,0, 0, 0,   0,  0,  0,  0,    1,  1},
{"Hi-tech",   7000, .0040f,330,.009f, .0002f,.040f,.016f,.40f,.002f, 3,   1.2f,.008f,2.6f,0,1, 0, 0,   0,  0,  0,  0,    1,  1},
{"Goa 909",   900,  .0060f,150,.034f, .0018f,.050f,.085f,.38f,.008f, 0,   0,  1,    1.8f,0,0, 0,  0,   0,  0,  0,  0,    1,  1},
{"Twilight",  1700, .0030f,260,.013f, .0003f,.040f,1,     .40f,.0040f,0,   0,  1,    1.5f,0,0, 0,  0,   0,  0,  0,  0,    1,  1,  72,.042f, .55f,.014f, .030f, .60f,.009f, 0,0,1,500,5000, .215f},
{"Zap",       9000, .0042f,700,.015f, .0002f,.045f,1,     .06f,.002f, 0,   0,  1,    1.4f,0,0, 0,  0,   0,  0,  0,  0,    1,  1,  95,.036f, .52f,.016f, .030f, .16f,.008f, 0,0,1,500,5000, .205f},
{"808 boom",  500,  .0030f,95, .016f, .0006f,.060f,.300f,.20f,.004f, 0,   0,  1,    2.4f,0,0, 0,  0,   0,  0,  0,  0,    1,  .95f,16,.110f, .10f,.006f, .350f, .16f,.010f},
{"Rumble",    1500, .0035f,230,.016f, .0004f,.045f,1,     .22f,.004f, 0,   0,  1,    1.8f,0,0, 0,  0,   0,  0,  1,  0,    1,  1,  60,.040f, .45f,.012f, .035f, .45f,.011f, 0,0,1,500,5000, .165f},
{"Hardstyle", 2600, .0040f,420,.022f, .0003f,.060f,1,     .25f,.004f, 0,   0,  1,    5,   0,1, 0,  0,   0,  0,  0,  0,    1,  .93f,60,.040f,.25f,.008f, 0,     .30f,.014f, 1,.78f,6,430,7500, .098f},
{"Gabber",    1100, .0050f,260,.030f, .0006f,.050f,1,     .30f,.006f, 0,   0,  1,    7,   0,1, 0,  0,   0,  .2f, 0,0,    1,  .85f,70,.070f,.12f,.006f, 0,     .34f,.018f, 4,.85f,8,300,6000, .120f},
{"Psy crunch",3800, .0036f,480,.018f, .0003f,.050f,1,     .25f,.003f, 0,   0,  1,    3.5f,0,1, 0,  0,   0,  0,  0,  0,    1,  .93f,75,.030f,.30f,.008f, .050f, .32f,.010f, 2,.74f,6,520,8500, .100f},
{"Triplet",   3800, .0036f,480,.018f, .0003f,.060f,1,     .25f,.003f, 0,   0,  1,    3.5f,0,1, 0,  0,   0,  0,  0,  0,    1,  .93f,75,.030f,.30f,.008f, .050f, .32f,.010f, 3,.76f,6,470,8000, .135f}};
struct KickVoice{
 float t=9,ph=0,fm=0,hp=0,bp=0,lp=0,ch=0,cp=1,last=0,fade=0,r1=0,r2=0,r3=0,h1=0,h2=0,cb=0,cz=0,cy=0,cx=0,cw=0,cn=0;uint32_t seed=1;int st=1;float z[24]={0};int zp=0;
 bool on()const{return t<1.6f||fade>1e-5f||fade<-1e-5f;}
 void hit(int s){st=s<1?1:s>=NKICK?NKICK-1:s;fade=last;t=0;ph=fm=hp=bp=lp=ch=r1=r2=r3=h1=h2=cb=cz=cy=cx=cw=cn=0;cp=1;seed=0x9e3779b9u;for(auto&x:z)x=0;}   // same noise each time, so every hit is identical
 float noise(){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return (int32_t)seed*4.6566e-10f;}
 static float slope(float q){return q>=1?0:1-q*q*(1.6f-.6f*q);}
 static float sat(float x,int k){if(k==1)return x<-1?-1:x>1?1:x*(1.5f-.5f*x*x);if(k==2)return sinf(x<-7?-7:x>7?7:x);return tanhf(x);}
 // distorted root note after the punch: drive, moving formant, drive, tone. Always over a clean sine, so the low end stays solid
 float crunch(const KickStyle&k,float s16,float dt){
  bool one=k.cr==1||k.cr==4;float st=k.cr==1?.088f:k.cr==4?.034f:k.cr==2?s16:s16*4/3,len=k.cr==1?s16*3.55f-st:k.cr==4?.270f:st*.93f,u=t-st;if(u<0)return 0;int n=one?0:(int)(u/st);if(n>(k.cr==2?2:k.cr==3?1:0))return 0;u-=n*st;if(u>=len)return 0;
  float e=(u<.004f?u/.004f:1)*(u>len-.012f?(len-u)/.012f:1),q=u/len,mv=one?1-q:n&1?q:1-q;   // every other hit opens instead of closing
  if(k.cr==4)e*=u<.05f?u/.05f:1-.8f*q*q;else e*=one?1-.45f*q:1-.35f*q;float w=6.2831853f*ph,s=sinf(w);cn+=(1-expf(-6.2831853f*900*dt))*(noise()-cn);
  float a=tanhf((sinf(w+4.5f*expf(-u/.007f)+cn*2.4f)+.30f*sinf(2*w+.9f)+.22f+cn*1.1f)*k.cd)-.2f;   // each hit snaps in, and noise roughens the wave so it never sits still
  float ff=k.cf*(1+1.6f*mv*mv),g=2*sinf(3.1415927f*ff*dt);cz+=g*cb;cb+=g*(a-cz-.75f*cb);float y=tanhf((a*.35f+cb*1.3f)*2.2f);   // wide formant, no whistle
  float c=1-expf(-6.2831853f*k.cl*(.45f+.55f*mv)*dt);cy+=c*(y-cy);cx+=c*(cy-cx);float h=1-expf(-6.2831853f*95*dt);cw+=h*(cx-cw);
  return e*(k.cg*(cx-cw)+.80f*s);}
 // kf is the root in Hz, s16 the length of a sixteenth in seconds
 float run(float sr,float kf,float s16){if(!on())return last=0;const KickStyle&k=KICK[st];float dt=.5f/sr;kf*=k.oct;
  for(int o=0;o<2;o++){   // double rate keeps the drive clean
   float f=kf+k.a1*expf(-t/k.t1)+k.a2*expf(-t/k.t2)+(k.a3>0?k.a3*expf(-t/k.t3):0),fmax=.4f/dt;if(f>fmax)f=fmax;ph+=f*dt;ph-=floorf(ph);fm+=f*k.fr*dt;fm-=floorf(fm);
   float env=(t<k.att?t/k.att:1)*(t<k.hold?1:k.len>0?slope((t-k.hold)/(k.len-k.hold)):expf(-(t-k.hold)/k.dec)),x=sinf(6.2831853f*ph+(k.fi>0?k.fi*expf(-t/k.ft)*sinf(6.2831853f*fm):0));
   if(k.crush>0){cp+=k.crush*(1+3*expf(-t/.03f))*dt;if(cp>=1){cp-=1;ch=x;}x=ch;}
   float n=noise(),a=1-expf(-6.2831853f*2200*dt);hp+=a*(n-hp);float click=(n-hp)*k.clk*expf(-t/k.ct);
   if(k.soft>0)env*=1-k.soft*expf(-t/k.st);
   if(k.clean>0){float w=expf(-t/k.clean);x=w*sat(x*k.d1,k.shape)+(1-w)*x;}else x=sat(x*k.d1,k.shape)/sat(k.d1<1.4f?k.d1:1.4f,k.shape);
   if(k.d2>0){float ff=k.eqf*(1-k.eqs*(1-expf(-t/.12f))),g=2*sinf(3.1415927f*ff*dt);lp+=g*bp;bp+=g*(x-lp-.35f*bp);x=sat((x*.6f+bp*k.eq)*k.d2,k.shape==2?0:k.shape);}   // drive, boost, drive again
   x*=env;if(k.sub>0)x=x*(1-k.sub)+k.sub*env*sinf(6.2831853f*ph);x+=click;
   if(k.hat>0){float c=1-expf(-6.2831853f*5200*dt);h1+=c*(n-h1);float a=n-h1;h2+=c*(a-h2);x+=(a-h2)*k.hat*expf(-t/k.ht);}
   if(k.rum>0&&t>.05f){   // the root note rolling on between kicks, dipping at the start of every sixteenth
    float q=fmodf(t,s16)/s16,p=t<s16?0:1-expf(-q*5);p*=q>.9f?(1-q)*10:1;p*=expf(-(t-s16)/.8f);float w=6.2831853f*ph,c=1-expf(-6.2831853f*190*dt),v=1-expf(-6.2831853f*320*dt);
    r3+=v*(n-r3);r1+=c*(tanhf(2.6f*(sinf(w)+.22f*sinf(2*w+.6f)+r3*1.2f))-r1);r2+=c*(r1-r2);x+=r2*p*.60f*k.rum;}
   if(k.cr){x=(x+crunch(k,s16,dt))*1.12f;x=x>1.5f?1:x<-1.5f?-1:x-x*x*x*.148148f;}   // glued with a last clip, as on the records
   if(t>1.5f)x*=t<1.6f?(1.6f-t)*10:0;
   z[zp]=x;if(++zp>=24)zp=0;t+=dt;}
  static const float c[6]={0.320728f,-0.099268f,0.051158f,-0.028693f,0.015730f,-0.009656f};int m=zp+12;float y=.5f*z[m%24];for(int i=0;i<6;i++)y+=c[i]*(z[(m-2*i-1+24)%24]+z[(m+2*i+1)%24]);
  y=y*k.gain+fade;fade*=expf(-1/(sr*.0012f));return last=y;}
};
