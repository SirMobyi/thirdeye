#pragma once
#include "raga.h"
#include "kick.h"
enum{P_WAVE,P_SUB,P_PUNCH,P_CUT,P_RES,P_ENV,P_DECAY,P_TRIP,P_LEN,P_ACC,P_GLIDE,P_DRIVE,P_WIDTH,P_DUCK,P_KICK,P_VOL,P_TYPE,P_MODE,P_ROOT,P_SCALE,P_LABELS,P_PLAY,P_MOD,P_BEND,P_ST0,P_KSTY=P_ST0+16,P_COUNT};
struct PInfo{const char*name;const char*unit;float def;int steps;bool hidden;};
// a step is one whole number: on + 2*accent + 4*slide + 8*(pitch+12), pitch from -12 to 24
enum{STEPN=8*37-1};
#define ST(on) (((on)+96)/(float)STEPN)
static const PInfo PI[P_COUNT]={{"Wave","%",0,0,0},{"Sub","%",.25f,0,0},{"Punch","%",.3f,0,0},{"Cutoff","Hz",.42f,0,0},{"Resonance","%",.3f,0,0},{"Env amount","%",.62f,0,0},{"Decay","ms",.36f,0,0},{"Trip","%",0,0,0},
{"Length","%",.55f,0,0},{"Accent","%",.5f,0,0},{"Glide","ms",.3f,0,0},{"Drive","%",.35f,0,0},{"Width","%",.2f,0,0},{"Duck","%",0,0,0},{"Guide kick","%",0,0,0},{"Volume","dB",.75f,0,0},
{"Filter","",0,1,0},{"Play mode","",0,1,0},{"Root","",5/11.f,11,0},{"Scale","",7/(float)(NSCALE-1),NSCALE-1,0},{"Note names","",0,1,0},{"Audition","",0,1,1},{"Mod Wheel","",0,0,1},{"Pitch Bend","",.5f,0,1},
{"Step 1","",ST(0),STEPN,1},{"Step 2","",ST(1),STEPN,1},{"Step 3","",ST(1),STEPN,1},{"Step 4","",ST(1),STEPN,1},{"Step 5","",ST(0),STEPN,1},{"Step 6","",ST(1),STEPN,1},{"Step 7","",ST(1),STEPN,1},{"Step 8","",ST(1),STEPN,1},
{"Step 9","",ST(0),STEPN,1},{"Step 10","",ST(1),STEPN,1},{"Step 11","",ST(1),STEPN,1},{"Step 12","",ST(1),STEPN,1},{"Step 13","",ST(0),STEPN,1},{"Step 14","",ST(1),STEPN,1},{"Step 15","",ST(1),STEPN,1},{"Step 16","",ST(1),STEPN,1},
// added in 1.2, after the older ones so saved sets keep their meaning
{"Kick style","",0,NKICK-1,0}};
static inline bool P_STEP(int i){return i>=P_ST0&&i<P_ST0+16;}
static inline bool P_SAVED(int i){return i>=0&&i<P_COUNT&&i!=P_PLAY&&i!=P_MOD&&i!=P_BEND;}
