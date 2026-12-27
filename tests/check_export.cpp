// Prints the notes the panel would drag out, and writes the MIDI file. usage: check_export <base key> <length 0-1> <out.mid> <16 step codes>
#include <stdlib.h>
#include "../src/export.h"
int main(int c,char**v){if(c<20)return 2;int s[16];for(int i=0;i<16;i++)s[i]=atoi(v[4+i]);MidiNote n[16];int k=pattern_notes(s,atoi(v[1]),atof(v[2]),n);for(int i=0;i<k;i++)printf("%d %d %d %d\n",n[i].on,n[i].off,n[i].key,n[i].vel);return !write_midi(v[3],"Third Eye bass",n,k);}
