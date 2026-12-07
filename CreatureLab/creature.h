#pragma once
#include <stdint.h>
// Sandbox di forma/reazione; non è il nucleo ufficiale del corso.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC push_options
#pragma GCC optimize ("fp-contract=off")
#elif defined(__clang__)
#pragma clang fp contract(off)
#endif
#include "creature_lab_core.h"
#include "fireflies.h"

namespace lab {
constexpr int width=creature_lab::Width, height=creature_lab::Height;
constexpr int centerX=creature_lab::CenterX, centerY=creature_lab::CenterY;
constexpr int pixelCount=width*height;
constexpr uint32_t referenceMs=2000;

enum Gesture { caress, shake, feed, cover, voice, uncover, play, invite, lightShake, contact };

enum class RhythmPhase { idle, call, echo, pause, result, capture, replay };
enum class RhythmResult { none, correct, timing, interrupted, timeout, success };
struct RhythmSettings {
  uint32_t tolerance=240, pauseMs=1100, responseMs=5000;
};
struct Rhythm {
  RhythmSettings settings;
  RhythmPhase phase=RhythmPhase::idle;
  RhythmResult result=RhythmResult::none;
  uint32_t entered=0,lastGesture=0,flashAt=0;
  uint32_t motif[2]={460,680}, measured[2]={0,0};
  int beats=0, received=0, accepted=0, stage=0, hz=0, accentBeat=1;
  uint32_t soundSequence=0;
  bool success=false, flashed=false;
  bool muted=false;

