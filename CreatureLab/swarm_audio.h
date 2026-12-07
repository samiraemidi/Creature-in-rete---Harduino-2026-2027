#pragma once
#include "creature_lab_core.h"
namespace lab {
struct SwarmAudio {
  static constexpr int rate=16000, block=512;
  struct Accent {float hz, glide, duration, grit;};
  float carrier=0, harmonic=0, breath=0, phase=0, drift=0;
  float bedHz=155, level=0, air=0, sample=0;
  float metalPhase=0,subPhase=0, padPhase=0;
  float grainPhase=0,grainPitch=280,grainClock=0;
  uint32_t random=37991;
  Accent accent{};
  int remaining=0, length=0;
  void strike(float hz,float glide,float duration,float grit){
    accent={hz,glide,duration,grit};
    remaining=length=int(duration*rate);
  }
  static float cycle(float &position,float hz){
    position+=hz/rate;
    if(position>=1)position-=1;
    return creature_lab::detail::wave(position*creature_lab::detail::Tau);
  }
  // Forma periodica a sette armoniche, precalcolata. Interpolazione lineare a 16 kHz.
  static float reed(float &pos,float hz){
    static constexpr int8_t table[128]={
      0,25,48,70,89,104,115,122,125,125,121,116,109,101,93,86,
      80,75,71,68,66,65,64,63,62,60,57,54,51,47,43,39,
      36,33,31,30,29,29,30,31,31,31,31,31,29,28,26,23,
      21,19,17,15,14,14,13,13,13,13,12,12,10,8,6,3,
      0,-3,-6,-8,-10,-12,-12,-13,-13,-13,-13,-14,-14,-15,-17,-19,
      -21,-23,-26,-28,-29,-31,-31,-31,-31,-31,-30,-29,-29,-30,-31,-33,
      -36,-39,-43,-47,-51,-54,-57,-60,-62,-63,-64,-65,-66,-68,-71,-75,
      -80,-86,-93,-101,-109,-116,-121,-125,-125,-122,-115,-104,-89,-70,-48,-25
    };
    pos+=hz/rate;if(pos>=1)pos-=1;
    const float index=pos*128;
    const int k=int(index);
    return (table[k]+(table[(k+1)&127]-table[k])*(index-k))/125.f;
  }
  float bowlA=0,bowlB=0,bowlAir=0,bowlHz=330,bowlLevel=0,chord=1.5f,chordTarget=1.5f;
  int untilPhrase=rate*3;
  void render(int16_t *out,creature_lab::State state,bool muted){
    // Fondali ordinati secondo State: altezza, intensità, aria, frequenza del respiro.
    struct Bed {float hz, level, air, motion;};
    static constexpr Bed beds[]={
      {164,.068f,.10f,.13f},{147,.034f,.08f,.18f},{196,.105f,.62f,.85f},
      {131,.045f,.06f,.20f},{146,.045f,.18f,.08f},{185,.074f,.53f,2.4f},
      {139,.059f,.72f,1.3f},{110,0,0,.1f},{220,.09f,.22f,.33f},
      {174,.036f,.12f,.10f},{174,.055f,.21f,.15f}
    };
    const Bed bed=beds[int(state)];
    for(int i=0;i<block;i++){
      const float swell=cycle(breath,bed.motion), slow=cycle(drift,.071f);
      bedHz+=(bed.hz-bedHz)*.00031f;
      level+=(bed.level-level)*.00035f;
      random=random*1664525u+1013904223u;
      const float noise=(random>>16)/32768.f-1;
      air+=.08f*(noise-air);
      if(--untilPhrase<=0){
        constexpr float intervals[]={1.33333f,1.5f,1.77778f,2.25f};
        chordTarget=intervals[(random>>24)&3];untilPhrase=rate*(3+((random>>24)%5));
        if(state!=creature_lab::State::Morto&&state!=creature_lab::State::GiocoFisico){
          bowlHz=bed.hz*chordTarget;bowlLevel=.13f;
        }
      }
      chord+=(chordTarget-chord)*.00008f;
      const float tone=reed(carrier,bedHz*(1+.006f*slow));
      const float veil=reed(harmonic,bedHz*(chord+.008f*swell));
      const float pad=cycle(padPhase,.83f+.08f*slow);
      const float sub=reed(subPhase,bedHz*.57f);
      const float metal=reed(metalPhase,bedHz*(2.37f+.05f*swell));
      // Grave per le cuffie, parziali udibili anche sul piccolo trasduttore.
      float target=level*3.1f*(.67f+.18f*swell+.15f*pad)*(.46f*sub+.52f*tone+.45f*veil+.22f*metal+bed.air*air);
      if(state==creature_lab::State::Storm||state==creature_lab::State::Unisono){
        const bool chorus=state==creature_lab::State::Unisono;
        grainClock+=(chorus?8.f+3*swell:14.f+6*slow)/rate;
        if(grainClock>=1){
          grainClock-=1;
          constexpr float ratios[]={1,1.125f,1.25f,1.5f,1.875f,2,2.5f,3};
          grainPitch=(chorus?220.f:156.f)*ratios[(random>>24)%8];
        }
        const float window=grainClock*(1-grainClock);
        const float sweep=chorus?1+.24f*swell:1.75f-grainClock;
        target+=window*(.68f*reed(grainPhase,grainPitch*sweep)+.28f*noise);
      }
      if(remaining>0){
        const float u=1-float(remaining)/length;
        const float attack=u<.045f?u/.045f:1;
        // Inviluppi RMS normalizzati dei tre riferimenti, senza campioni registrati.
        static constexpr uint8_t contours[3][24]={{112,161,181,220,190,255,220,227,212,191,122,138,155,92,44,21,7,2,0,0,0,0,0,0},{0,0,0,2,16,86,202,24,174,71,96,111,12,255,41,103,103,12,176,17,109,190,23,3},{60,99,100,100,93,101,100,90,102,100,91,100,100,97,97,109,139,232,252,203,255,253,224,0}};
        const auto &curve=contours[accent.grit>.49f?1:accent.glide<1?0:2];
        const float index=u*23;
        const int j=int(index);
        const float grain=(curve[j]+(curve[j+1]-curve[j])*(index-j))/255.f;
        const float note=reed(phase,accent.hz*(1+(accent.glide-1)*u)*(1+.18f*grain*metal));
        target+=.55f*attack*(1-u)*(.36f+.64f*grain)*(note*(1-accent.grit)+accent.grit*(.43f*air+.57f*metal));
        --remaining;
      }
      if(bowlLevel>.0004f){
        const float metalPair=.54f*reed(bowlA,bowlHz)+.31f*reed(bowlB,bowlHz*1.008f)+.15f*reed(bowlAir,bowlHz*2.71f);
        target+=metalPair*bowlLevel;
        bowlLevel*=.99991f;
      }
      // Compressione morbida dei picchi prima della conversione PCM.
      target=1.6f*target/(1+.9f*(target<0?-target:target));
      target=target>.97f?.97f:target<-.97f?-.97f:target;
      sample+=.40f*(target-sample);
      out[i]=muted?0:int16_t(sample*32767);
    }
  }
  void transition(creature_lab::State state){
    static constexpr Accent cues[]={
      {176,.79f,.66f,.29f},{188,.87f,.37f,.35f},{203,.46f,.92f,.62f},
      {262,.50f,.85f,.04f},{196,.75f,.43f,.16f},{283,.53f,.32f,.64f},
      {246,.57f,.59f,.42f},{196,.37f,1.10f,.15f},{208,1.08f,.94f,.45f},
      {175,1.12f,.43f,.07f},{220,1.17f,.22f,.18f}
    };
    const auto cue=cues[int(state)];
    bowlHz=state==creature_lab::State::Nessuno?349.f:cue.hz*1.5f;
    bowlLevel=state==creature_lab::State::Morto?0:state==creature_lab::State::Nessuno?.40f:.19f;
    strike(cue.hz,cue.glide,cue.duration,cue.grit);
  }
};
}
