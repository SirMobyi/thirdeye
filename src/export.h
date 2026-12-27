// What you can drag out of the panel: the pattern as a one-bar MIDI file, and the kick as a WAV.
#pragma once
#include <stdio.h>
#include <string.h>
#include <stdint.h>
struct MidiNote{int on,off,key,vel;};
enum{TPQ=960,TSTEP=TPQ/4,TBAR=TPQ*4};
// Slides become overlapping notes and accents become velocity 127, which is what Keys mode reads, so the clip plays back the same line.
static int pattern_notes(const int*code,int base,float len,MidiNote*o){int n=0;bool join=false;
 for(int i=0;i<16;i++){int c=code[i];if(!(c&1)){join=false;continue;}int nx=i<15?code[i+1]:0,key=base+(c>>3)-12,on=i*TSTEP;key=key<0?0:key>127?127:key;bool tie=(nx&1)&&(nx&4);
  int off=tie?on+TSTEP+19:on+(int)(TSTEP*(.12f+len));if(!tie&&(nx&1)&&off>on+TSTEP-4)off=on+TSTEP-4;if(off>TBAR)off=TBAR;
  if(join&&n&&o[n-1].key==key)o[n-1].off=off;   // a slide to the same pitch is one longer note
  else o[n++]={on,off,key,c&2?127:100};
  join=tie;}
 for(int i=0;i<n;i++)for(int j=i+1;j<n;j++)if(o[j].key==o[i].key&&o[j].on<o[i].off){o[i].off=o[j].on;break;}
 return n;}
static bool write_midi(const char*path,const char*name,const MidiNote*v,int n){uint8_t b[1200];int k=0;auto var=[&](int x){if(x>16383)b[k++]=0x80|(x>>14);if(x>127)b[k++]=0x80|((x>>7)&127);b[k++]=x&127;};
 int nl=(int)strlen(name);if(nl>100)nl=100;b[k++]=0;b[k++]=0xFF;b[k++]=3;b[k++]=(uint8_t)nl;memcpy(b+k,name,nl);k+=nl;
 int at=0;for(int t=0;t<=TBAR;t++){for(int i=0;i<n;i++)if(v[i].off==t){var(t-at);at=t;b[k++]=0x80;b[k++]=v[i].key;b[k++]=0;}for(int i=0;i<n;i++)if(v[i].on==t){var(t-at);at=t;b[k++]=0x90;b[k++]=v[i].key;b[k++]=v[i].vel;}}
 var(TBAR-at);b[k++]=0xFF;b[k++]=0x2F;b[k++]=0;
 uint8_t h[22]={'M','T','h','d',0,0,0,6,0,0,0,1,TPQ>>8,TPQ&255,'M','T','r','k',0,0,(uint8_t)(k>>8),(uint8_t)k};
 FILE*f=fopen(path,"wb");if(!f)return false;bool ok=fwrite(h,1,22,f)==22&&fwrite(b,1,k,f)==(size_t)k;return fclose(f)==0&&ok;}
// 24-bit mono
static bool write_wav(const char*path,const float*x,int n,int sr){uint32_t d=n*3,r=sr*3,z=36+d;uint8_t h[44]={'R','I','F','F',(uint8_t)z,(uint8_t)(z>>8),(uint8_t)(z>>16),(uint8_t)(z>>24),'W','A','V','E','f','m','t',' ',16,0,0,0,1,0,1,0,(uint8_t)sr,(uint8_t)(sr>>8),(uint8_t)(sr>>16),0,(uint8_t)r,(uint8_t)(r>>8),(uint8_t)(r>>16),0,3,0,24,0,'d','a','t','a',(uint8_t)d,(uint8_t)(d>>8),(uint8_t)(d>>16),(uint8_t)(d>>24)};
 FILE*f=fopen(path,"wb");if(!f)return false;bool ok=fwrite(h,1,44,f)==44;for(int i=0;i<n&&ok;i++){float v=x[i]>1?1:x[i]<-1?-1:x[i];int q=(int)(v*8388607);uint8_t s[3]={(uint8_t)q,(uint8_t)(q>>8),(uint8_t)(q>>16)};ok=fwrite(s,1,3,f)==3;}return fclose(f)==0&&ok;}