  void pulse(uint32_t now,int note){
    flashAt=now; flashed=true; hz=note;
    if(!muted)++soundSequence;
  }
  uint32_t heartStart=0, nextBeat=0, lastBeat=0, scoredBeat=0;
  uint32_t due=0,errorAt=0,firstHitAt=0;
  bool started=false;
  bool heartActive=false, errorShown=false;
  void mistake(uint32_t now,RhythmResult why){
    started=false; accepted=received=0;
    measured[0]=measured[1]=0;
    result=why;errorAt=now;errorShown=true;
  }
  static constexpr uint32_t period=1080;
  void begin(uint32_t now){
    heartActive=true;errorShown=false;started=false;
    heartStart=now; nextBeat=now+650; lastBeat=0; scoredBeat=0;
    due=nextBeat; entered=now; beats=received=0;
    motif[0]=motif[1]=period; measured[0]=measured[1]=0;
    phase=RhythmPhase::echo; result=RhythmResult::none;
  }
  void heartbeat(uint32_t now,bool light){
    if(int32_t(now-nextBeat)>=0){
      lastBeat=nextBeat+((now-nextBeat)/period)*period;
      nextBeat=lastBeat+period;
      pulse(now,523);
    }
    const int32_t late=int32_t(now-due);
    if(late>int32_t(settings.tolerance)){
      due+=(1+(uint32_t(late)-settings.tolerance-1)/period)*period;
      if(started)mistake(now,RhythmResult::timeout);
    }
    if(!light){
      if(!started&&errorShown&&now-errorAt>500){result=RhythmResult::none;errorShown=false;}
      return;
    }
    const int32_t offset=int32_t(now-due);
    if(offset < -int32_t(settings.tolerance)||offset>int32_t(settings.tolerance)){
      if(started)mistake(now,RhythmResult::timing);
      return;
    }
    if(!started){started=true;firstHitAt=now;}
    due+=period;
    if(accepted){measured[0]=measured[1];measured[1]=now-lastGesture;}
    lastGesture=now;
    ++accepted;
    if(stage<accepted/2)stage=accepted/2;
    result=RhythmResult::correct;
    if(accepted==6){success=true; result=RhythmResult::success;}
  }
  void stop(){
    heartActive=false; started=false; phase=RhythmPhase::idle;
    received=beats=0;
  }
  void update(uint32_t now,bool playing,bool light,bool busy){
    success=false;
    if(playing){if(heartActive)heartbeat(now,light);return;}
    if(!playing&&light&&phase==RhythmPhase::idle){
      phase=RhythmPhase::capture; received=0; measured[0]=measured[1]=0;
      entered=now; result=RhythmResult::none;
    }
    const uint32_t age=now-entered;
    switch(phase){
      case RhythmPhase::call:
      case RhythmPhase::replay: {
        const uint32_t at[]={0,motif[0],motif[0]+motif[1]};
        if(beats<3&&age>=at[beats]){
          pulse(now,beats==accentBeat?659:beats==2?523:392);
          ++beats;
        }
        if(age>=at[2]+410&&beats==3){
          if(phase==RhythmPhase::replay)stop();
          else {phase=RhythmPhase::echo; entered=now;}
        }
        break;
      }
      case RhythmPhase::echo: case RhythmPhase::pause: case RhythmPhase::result: break;
      case RhythmPhase::capture:
        if(light){
          if(received)measured[received-1]=now-lastGesture;
          lastGesture=now; ++received;
          if(received==3){
            motif[0]=measured[0];motif[1]=measured[1];
            beats=0;accentBeat=0;entered=now;
            phase=RhythmPhase::replay;
          }
        }else if(now-lastGesture>settings.responseMs)stop();
        break;
      case RhythmPhase::idle: break;
    }
  }
};

constexpr creature_lab::Rgb rhythmColors[]={
  creature_lab::detail::Blue, creature_lab::detail::Amber, creature_lab::detail::Pink,
  creature_lab::detail::Yellow, creature_lab::detail::Violet, creature_lab::detail::Red,
};

struct SwarmSink {
  uint16_t* pixels;
  float scale, spread, light;
  int centerOffsetX,centerOffsetY,form;
  void clear(creature_lab::Rgb c){
    const uint16_t color=creature_lab::rgb565(c);
    for(int i=0;i<pixelCount;i++)pixels[i]=color;
  }
  void disc(int x,int y,int radius,creature_lab::Rgb c){
    const int dx=x-centerX,dy=y-centerY;
    float shape=1;
    if(form&&dx&&dy){
      const int ax=dx<0?-dx:dx,ay=dy<0?-dy:dy;
      const float corner=float(ax<ay?ax:ay)/(ax+ay);
      shape=form==1?1-.24f*corner:.93f+.23f*corner;
    }
    x=centerX+int(dx*scale*spread*shape)+centerOffsetX;
    y=centerY+int(dy*scale*shape)+centerOffsetY;
    int r=int(radius*scale+.5f);
    if(r<1)r=1;
    const int top=y-r<0?0:y-r, bottom=y+r>=height?height-1:y+r;
    const uint16_t color=creature_lab::rgb565(creature_lab::detail::dim(c,light));
    int half=0;
    for(int py=top;py<=bottom;py++){
      const int dy=py-y, radiusSquared=r*r-dy*dy;
      while(half>0&&half*half>radiusSquared)--half;
      while((half+1)*(half+1)<=radiusSquared)++half;
      const int left=x-half<0?0:x-half, right=x+half>=width?width-1:x+half;
      for(int px=left;px<=right;px++)pixels[py*width+px]=color;
    }
  }
};

// Morbido anche sul display nativo: copertura frazionaria e luce interna continua.
inline void drawEmber(SwarmSink &sink,float cx,float cy,float radius,float phase,float opacity,float alarm=0){
  using namespace creature_lab::detail;
  const float skew=.055f*wave(phase);
  const int margin=int(radius*1.6f)+2;
  for(int y=int(cy)-margin;y<=int(cy)+margin;++y){
    if(y<0||y>=height)continue;
    for(int x=int(cx)-margin;x<=int(cx)+margin;++x){
      if(x<0||x>=width)continue;
      const float dy=(y-cy)/radius, dx=(x-cx)/radius+skew*dy;
      const float d=dx*dx*(1+skew)+dy*dy*(1-skew);
      const float body=fireflies::bounded((1-d)*radius*.55f+.45f);
      const float halo=fireflies::bounded(1-d*.45f);
      const float alpha=(body+.22f*halo*halo*(1-body))*opacity;
      if(alpha<=0)continue;
      auto &pixel=sink.pixels[y*width+x];
      const float inner=fireflies::bounded(1-d);
      const auto mix=[alpha](int from,float to){return uint8_t(from+(to-from)*alpha);};
      pixel=creature_lab::rgb565({mix((pixel>>11)*255/31,255*sink.light),
        mix(((pixel>>5)&63)*255/63,(107+75*inner)*(1-.9f*alarm)*sink.light),
        mix((pixel&31)*255/31,(18+46*inner)*(1-.8f*alarm)*sink.light)});
    }
  }
}

// Luce additiva in RGB565: ogni filo contribuisce anche fra due pixel.
inline void silkPixel(uint16_t* out,float x,float y,float power,creature_lab::Rgb color){
  if(x<0||x>=width-1||y<0||y>=height-1)return;
  const int ix=int(x),iy=int(y);
  for(int j=0;j<2;j++)for(int k=0;k<2;k++){
    const float weight=(k?x-ix:1-x+ix)*(j?y-iy:1-y+iy)*power;
    auto &pixel=out[(iy+j)*width+ix+k];
    const int r=(pixel>>11)+int(weight*color.r/8+.5f);
    const int g=((pixel>>5)&63)+int(weight*color.g/4+.5f);
    const int b=(pixel&31)+int(weight*color.b/8+.5f);
    pixel=uint16_t(((r>31?31:r)<<11)|((g>63?63:g)<<5)|(b>31?31:b));
  }
}
// Coordinate locali delle radici, fissate ai due poli fino alla schiusa.
inline fireflies::Point rootPoint(int strand,int side,float radius,float u){
  using namespace fireflies;
  const float fan=2*unit(strand,side+10)-1;
  const float length=45+44*unit(strand,side+13);
  return {side*(radius+length*u),fan*(38*u*(1.85f*u-.65f)+9*(1-u)*(1-u))};
}
inline void drawMembrane(uint16_t* out,int taps,float clock,float age){
  using namespace fireflies;
  const bool breaking=taps==creature_lab::hatchTouches;
  if(breaking&&age>=.52f)return;
  const float tension=taps?(taps-1+ease(age/.26f))/creature_lab::hatchTouches:0;
  const float ripple=taps?(1-ease(age/.85f))*wave(age*17):0;
  constexpr int steps=144;
  float longitude[steps+1],section[steps+1];
  for(int j=0;j<=steps;++j){
    const float angle=Tau*.5f*j/steps;
    longitude[j]=-wave(angle+Tau*.25f);
    section[j]=wave(angle);
  }
  for(int i=0;i<94;++i){
    const float seed=unit(i,2), phase=Tau*unit(i,5);
    const float gold=unit(i,7);
    const creature_lab::Rgb ink=gold>.77f?creature_lab::Rgb{179,174,88}:
      gold>.42f?creature_lab::Rgb{45,194,163}:creature_lab::Rgb{31,151,194};
    const float drift=.20f*wave(clock*.51f+phase)+tension*.48f*wave(clock*1.3f+phase);
    const float base=(i%2?0.f:Tau*.5f)+(seed-.5f)*(i%5?1.38f:4.7f)+drift;
    const float twist=(.32f+unit(i,3)*.74f)*(i%4?1:-1);
    const float radius=bubbleRadius*(.96f+.055f*unit(i,4));
    const float intact=breaking?1-ease((age-.22f*seed)/.30f):1;
    if(intact<=0)continue;
    const float glint=.5f+.48f*wave(clock*(.25f+.14f*seed)+phase);
    for(int j=0;j<=steps;++j){
      const float u=float(j)/steps, x=longitude[j], arch=section[j];
      const float winding=base+twist*x+arch*(.65f+tension*.65f+ripple*.16f);
      const float depth=wave(winding), y=wave(winding+Tau*.25f);
      const float px=centerX+radius*(x+.24f*arch*arch*depth);
      const float py=centerY+radius*arch*y+arch*arch*ripple*(4+6*tension);
      const float sparkle=bounded(1-steps*(u>glint?u-glint:glint-u));
      silkPixel(out,px,py,intact*(.09f+.12f*seed+.77f*sparkle),ink);
    }
    for(int side=-1;side<=1;side+=2){
      for(int j=0;j<=84;++j){
        const float u=j/84.f;
        const Point root=rootPoint(i,side,radius,u);
        silkPixel(out,centerX+root.x,centerY+root.y,
          intact*(j==84?.66f:.08f+.06f*(1-u)),ink);
      }
    }
  }
}
inline void drawCrumbs(uint16_t* out,float age){
  using namespace fireflies;
  if(age>=4.9f)return;
  for(int i=0;i<100;i++){
    const Point floor=crumb(i);
    const int strand=i%94;
    const float released=age-.22f*unit(strand,2);
    if(released<0)continue;
    const float a=i*2.39996f;
    const float radius=bubbleRadius*(.96f+.055f*unit(strand,4));
    Point source={radius*wave(a),radius*wave(a+Tau/4)};
    if(i%3!=0)source=rootPoint(strand,i%3==1?-1:1,radius,unit(i,19));
    const float fall=bounded(released/(.66f+.56f*unit(i,2)));
    const float x=centerX+source.x+(floor.x-source.x)*ease(fall);
    const float y=centerY+source.y+(floor.y-source.y)*fall*fall;
    const float dim=1-ease((age-4.1f-unit(i,3)*.25f)/.55f);
    const int px=int(x+.5f),py=int(y+.5f);
    out[py*width+px]=creature_lab::rgb565({uint8_t((i%5?49:179)*dim),uint8_t(186*dim),uint8_t((i%5?179:88)*dim)});
  }
}

enum class BlowStatus { inactive, far, weak, strong, qualifying, valid };

inline float smoothing(float elapsed,float timeConstant){
  const float x=elapsed/timeConstant;
  return x>=9?1:1-1/(1+x*(1+x*(.5f+x/6)));
}

struct BlowSettings {
  float minimum=.115f, maximum=.70f;
  float growthPerSecond=.085f, maxScale=1.45f;
};

struct Blow {
  BlowSettings settings;
  float raw=0, filtered=0, qualifiedMs=0, acceptedMs=0, weakMs=0;
  bool near=false;
  BlowStatus status=BlowStatus::inactive;
  static constexpr float minimumMs=80;
  static constexpr float weakGraceMs=120;

  void update(uint32_t elapsed){
    const float dt=float(elapsed);
    const float previous=filtered;
    filtered+=(raw-filtered)*smoothing(dt,45);
    acceptedMs=0;
    if(!near)status=raw>.005f?BlowStatus::far:BlowStatus::inactive;
    else if(raw>settings.maximum||filtered>settings.maximum)status=BlowStatus::strong;
    else if(raw<settings.minimum||filtered<settings.minimum){
      status=BlowStatus::weak;
      weakMs+=dt;
      if(weakMs>=weakGraceMs)qualifiedMs=0;
      return;
    }
    else {
      weakMs=0;
      float inBand=dt;
      if(previous<settings.minimum&&filtered>previous)
        inBand*= (filtered-settings.minimum)/(filtered-previous);
      if(previous>settings.maximum&&filtered<previous)
        inBand*= (settings.maximum-filtered)/(previous-filtered);
      const float needed=minimumMs-qualifiedMs;
      qualifiedMs+=inBand;
      if(qualifiedMs<minimumMs)status=BlowStatus::qualifying;
      else{
        qualifiedMs=minimumMs;
        acceptedMs=inBand>needed?inBand-needed:0;
        status=BlowStatus::valid;
      }
      return;
    }
    qualifiedMs=0;
    weakMs=0;
  }
};

struct Creature {
  float energy=100, food=85, mood=90, social=65;
  float elasticity=.55f, speed=1, detail=.65f, tilt=0, tiltY=0;
  int form=0, pokes=0, rewardDots=0;
  bool fleeing=false;
  uint32_t energyClock=0, distressClock=0;
  uint32_t foodClock=0, solitudeClock=0, boredomClock=0;
  int finalPopulation=0;
  enum Cause { initial, metabolism, beat, victory, activity, sleep, fear, illness, stroke, speech, solitude, boredom, meeting, manual };
  Cause needCause[4]={initial,initial,initial,initial};
  int needDelta[4]={};
  void changeNeed(int id,float &value,int amount,Cause cause){
    const float next=clamp(value+amount,0,100);
    if(next==value)return;
    needDelta[id]=int(next-value);
    needCause[id]=cause;
    value=next;
  }
  static int ticks(uint32_t &clock,uint32_t dt,uint32_t period){
    const uint64_t total=uint64_t(clock)+dt;
    clock=total%period;
    return total/period;
  }
  bool hasHatched() const {
    using creature_lab::State;
    return core.state()!=State::Nessuno&&core.state()!=State::Nascita&&core.state()!=State::Morto;
  }
  bool earlyWake=false,wasCovered=false;
  float resting=0,illnessAtDeath=0;
  uint32_t fleeAt=0,sleepSeed=0,fearAt=0;
  bool finishingCalm=false;
  creature_lab::Input input;
  creature_lab::Core core{};
  uint32_t now=0, touchAt=0;
  bool touched=false, touchQueued=false;
  int accent=caress;
  Blow blow;
  Rhythm rhythm;
  struct PixelPoint { int16_t x,y; int8_t vx,vy; };
  mutable uint32_t lastDrawAt=0;
  mutable PixelPoint lastHeads[160]{}, entryHeads[160]{};
  mutable int drawnState=-1, lastCount=0, entryCount=0;
  uint32_t transitionAt=0;
  float shownHits=0;
  uint32_t gameAt=0;
  fireflies::Point caught{};
  float growth=1, shownScale=0;
  uint32_t shakeAt=0, lastEncounterBeat=0;
  bool shakeActive=false, lightQueued=false, contactQueued=false;
  bool simulatedMature=false, matureMeeting=false, germoglio=false, inherited=false;
  bool encounterTrace=false;
  int contactX=centerX, contactY=centerY;

  void reset(uint32_t time=0){
    const uint32_t generation=core.generation();
    const auto settings=blow.settings;
    const auto rhythmSettings=rhythm.settings;
    const auto rules=input;
    const bool soundMuted=rhythm.muted;
    *this=Creature{};
    blow.settings=settings;
    rhythm.settings=rhythmSettings;
    rhythm.muted=soundMuted;
    input.incontroMs=rules.incontroMs;
    input.cooldownIncontroMs=rules.cooldownIncontroMs;
    input.sogliaEnergiaGioco=rules.sogliaEnergiaGioco;
    input.sogliaEnergiaUnisono=rules.sogliaEnergiaUnisono;
    now=time;
    core.reset(time,generation);
  }
  static constexpr float clamp(float value,float low,float high){
    return value<low?low:value>high?high:value;
  }
  uint32_t recoveryAt[16]={};
  int lastGesture=-1, dragDistance=0;
  bool touchBeganAwake=false;
  void beginTouch(int x,int y){
    contactX=x;contactY=y;dragDistance=0;
    touchBeganAwake=core.state()==creature_lab::State::Sveglio;
    if(touchBeganAwake){fleeing=true;fleeAt=now;}
    else gesture(contact);
  }
  void moveTouch(int x,int y){
    int dx=x-contactX,dy=y-contactY;
    int distance=(dx<0?-dx:dx)+(dy<0?-dy:dy);
    if(distance>dragDistance)dragDistance=distance;
  }
  void endTouch(uint32_t duration){
    if(dragDistance>40){if(duration>=270)gesture(caress);}
    else if(touchBeganAwake&&core.state()==creature_lab::State::Sveglio)
      gesture(duration>=1000?play:contact);
    touchBeganAwake=false;
  }
  void gesture(int event){
    lastGesture=event;
    switch(event){
      case caress: input.carezza=true; if(hasHatched()){changeNeed(2,mood,5,stroke);changeNeed(3,social,1,stroke);solitudeClock=0;}accent=caress;touchQueued=true;break;
      case shake: input.scossaForte=true;break;
      case feed: break;
      case cover: input.coperto=true;break;
      case voice: if(hasHatched()){changeNeed(3,social,3,speech);solitudeClock=0;}accent=voice;touchQueued=true;break;
      case uncover:
        input.coperto=false;input.wake=true;

        break;
      case play: input.gioco=true;break;
      case invite: input.invito=true;break;
      case lightShake: lightQueued=true;break;
      case contact:
        contactQueued=true;
        if(core.state()==creature_lab::State::Dorme)input.wake=true;
        if(core.state()==creature_lab::State::Sveglio){
          fleeing=true;fleeAt=now;
          if(++pokes>=5)input.scossaForte=true;
        }
        if(core.state()==creature_lab::State::Storm)input.scossaForte=true;
        if(core.state()==creature_lab::State::GiocoFisico&&!rhythm.heartActive){
          const auto p=fireflies::target((now-gameAt)*.001f);
          const float dx=contactX-centerX-p.x, dy=contactY-centerY-p.y;
          if(dx*dx+dy*dy<=18*18){caught=p;rhythm.begin(now);}
        }
        if(core.state()==creature_lab::State::Unisono)rhythm.muted=!rhythm.muted;

        accent=caress;touchQueued=true;break;
    }
  }
  void update(uint32_t time){
    const uint32_t dt=time-now;
    now=time;
    const uint32_t elapsed=dt;
    using creature_lab::State;
    const auto previous=core.state();
    if(input.scossaForte){shakeAt=now;shakeActive=true;rhythm.stop();}
    const int priorHits=rhythm.accepted;
    if(!input.scossaForte){
      const bool light=lightQueued&&(previous==State::Sveglio||previous==State::GiocoFisico);
      rhythm.update(now,previous==State::GiocoFisico,light,contactQueued||touchQueued);
    }
    input.ritmoScaduto=rhythm.started&&now-rhythm.firstHitAt>=120000;
    input.ritmoCompletato=rhythm.success&&!input.scossaForte;
    if(input.ritmoCompletato)rhythm.success=false;
    const float ex=(contactX-centerX)/(fireflies::bubbleRadius+2), ey=(contactY-centerY)/(fireflies::bubbleRadius+2);
    input.eggTap=contactQueued && ex*ex+ey*ey<=1;
    lightQueued=contactQueued=false;
    if(shakeActive&&now-shakeAt>=770)shakeActive=false;
    blow.update(elapsed);
    input.soffio=blow.status==BlowStatus::valid;
    input.soffioMs=blow.acceptedMs;
    if(touchQueued){
      touchAt=now;
      touched=true;
      touchQueued=false;
    }
    if(touched&&now-touchAt>=600)touched=false;
    const int populationBefore=int(food);
    if(hasHatched())changeNeed(0,food,-ticks(foodClock,dt,10000),metabolism);
    if(previous==State::GiocoFisico && rhythm.accepted>priorHits)changeNeed(0,food,2,beat);
    if(input.ritmoCompletato&&previous==State::GiocoFisico)changeNeed(0,food,5,victory);
    if(previous==State::Sveglio||previous==State::Annoiato){
      changeNeed(2,mood,-ticks(boredomClock,dt,20000),boredom);
      changeNeed(3,social,-ticks(solitudeClock,dt,30000),solitude);
    }
    const bool active=previous==State::Sveglio||previous==State::Annoiato||
                      previous==State::GiocoFisico||previous==State::Storm;
    if(active||previous==State::Dorme){
      energyClock+=dt;
      const uint32_t ticks=energyClock/15000;
      energyClock%=15000;
      if(ticks){
        changeNeed(1,energy,previous==State::Dorme?int(ticks):-int(ticks),previous==State::Dorme?sleep:activity);
        earlyWake=false;
      }
    }
    if(previous==State::Spaventato||previous==State::Malato){
      distressClock+=dt;
      const float loss=10.f*(distressClock/10000);
      distressClock%=10000;
      changeNeed(2,mood,-int(loss),previous==State::Malato?illness:fear);
      if(previous==State::Malato){
        changeNeed(1,energy,-int(loss),illness);
      }
    }
    if(previous==State::Dorme&&wasCovered&&!input.coperto)input.wake=true;
    wasCovered=input.coperto;
    input.tired=energy<30&&!earlyWake;
    resting+=(100-energy-resting)*smoothing(dt,230);
    input.energia=int(clamp(energy,0,100)+.5f);
    input.umore=int(clamp(mood,0,100)+.5f);
    input.nutrimento=int(clamp(food,0,100)+.5f);
    const int healedBefore=core.healed();
    const auto effects=core.update(now,input);
    if(previous==State::Malato && core.healed()>healedBefore) recoveryAt[healedBefore%16]=now;
    input.carezza=input.gioco=input.scossaForte=input.invito=false;
    const auto state=core.state();
    if(previous==State::GiocoFisico&&state==State::Storm){
      rewardDots=int(clamp(rewardDots+5,0,food));
      changeNeed(2,mood,6,victory);
    }
    if(hasHatched()&&rewardDots>int(food))rewardDots=int(food);
    if(state==State::Morto&&previous!=state)finalPopulation=populationBefore;
    if(state==State::Unisono&&previous!=state){changeNeed(3,social,8,meeting);solitudeClock=0;}
    if(state!=previous){
      if(state==State::Morto)illnessAtDeath=previous==State::Malato?(now-transitionAt)*.001f:0;
      distressClock=0;
      if(state==State::Dorme){sleepSeed=now;energyClock=0;}
      if(previous==State::Dorme){earlyWake=energy<30;energyClock=0;}
    }
    input.wake=false;
    if(state!=previous){
      if(state==State::Spaventato)fearAt=now;
      finishingCalm=previous==State::Spaventato&&state==State::Sveglio;
    }
    if(state!=previous){pokes=0;fleeing=false;transitionAt=now;}
    if(state==State::GiocoFisico&&previous!=state){
      shownHits=0; rhythm.accepted=0;
      gameAt=now; rhythm.stop();
    }
    if(previous==State::GiocoFisico)shownHits+=(rhythm.accepted-shownHits)*smoothing(dt,155);
    if(previous==State::GiocoFisico&&state!=previous)rhythm.stop();
    if(previous==State::Sveglio&&state!=previous&&
       (rhythm.phase==RhythmPhase::capture||rhythm.phase==RhythmPhase::replay))rhythm.stop();
    if(state==State::Unisono){
      if(previous!=state){
        matureMeeting=rhythm.stage==3&&simulatedMature;
        lastEncounterBeat=now;
        rhythm.pulse(now,523);
      }else if(now-lastEncounterBeat>=667){
        lastEncounterBeat=now;
        rhythm.pulse(now,392+131*((now/667)%3));
      }
    }
    if(previous==State::Unisono&&state!=previous){
      encounterTrace=true;
      if(matureMeeting)germoglio=true;
    }
    if(state==State::Nascita&&previous!=state)rhythm.pulse(now,392);
    mood=clamp(mood+effects.deltaUmore,0,100);
    shownScale+=(growth-shownScale)*smoothing(elapsed,93);
    if(effects.rinato){
      const creature_lab::Input defaults;
      rewardDots=0;energyClock=distressClock=0;earlyWake=false;resting=0;energy=defaults.energia;
      mood=defaults.umore;
      food=defaults.nutrimento;
      social=65;
      foodClock=solitudeClock=boredomClock=0;
      for(int i=0;i<4;i++){needCause[i]=initial;needDelta[i]=0;}
      touched=false;
      growth=1;
      shownScale=0;
      rhythm.stage=0;
      rhythm.accepted=0;
      rhythm.stop();
      encounterTrace=false;
      inherited=germoglio;
      shakeActive=false;
      blow.qualifiedMs=0;
    }
  }
  void render(uint16_t* out){
    const auto state=core.state();
    const auto frame=core.frame(now,int(clamp(food,0,100)+.5f));
    draw(out,state,frame.visual,frame.elapsedMs,true);
  }

  void renderFrame(uint16_t* out,uint32_t elapsed,creature_lab::State state,bool,bool) const {
    using creature_lab::State; using creature_lab::Visual;
    const Visual frames[]={Visual::Sveglio,Visual::GiocoFisico,
      input.storm==creature_lab::StormMode::Espansivo?Visual::StormEspansivo:Visual::StormIntrusivo,
      Visual::Dorme,Visual::Annoiato,Visual::Spaventato,Visual::Malato,Visual::Morto,
      Visual::Unisono,Visual::AttesaSoffio,Visual::Gonfiaggio};
    draw(out,state,frames[int(state)],elapsed,false);
  }

  void draw(uint16_t* out,creature_lab::State state,creature_lab::Visual visual,uint32_t elapsed,bool live) const {
    using creature_lab::State; using creature_lab::Visual;
    using namespace creature_lab::detail;
    const float seconds=elapsed*.001f;
    const float flash=live&&rhythm.flashed&&now-rhythm.flashAt<300
      ?1-(now-rhythm.flashAt)/300.f:0;

    float scale=1, spread=1, light=1;
    int ox=0,oy=0;
    if(state!=State::Morto){
      scale=live?clamp(shownScale,.35f,1.45f):1;
      scale*=.66f+clamp(food,0,100)*.004f;
      spread=.86f+clamp(social,0,100)*.0022f;
      light=.45f+clamp(mood,0,100)*.0055f;
      if(live&&input.coperto)light*=.36f;
      if(live&&touched)scale+=.10f*elasticity*(1-(now-touchAt)/600.f);
      if(live&&shakeActive){
        const float a=(now-shakeAt)/770.f;
        ox=int(7*wave(a*52)*(1-a)*(1-a));
      }
      if(live&&state!=State::Unisono){ox+=int(tilt*(3+7*detail));oy+=int(tiltY*(3+7*detail));}
      if(state==State::Unisono){
        const float fadeIn=clamp(seconds/.8f,.18f,1);
        const float fadeOut=clamp((input.incontroMs*.001f-seconds)/.95f,.18f,1);
        scale=fadeIn*fadeOut*(1+.07f*wave(Tau*seconds*1.5f));
        light=clamp(.60f+.40f*scale,0,1);spread=1.15f;
      }
    }
    SwarmSink sink{out,scale,spread,light,ox,oy,
      state==State::Morto||state==State::Unisono?0:form};
    const uint32_t frameMs=now-lastDrawAt;
    if(live)lastDrawAt=now;
    if(live&&drawnState!=int(state)){
      entryCount=((drawnState==int(State::Nascita)||drawnState==int(State::Storm)||finishingCalm)&&state==State::Sveglio)?0:lastCount;
      for(int i=0;i<entryCount;i++)entryHeads[i]=lastHeads[i];
      drawnState=int(state); lastCount=0;
    }
    {
      using namespace fireflies;
      sink.clear(state==State::Unisono?white:creature_lab::Rgb{0,0,0});
      const bool game=state==State::GiocoFisico, storm=state==State::Storm;
      const bool unison=state==State::Unisono, sleeping=state==State::Dorme;
      const bool sickState=state==State::Malato, dead=state==State::Morto;
      const bool birth=state==State::Nessuno||state==State::Nascita;
      const int cracks=core.cracks();
      const float sinceTap=(now-core.lastCrack())*.001f;

      const bool screenSpace=sleeping||birth||game||storm||unison||sickState||dead||state==State::Annoiato;
      const bool boredState=state==State::Annoiato;
      const bool heart=game&&(live?rhythm.heartActive:seconds>=3);
      const float age=heart?(live?(now-rhythm.heartStart)*.001f:seconds-3):0;
      const float settle=age>=.65f?1:age/.65f;
      const float eased=settle*settle*(3-2*settle);
      const float hits=live?shownHits:0;
      const float beatAge=(age-.65f)/(Rhythm::period*.001f);
      const float alarm=heart&&live&&rhythm.errorShown?1-ease((now-rhythm.errorAt)/430.f):0;
      const float joltX=alarm*4*wave(1.3f+(now-rhythm.errorAt)*.073f);
      const float joltY=alarm*3*wave(.6f+(now-rhythm.errorAt)*.098f);
      const float pulse=wave(Tau*(beatAge+.25f));
      const float crest=.5f+.5f*pulse;
      const float thump=crest*crest*crest;
      const float hitPhase=live&&rhythm.accepted?bounded((now-rhythm.lastGesture)/420.f):0;
      const float response=4*hitPhase*(1-hitPhase);
      const float radius=heart?(1+eased*(-.69f+.142f*hits+.065f*response))*(1-.38f*alarm):1;
      const float size=screenSpace?1:sink.scale;
      const float stretch=screenSpace?1:sink.spread;
      const int offsetX=screenSpace?0:ox, offsetY=screenSpace?0:oy;
      const float awakeScale=sink.scale, awakeSpread=sink.spread;
      sink.scale=sink.spread=1;sink.form=0;sink.centerOffsetX=sink.centerOffsetY=0;
      const int population=dead&&live?finalPopulation:int(clamp(food,0,100));
      const int count=unison?5*population+int(19*population*ease(seconds/2.5f)):
        birth&&cracks<creature_lab::hatchTouches?0:population;
      const float clock=live?now*.001f:seconds;
      const float blendTime=storm?.48f:.62f;
      const float blend=live?bounded((now-transitionAt)*.001f/blendTime):1;

      if(birth){
        drawMembrane(out,cracks,clock,sinceTap);
        if(cracks==creature_lab::hatchTouches)drawCrumbs(out,sinceTap);
      }
      for(int tail=dead?0:unison?3:19;tail>=0;--tail){
        for(int i=0;i<count;++i){
          const float lag=tail*(storm?.018f+.041f*ease((seconds-7.3f)/1.5f):unison||sickState?.018f:.059f);
          const float t=seconds-lag;
          if((storm||unison||boredState||sickState)&&t<0)continue;
          float strength=1;
          Point pos;
          auto color=(storm||i<rewardDots)?orange:white;
          if(game){
            const float colored=bounded(hits-(i%6));
            color={255,uint8_t((255-131*colored)*(1-.95f*alarm)),uint8_t((255-228*colored)*(1-.95f*alarm))};
          }
          if(unison){
            const int track=i%480;
            if(i%5<2)pos=choreography(track,t,true,true,transitionAt);
            else pos=burst(i,t,true);
            if(i%5<2){
              const float wing=2.f+(i/480)*2.5f;
              pos.x+=wing*wave(t*2+i);pos.y+=wing*wave(t*2.7f+i*.73f);
            }
            constexpr creature_lab::Rgb vivid[]={{255,0,48},{255,89,0},{238,164,0},{0,183,45},
              {0,186,225},{10,61,255},{146,8,255},{249,0,159}};
            color=vivid[i%8];
          }else if(sickState||dead){
            pos=sick(i,dead?illnessAtDeath:t,color);
            if(sickState&&i<core.healed()){
              const Point path=orbit(i,(clock-lag)*speed);
              const float rise=i+16<core.healed()?1:ease(((now-recoveryAt[i%16])*.001f-lag)/1.4f);
              pos.x+=(path.x-pos.x)*rise;
              pos.y+=(path.y-pos.y)*rise-32*rise*(1-rise);
              color={uint8_t(color.r+(255-color.r)*rise),uint8_t(color.g+(255-color.g)*rise),uint8_t(color.b+(255-color.b)*rise)};
            }
            if(dead){
              const float fade=ease((seconds-.85f*unit(i,12))/1.25f);
              color={uint8_t(color.r+(40-color.r)*fade),uint8_t(color.g+(40-color.g)*fade),uint8_t(color.b+(40-color.b)*fade)};
            }
          }else if(sleeping){
            pos=bed(i,sleepSeed);
            color=white; sink.light=1;
          }else if(state==State::Spaventato){
            pos=restless(i,t);
            color=white;
          }else if(birth){
            const float age=sinceTap-lag;
            if(age<0)continue;
            const Point path=orbit(i,(clock-lag)*speed);
            pos=hatching(i,age,{ox+path.x*awakeScale*awakeSpread,oy+path.y*awakeScale});
          }else if(storm)pos=choreography(i,t,false,visual==Visual::StormIntrusivo,transitionAt);
          else if(boredState){
            if(i%4)pos=bored(i,t,strength);
            else {pos=orbit(i,0);pos.x+=11*wave(.47f*t+i);pos.y+=7*wave(.63f*t+i);}
          }else pos=orbit(i,(clock-lag)*speed);
          if(live&&(state==State::Spaventato||(finishingCalm&&seconds<4))){
            const int group=i%creature_lab::Core::calmGroups;
            if(group<core.soothed()){
              const uint32_t stroke=core.strokeAt(group);
              const float delay=.30f*unit(i,23);
              const float since=(now-stroke)*.001f-lag-delay;
              const float fearTime=(stroke-fearAt)*.001f+delay;
              if(since<0)pos=restless(i,fearTime+since);
              else{
                // Conserva la velocità al gesto e riassorbe gradualmente lo scarto dalla corrente.
                const float anchor=stroke*.001f+delay;
                const Point goal=orbit(i,(clock-lag)*speed);
                if(since>2.7f)pos=goal;
                else{
                  const Point start=restless(i,fearTime), prior=restless(i,fearTime-.02f);
                  const Point target=orbit(i,anchor*speed), prevTarget=orbit(i,(anchor-.02f)*speed);
                  const float k=3.4f+unit(i,24), z=k*since;
                  const float damp=(1-ease(since/2.7f))/(1+z+.5f*z*z+z*z*z/6);
                  const float dx=start.x-target.x,dy=start.y-target.y;
                  pos={goal.x+damp*(dx+since*(k*dx+50*(start.x-prior.x-target.x+prevTarget.x))),
                       goal.y+damp*(dy+since*(k*dy+50*(start.y-prior.y-target.y+prevTarget.y)))};
                }
              }
            }
          }
          if(strength<=0)continue;
          if(game&&heart){
            const float unrest=hits*hits*.62f;
            pos.x+=unrest*wave(i*2.39f+t*(2+.1f*(i%13)));
            pos.y+=unrest*wave(i*1.61f-t*(2.5f+.11f*(i%9)));
          }
          float px=centerX+offsetX+joltX+pos.x*size*stretch*radius;
          float py=centerY+offsetY+joltY+pos.y*size*radius;
          const float home=storm?ease((t-7.1f-unit(i,2)*.34f)/1.35f):1;
          if(storm&&home>0){
            const Point path=orbit(i,(clock-lag)*speed);
            px+=(centerX+ox+path.x*awakeScale*awakeSpread-px)*home;
            py+=(centerY+oy+path.y*awakeScale-py)*home;
            if(i>=rewardDots)color={255,uint8_t(124+131*home),uint8_t(27+228*home)};
          }
          if(state==State::Sveglio||storm||game||boredState){
            if(state==State::Sveglio&&live&&fleeing){
              const float age=(now-fleeAt)*.001f-lag;
              const float push=ease(age/.11f)*(1-ease((age-.12f)/.92f));
              const float dx=px-contactX,dy=py-contactY;
              const float distance=(dx<0?-dx:dx)+(dy<0?-dy:dy)+5;
              px+=52*push*dx/distance;py+=52*push*dy/distance;
              px=clamp(px,2,width-3);py=clamp(py,2,height-3);
            }
            const float rest=ease(resting-i)*home;
            const auto perch=bed(i,sleepSeed);
            px+=(centerX+perch.x-px)*rest;py+=(centerY+perch.y-py)*rest;
          }
          if(blend<1&&entryCount){
            const auto origin=entryHeads[i%entryCount];
            const bool fragment=storm&&i%3==0;
            const float coast=clamp((now-transitionAt)*.001f-lag,-.10f,.24f);
            const float startX=fragment?centerX:origin.x+3*origin.vx*coast;
            const float startY=fragment?centerY:origin.y+3*origin.vy*coast;
            const float u=ease((blend-.13f*unit(i,8))/(.7f+.17f*unit(i,9)));
            const float bank=(unit(i,5)-.5f)*1.3f*u*(1-u);
            const float dx=px-startX,dy=py-startY;
            px=startX+dx*u-dy*bank;py=startY+dy*u+dx*bank;
          }
          const int x=roundPixel(px),y=roundPixel(py);
          if(live&&!tail&&i<160){
            auto &head=lastHeads[i];
            if(frameMs&&i<lastCount){
              head.vx=int8_t(clamp((x-head.x)*333.f/frameMs,-110,110));
              head.vy=int8_t(clamp((y-head.y)*333.f/frameMs,-110,110));
            }
            head.x=int16_t(x);head.y=int16_t(y);
          }
          if(x<0||x>=width||y<0||y>=height)continue;
          const float intensity=strength*sink.light;
          if(unison&&!tail){
            out[y*width+x]=creature_lab::rgb565(color);
            if(x+1<width)out[y*width+x+1]=creature_lab::rgb565(color);
          }else if(!tail&&i%3==0)sink.disc(x,y,1,dim(color,strength));
          else {
            const auto ink=creature_lab::rgb565(dim(color,intensity*(tail?.095f+.59f*(1-tail/20.f):1)));
            auto &pixel=out[y*width+x]; if(unison)pixel=creature_lab::rgb565({uint8_t(255-(255-color.r)*intensity*(tail?.30f:1)),uint8_t(255-(255-color.g)*intensity*(tail?.30f:1)),uint8_t(255-(255-color.b)*intensity*(tail?.30f:1))});
            else if(ink>pixel)pixel=ink;
          }
        }
      }
      if(sleeping){
        for(int i=0;i<24;i++){
          const auto perch=bed(i*5,sleepSeed);
          const float phase=fract(seconds*(.32f+.13f*unit(i,3))+unit(i,4));
          const float x=centerX+perch.x+2*wave(phase*8+i), y=centerY+perch.y-2-29*phase;
          sink.disc(int(x),int(y),1,dim(white,.18f+.36f*(1-phase)));
        }
      }
      if(live)lastCount=count>160?160:count;
      if(storm&&seconds<.27f)drawEmber(sink,centerX,centerY,6.8f+seconds*10,seconds*12,1-seconds/.27f);
      if(game){
        const Point start=heart?(live?caught:target(3)):target(seconds);
        for(int j=18;j>0;--j){
          const float back=j*.045f, pastAge=age-back;
          const float u=clamp(pastAge/.65f,0,1);
          const float remain=1-u*u*(3-2*u);
          Point p=heart&&pastAge>=0?start:target(seconds-back);
          const int x=centerX+roundPixel(p.x*remain), y=centerY+roundPixel(p.y*remain);
          out[y*width+x]=creature_lab::rgb565(dim(orange,sink.light*(.52f-.023f*j)));
        }
        const float coreRadius=3.0f+eased*(.68f*hits+.75f*thump);
        drawEmber(sink,centerX+joltX+start.x*(1-eased),centerY+joltY+start.y*(1-eased),
                  coreRadius*(1-.22f*alarm),seconds*4,1,alarm);
      }
      if(state!=State::Sveglio)return;
    }
    if(live&&state==State::Sveglio&&rhythm.phase==RhythmPhase::replay&&flash>.02f)
      ring(sink,30,23+76*(1-flash),0,2,dim(Yellow,flash));
    if(state==State::Sveglio&&(encounterTrace||inherited)){
      dot(sink,0,-61,7,Yellow);
      for(int i=0;i<22;i++){
        const float a=i*.55f,r=i*.27f;
        dot(sink,r*wave(a+Tau/4),-61+r*wave(a),1,{8,12,16});
      }
    }
  }

};

enum class View : uint8_t { live, diagnostic, reference };

inline void renderView(uint16_t* pixels, Creature& creature, View view){
  if(view==View::live){
    creature.render(pixels);
    return;
  }
  if(view==View::reference){
    Creature sample;
    sample.reset(0);
    sample.renderFrame(pixels,referenceMs,creature_lab::State::Sveglio,false,false);
    return;
  }

  const uint16_t swatches[]={
    0xf800,0x07e0,0x001f,0xffff,0x8410,
    creature_lab::rgb565(creature_lab::detail::Blue),
    creature_lab::rgb565(creature_lab::detail::Violet),
    creature_lab::rgb565(creature_lab::detail::Pink),
  };
  for(int y=0;y<height;y++){
    for(int x=0;x<width;x++){
      const int dx=x-centerX, dy=y-centerY, distance=dx*dx+dy*dy;
      uint16_t color=0;
      if(x==0||x==width-1||y==0||y==height-1 ||
         (distance>=58*58&&distance<=59*59) ||
         (dx==0&&dy>=-8&&dy<=8) || (dy==0&&dx>=-8&&dx<=8))color=0xffff;
      if(y>=8&&y<22&&x>=8&&x<22)color=0xf800;
      if(y>=8&&y<22&&x>=width-22&&x<width-8)color=0x07e0;
      if(y>=height-22&&y<height-8&&x>=8&&x<22)color=0x001f;
      if(y>=height-22&&y<height-8&&x>=width-22&&x<width-8)color=0xffe0;
      if(y>=194&&y<212&&x>=64&&x<256){
        color=swatches[(x-64)/24];
      }
      pixels[y*width+x]=color;
    }
  }
}

inline uint32_t frameHash(const uint16_t* pixels){
  uint32_t hash=2166136261u;
  for(int i=0;i<pixelCount;i++){
    hash=(hash^(pixels[i]&255))*16777619u;
    hash=(hash^(pixels[i]>>8))*16777619u;
  }
  return hash;
}
}
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC pop_options
#endif
