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
#include "swarm_audio.h"

namespace lab {
constexpr int width=creature_lab::Width, height=creature_lab::Height;
constexpr int centerX=creature_lab::CenterX, centerY=creature_lab::CenterY;
constexpr int pixelCount=width*height;
constexpr uint32_t referenceMs=2000;

constexpr int winningBeats=5;
constexpr creature_lab::Rgb gamePalette[]={{255,124,27},{255,224,45},{62,235,105},{52,200,255},{255,119,181},{170,94,255}};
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
      mistake(now,RhythmResult::timing);
      return;
    }
    if(!started){started=true;firstHitAt=now;}
    due+=period;
    if(accepted){measured[0]=measured[1];measured[1]=now-lastGesture;}
    lastGesture=now;errorShown=false;
    ++accepted;
    if(stage<(accepted+1)/2)stage=(accepted+1)/2;
    result=RhythmResult::correct;
    if(accepted==winningBeats){success=true; result=RhythmResult::success;}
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
inline void drawEmber(SwarmSink &sink,float cx,float cy,float radius,float phase,float opacity,float alarm=0,creature_lab::Rgb ink=fireflies::orange){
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
      pixel=creature_lab::rgb565({mix((pixel>>11)*255/31,ink.r*sink.light),
        mix(((pixel>>5)&63)*255/63,(ink.g+(255-ink.g)*.42f*inner)*(1-.9f*alarm)*sink.light),
        mix((pixel&31)*255/31,(ink.b+(255-ink.b)*.22f*inner)*(1-.8f*alarm)*sink.light)});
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
      const float py=centerY+radius*arch*y+arch*arch*ripple*(8+10*tension);
      const float sparkle=bounded(1-steps*(u>glint?u-glint:glint-u));
      silkPixel(out,px,py,intact*(.09f+.12f*seed+.34f*(ripple*ripple)),ink);
      if(sparkle>0)silkPixel(out,px,py,intact*.92f*sparkle,white);
    }
    for(int side=-1;side<=1;side+=2){
      for(int j=0;j<=84;++j){
        const float u=j/84.f;
        const Point root=rootPoint(i,side,radius,u);
        silkPixel(out,centerX+root.x,centerY+root.y+1.4f*u*(1-u)*wave(clock*.85f+u*5+side),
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
  int invitationColor=0,stormColor=0;
  static constexpr uint32_t awakeEnergyMs=60000, sleepEnergyMs=10000;
  uint32_t participatedAt=0, previousTap=0, panicAt=0;
  static constexpr uint32_t doubleTapMs=300, panicMs=250;
  int wrongTaps=0;
  bool panic=false;
  struct StrokePoint {int16_t x,y;uint32_t at;};
  StrokePoint trail[20]{};
  unsigned trailCursor=0,trailLength=0;
  void rememberStroke(int x,int y){
    trail[trailCursor]={int16_t(x),int16_t(y),now};
    trailCursor=(trailCursor+1)%20;
    if(trailLength<20)++trailLength;
  }
  void paintStroke(uint16_t* out) const {
    for(unsigned k=1;k<trailLength;k++){
      const auto a=trail[(trailCursor+20-trailLength+k-1)%20],b=trail[(trailCursor+20-trailLength+k)%20];
      const uint32_t age=now-b.at;
      if(age>=460)continue;
      const int dx=b.x-a.x,dy=b.y-a.y;
      const int length=(dx<0?-dx:dx)+(dy<0?-dy:dy);
      for(int j=0;j<=length;j+=2){
        const float u=length?float(j)/length:0;
        silkPixel(out,a.x+dx*u,a.y+dy*u,.42f*(1-age/460.f),{108,168,173});
      }
    }
  }
  creature_lab::Rgb memoryInk(int i) const {return gamePalette[((i-1)/5)%6];}
  void restoreWins(int wins){
    rewardDots=wins*5;invitationColor=wins%6;
  }
  fireflies::Point invitation() const {
    using namespace fireflies;
    const float t=now*.001f;
    Point p={85*wave(.61f*t)+12*wave(1.13f*t),56*wave(.83f*t+.8f)};
    return between(p,bed(0,sleepSeed),ease((32-energy)/3.f));
  }
  bool onInvitation(int x,int y) const {
    const auto p=invitation();
    const float dx=x-centerX-p.x,dy=y-centerY-p.y;
    if(dx*dx+dy*dy<=26*26)return true;
    if(drawnState!=int(creature_lab::State::Sveglio)||!lastCount)return false;
    const int sx=x-lastHeads[0].x,sy=y-lastHeads[0].y;
    return sx*sx+sy*sy<=26*26;
  }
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
  bool earlyWake=false;
  float resting=0,illnessAtDeath=0;
  uint32_t fleeAt=0,sleepSeed=0,fearAt=0;
  bool finishingCalm=false, newlyBorn=false;
  creature_lab::Input input;
  creature_lab::Core core{};
  uint32_t now=0, touchAt=0;
  bool touched=false, touchQueued=false;
  int accent=caress;
  Blow blow;
  Rhythm rhythm;
  SwarmAudio audio;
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
  bool rhythmTap=false, shakeActive=false, lightQueued=false, contactQueued=false;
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
  bool touchBeganAwake=false, fearTouch=false, holding=false;
  int fingerX=centerX,fingerY=centerY, pathLength=0, fearTaps=0;
  uint32_t holdStart=0, irritatedAt=0, tippedMs=0;
  float curiosity=0, roll=0, rollVelocity=0, rollY=0, velocityY=0, overturn=0;
  fireflies::Point sleepingPlace(int i) const {
    auto p=fireflies::bed(i,sleepSeed);
    p.x=clamp(p.x+roll*(.55f+.45f*fireflies::unit(i,2)),-155,155);
    p.y=clamp(p.y+rollY*(.8f+.2f*fireflies::unit(i,10)),-115,118);
    p.y-=clamp((roll>0?roll:-roll)*.12f-(155-(p.x>0?p.x:-p.x)),0,19)*fireflies::unit(i,8);
    return p;
  }
  void beginTouch(int x,int y){
    holding=true;holdStart=now;fingerX=x;fingerY=y;pathLength=0;
    fearTouch=core.state()==creature_lab::State::Spaventato;
    contactX=x;contactY=y;dragDistance=0;trailLength=0;rememberStroke(x,y);
    touchBeganAwake=core.state()==creature_lab::State::Sveglio;
    if(touchBeganAwake){
      if(onInvitation(x,y)&&energy>input.sogliaEnergiaGioco){
        touchBeganAwake=false;gesture(play);
      }else{fleeing=true;fleeAt=now;}
    }
    else if(!fearTouch)gesture(contact);
  }
  void moveTouch(int x,int y){
    int dx=x-contactX,dy=y-contactY;
    int distance=(dx<0?-dx:dx)+(dy<0?-dy:dy);
    const auto &last=trail[(trailCursor+19)%20];
    if((x-last.x)*(x-last.x)+(y-last.y)*(y-last.y)>=9){
      pathLength+=(x>last.x?x-last.x:last.x-x)+(y>last.y?y-last.y:last.y-y);
      rememberStroke(x,y);
    }
    fingerX=x;fingerY=y;
    if(distance>dragDistance)dragDistance=distance;
  }
  void endTouch(uint32_t duration){
    holding=false;
    if(dragDistance>40||(pathLength>=48&&dragDistance>=10)){
      if(duration>=270)gesture(caress);
    }else if(fearTouch&&duration<450&&core.state()==creature_lab::State::Spaventato)gesture(contact);
    else if(touchBeganAwake&&core.state()==creature_lab::State::Sveglio)
      {if(duration<450)gesture(contact);}
    touchBeganAwake=false;
  }
  void gesture(int event){
    lastGesture=event;
    switch(event){
      case caress: input.carezza=true; if(hasHatched()){changeNeed(2,mood,5,stroke);changeNeed(3,social,1,stroke);solitudeClock=0;}accent=caress;touchQueued=true;break;
      case shake:
        if(core.state()==creature_lab::State::GiocoFisico)lightQueued=true;
        else input.scossaForte=true;
        break;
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
        if(core.state()==creature_lab::State::Spaventato){++fearTaps;irritatedAt=now;}
        if(core.state()==creature_lab::State::Dorme)input.wake=true;
        if(core.state()==creature_lab::State::Sveglio){
          if(!touchBeganAwake){fleeing=true;fleeAt=now;}
          if(pokes&&now-previousTap<=doubleTapMs)input.scossaForte=true;
          pokes=1;previousTap=now;
        }
        if(core.state()==creature_lab::State::Storm)input.scossaForte=true;
        if(core.state()==creature_lab::State::GiocoFisico&&rhythm.heartActive)rhythmTap=true;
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
    input.shaken=input.scossaForte||lightQueued;
    if(holding&&!input.premuto&&now-holdStart>0)holding=false;
    const bool exploring=holding&&touchBeganAwake&&previous==State::Sveglio&&dragDistance<15;
    curiosity+=((exploring?clamp((now-holdStart)/2000.f,0,1):0)-curiosity)*smoothing(dt,exploring?80:360);
    if(previous==State::Dorme){
      const float seconds=clamp(dt*.001f,0,.1f);
      rollVelocity+=(tilt*155-rollVelocity)*smoothing(dt,350);
      roll=clamp(roll+rollVelocity*seconds,-300,300);
      velocityY+=((.17f+tiltY)*125-velocityY)*smoothing(dt,360);
      rollY=clamp(rollY+velocityY*seconds,-228,0);
      tippedMs=(overturn>.60f||tilt*tilt+tiltY*tiltY>.67f)?tippedMs+dt:0;
    }else tippedMs=0;
    input.sleepFright=tippedMs>=220;
    input.fearOverload=fearTaps>=3;
    if(pokes&&now-previousTap>doubleTapMs)pokes=0;
    if(panic&&previous==State::GiocoFisico&&now-panicAt>=panicMs)input.scossaForte=true;
    if(input.scossaForte){shakeAt=now;shakeActive=true;rhythm.stop();}
    const int priorHits=rhythm.accepted, cracksBefore=core.cracks();
    const uint32_t priorSound=rhythm.soundSequence;
    const bool strokeSound=input.carezza, tapSound=contactQueued, voiceSound=touchQueued&&accent==voice;
    const bool hadError=rhythm.errorShown;
    const uint32_t priorError=rhythm.errorAt;
    if(!input.scossaForte&&!panic){
      const bool light=(lightQueued||rhythmTap)&&(previous==State::Sveglio||previous==State::GiocoFisico);
      rhythm.update(now,previous==State::GiocoFisico,light,contactQueued||touchQueued);
      if(previous==State::GiocoFisico&&light){
        if(rhythm.lastGesture==now&&rhythm.accepted>0)wrongTaps=0;
        else if(rhythmTap&&++wrongTaps>=3){
          panic=true;panicAt=now;rhythm.mistake(now,RhythmResult::timing);
        }
      }
    }
    if(previous==State::GiocoFisico&&(rhythmTap||lightQueued))participatedAt=now;
    input.ritmoScaduto=previous==State::GiocoFisico&&now-participatedAt>=10000;
    input.ritmoCompletato=rhythm.success&&!input.scossaForte;
    if(input.ritmoCompletato)rhythm.success=false;
    const float ex=(contactX-centerX)/(fireflies::bubbleRadius+2), ey=(contactY-centerY)/(fireflies::bubbleRadius+2);
    input.eggTap=contactQueued && ex*ex+ey*ey<=1;
    rhythmTap=lightQueued=contactQueued=false;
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
    if(hasHatched()&&previous!=State::Dorme)changeNeed(0,food,-ticks(foodClock,dt,10000),metabolism);
    if(previous==State::GiocoFisico && rhythm.accepted>priorHits)changeNeed(0,food,2,beat);

    if(previous==State::Sveglio||previous==State::Annoiato){
      changeNeed(2,mood,-ticks(boredomClock,dt,20000),boredom);
      changeNeed(3,social,-ticks(solitudeClock,dt,30000),solitude);
    }
    const bool active=previous==State::Sveglio||previous==State::Annoiato||
                      previous==State::GiocoFisico||previous==State::Storm;
    if(active||previous==State::Dorme){
      energyClock+=dt;
      const uint32_t ticks=energyClock/(previous==State::Dorme?sleepEnergyMs:awakeEnergyMs);
      energyClock%=previous==State::Dorme?sleepEnergyMs:awakeEnergyMs;
      if(ticks){
        changeNeed(1,energy,previous==State::Dorme?int(ticks):-int(ticks),previous==State::Dorme?sleep:activity);
        if(energy>=30)earlyWake=false;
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
      stormColor=invitationColor;
      invitationColor=(invitationColor+1)%6;
      rewardDots+=5;
      changeNeed(1,energy,-20,victory);
      changeNeed(2,mood,20,victory);
      changeNeed(0,food,20,victory);
    }

    if(state==State::Morto&&previous!=state)finalPopulation=populationBefore;
    if(state==State::Unisono&&previous!=state){changeNeed(3,social,8,meeting);solitudeClock=0;}
    if(state!=previous){
      if(state==State::Morto)illnessAtDeath=previous==State::Malato?(now-transitionAt)*.001f:0;
      distressClock=0;
      if(state==State::Dorme){roll=rollVelocity=rollY=velocityY=0;sleepSeed=now;energyClock=0;}
      if(previous==State::Dorme){earlyWake=energy<30;energyClock=0;}
    }
    input.wake=false;
    if(state!=previous){
      if(state==State::Spaventato){fearAt=now;fearTaps=0;}
      newlyBorn=previous==State::Nascita&&state==State::Sveglio;
      finishingCalm=previous==State::Spaventato&&state==State::Sveglio;
    }
    if(state!=previous){panic=false;wrongTaps=0;pokes=0;fleeing=false;transitionAt=now;}
    if(state==State::GiocoFisico&&previous!=state){
      shownHits=0; rhythm.accepted=0;
      participatedAt=gameAt=now; rhythm.stop(); caught=invitation(); rhythm.begin(now);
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
    if(core.cracks()>cracksBefore){
      const int cracks=core.cracks();
      audio.strike(240+32*cracks,cracks==creature_lab::hatchTouches?.48f:1.13f,cracks==creature_lab::hatchTouches?.64f:.19f,cracks==creature_lab::hatchTouches?.69f:.19f);
    }else if(previous==State::GiocoFisico&&rhythm.accepted>priorHits)
      audio.strike(375+62*rhythm.accepted,1.43f,state==State::Storm?.38f:.21f,.08f);
    else if(previous!=state)audio.transition(state);
    else if(rhythm.errorShown&&(!hadError||priorError!=rhythm.errorAt))audio.strike(330,.43f,.14f,.72f);
    else if(rhythm.soundSequence!=priorSound)audio.strike(rhythm.hz,state==State::Unisono?1.12f:.55f,.14f,.08f);
    else if(hasHatched()&&strokeSound)audio.strike(245,1.47f,.39f,.08f);
    else if(hasHatched()&&voiceSound)audio.strike(294,1.18f,.26f,.13f);
    else if(tapSound&&state==State::Sveglio)audio.strike(192,.48f,.22f,.54f);
    mood=clamp(mood+effects.deltaUmore,0,100);
    shownScale+=(growth-shownScale)*smoothing(elapsed,93);
    if(effects.rinato){
      const creature_lab::Input defaults;
      energyClock=distressClock=0;earlyWake=false;resting=0;energy=defaults.energia;
      mood=defaults.umore;
      food=defaults.nutrimento;
      social=65;
      foodClock=solitudeClock=boredomClock=0;
      for(int i=0;i<4;i++){needCause[i]=initial;needDelta[i]=0;}
      touched=false;
      growth=1;
      shownScale=0;
      restoreWins(0);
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
    paintStroke(out);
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


    float scale=1, spread=1, light=1;
    int ox=0,oy=0;
    if(state!=State::Morto){
      scale=live?clamp(shownScale,.35f,1.45f):1;
      scale*=.66f+clamp(food,0,100)*.004f;
      spread=.86f+clamp(social,0,100)*.0022f;
      light=.45f+clamp(mood,0,100)*.0055f;
      if(live&&input.coperto)light*=.36f;
      if(live&&touched)scale+=.045f*elasticity*wave(Tau*.5f*(now-touchAt)/600.f);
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
      sink.clear({0,0,0});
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
      const float alarm=game&&panic?1:heart&&live&&rhythm.errorShown?1-ease((now-rhythm.errorAt)/430.f):0;
      const float joltX=alarm*4*wave(1.3f+(now-rhythm.errorAt)*.073f);
      const float joltY=alarm*3*wave(.6f+(now-rhythm.errorAt)*.098f);
      const float pulse=wave(Tau*(beatAge+.25f));
      const float crest=.5f+.5f*pulse;
      const float thump=crest*crest*crest;
      const float hitPhase=live&&rhythm.accepted?bounded((now-rhythm.lastGesture)/420.f):0;
      const float response=4*hitPhase*(1-hitPhase);
      const float radius=heart?(1+eased*(-.53f+.17f*hits+.07f*response+.12f*thump))*(1-.38f*alarm):1;
      const float size=screenSpace?1:sink.scale;
      const float stretch=screenSpace?1:sink.spread;
      const int offsetX=screenSpace?0:ox, offsetY=screenSpace?0:oy;
      const float awakeScale=sink.scale, awakeSpread=sink.spread;
      sink.scale=sink.spread=1;sink.form=0;sink.centerOffsetX=sink.centerOffsetY=0;
      const int biological=dead&&live?finalPopulation:int(clamp(food,0,100));
      const int population=biological>rewardDots?biological:rewardDots+1;
      const int count=birth&&cracks<creature_lab::hatchTouches?0:population;
      const float clock=live?now*.001f:seconds;
      const float entryAge=(now-transitionAt)*.001f;
      // Scarto rispetto alla corrente di arrivo, calcolato una volta per individuo.
      static Point displacement[160], initialDrift[160];
      const bool entering=live&&entryCount&&entryAge<2.8f;
      const bool firstFrame=!lastCount;

      const auto gameInk=gamePalette[storm?stormColor:invitationColor];
      if(storm||unison){
        // Tre posizioni già rasterizzate: una sola valutazione di moto per individuo e fotogramma.
        constexpr int maxParticles=2048;
        static uint32_t history[3][maxParticles]{};
        static unsigned slot=0,frames=0;
        static uint32_t previousTime=0;
        static int previousScene=-1;
        const int scene=int(state);
        if(previousScene!=scene||elapsed<=previousTime||elapsed-previousTime>180)frames=0;
        previousScene=scene;previousTime=elapsed;
        int n=int(clamp(24*biological,0,maxParticles));
        if(n<population)n=population;
        const float returning=storm?ease((seconds-13)/3):0;
        const float cloudMix=ease((seconds-3)/1.2f);
        const float oldLight=sink.light;
        sink.light=1;
        for(int i=0;i<n;++i){
          const bool memory=i>0&&i<=rewardDots;
          const auto stored=memory?memoryInk(i):white;
          Point pos;
          // Due terzi dei duplicati riprendono il capogioco. Gli altri evocano i premi e il bianco.
          const auto echoInk=(rewardDots&&i%9!=8)?memoryInk(1+(i/3)%rewardDots):white;
          auto ink=storm?(memory?stored:i%3==2?echoInk:gamePalette[stormColor]):spectrum[i%8];
          float brightness=.72f+.28f*unit(i,17);
          if(unison){
            pos=jelly(i,seconds);
            if(memory)ink=stored;
          }else{
            if(cloudMix<=0)pos=burst(i,seconds,false);
            else if(cloudMix>=1)pos=cloud(i,seconds);
            else pos=between(burst(i,seconds,false),cloud(i,seconds),cloudMix);
            if(returning>0){
              if(i<population){
                Point home=orbit(i,clock*speed);
                home={ox+home.x*awakeScale*awakeSpread,oy+home.y*awakeScale};
                home=between(home,bed(i,sleepSeed),ease(resting-i));
                if(i==0)home=invitation();
                pos=between(pos,home,returning);
                const auto dest=i==0?gamePalette[invitationColor]:stored;
                ink={uint8_t(ink.r+(dest.r-ink.r)*returning),uint8_t(ink.g+(dest.g-ink.g)*returning),uint8_t(ink.b+(dest.b-ink.b)*returning)};
              }else brightness*=1-returning;
            }
          }
          const int x=roundPixel(centerX+pos.x),y=roundPixel(centerY+pos.y);
          const bool visible=x>=0&&x<width&&y>=0&&y<height;
          for(unsigned back=1;back<=frames&&back<=3;back++){
            const auto idx=history[(slot+3-back)%3][i%maxParticles];
            if(idx)out[idx-1]=creature_lab::rgb565(dim(ink,brightness*(.48f-.10f*back)));
          }
          const uint32_t idx=visible?1+y*width+x:0;
          history[slot][i%maxParticles]=idx;
          if(idx)out[idx-1]=creature_lab::rgb565(dim(ink,brightness));
          if(i<160&&live)lastHeads[i]={int16_t(x),int16_t(y),0,0};
        }
        slot=(slot+1)%3;if(frames<3)++frames;
        if(live)lastCount=n>160?160:n;
        sink.light=oldLight;
        return;
      }
      if(birth){
        drawMembrane(out,cracks,clock,sinceTap);
        if(cracks==creature_lab::hatchTouches)drawCrumbs(out,sinceTap);

      }
      // In live, ricampiona le posizioni realmente disegnate. Il confronto statico resta analitico.
      constexpr int samples=19, tracks=160;
      static uint32_t pathHistory[samples][tracks]{};
      static uint32_t stamp=0,sceneStart=0;
      static int scene=-1,ring=0,filled=0;
      const bool replay=live&&!birth&&!dead&&count<=tracks;
      if(replay&&finishingCalm&&scene==int(State::Spaventato)&&state==State::Sveglio){
        scene=int(state);sceneStart=transitionAt;
      }
      if(replay&&(scene!=int(state)||sceneStart!=transitionAt||now-stamp>300)){
        filled=ring=0;stamp=now;sceneStart=transitionAt;scene=int(state);
      }
      const bool capture=replay&&(now-stamp>=55||!filled);
      if(replay){
        for(int k=filled;k>0;--k){
          const auto *row=pathHistory[(ring+samples-k)%samples];
          const float light=(.11f+.50f*(1-k/20.f))*sink.light;
          for(int i=state==State::Sveglio?1:0;i<count;i++){
            const uint32_t sample=row[i], idx=sample&0x1ffffu;
            if(!idx)continue;
            const creature_lab::Rgb recorded={uint8_t(((sample>>17)&31)*255/31),uint8_t(((sample>>22)&31)*255/31),uint8_t((sample>>27)*255/31)};
            const auto ink=panic?creature_lab::Rgb{255,18,16}:recorded;
            out[idx-1]=creature_lab::rgb565(dim(ink,light));
          }
        }
        if(capture)for(int i=0;i<tracks;++i)pathHistory[ring][i]=0;
      }
      for(int tail=(dead||replay)?0:19;tail>=0;--tail){
        for(int i=0;i<count;++i){
          const float lag=tail*(sickState?.018f:.059f);
          const float t=seconds-lag;
          if((boredState||sickState)&&t<0)continue;
          float strength=1;
          Point pos;
          if(state==State::Sveglio&&i==0&&!(finishingCalm&&seconds<3))continue;
          const auto homeInk=i>0&&i<=rewardDots?memoryInk(i):white;
          auto color=homeInk;
          if(game){
            const float colored=bounded(hits-(i%winningBeats));
            color={uint8_t(homeInk.r+(gameInk.r-homeInk.r)*colored),uint8_t((homeInk.g+(gameInk.g-homeInk.g)*colored)*(1-.95f*alarm)),uint8_t((homeInk.b+(gameInk.b-homeInk.b)*colored)*(1-.95f*alarm))};
          }
          if(sickState||dead){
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
            pos=sleepingPlace(i);
            if(i==0&&seconds<1.6f){
              const float phase=(clock-seconds);
              Point start={85*wave(.61f*phase)+12*wave(1.13f*phase),56*wave(.83f*phase+.8f)};
              pos=between(between(start,pos,ease((32-energy)/3.f)),pos,ease((seconds-.6f)/1.f));
            }
            color=i==0?gamePalette[invitationColor]:white; sink.light=1;
          }else if(state==State::Spaventato){
            pos=restless(i,t);
            color=white;
          }else if(birth){
            const float age=sinceTap-lag;
            if(age<0)continue;
            const Point path=orbit(i,(clock-lag)*speed);
            pos=hatching(i,age,{ox+path.x*awakeScale*awakeSpread,oy+path.y*awakeScale});
          }else if(boredState){
            if(i%4)pos=bored(i,t,strength);
            else {pos=orbit(i,0);pos.x+=11*wave(.47f*t+i);pos.y+=7*wave(.63f*t+i);}
          }else pos=orbit(i,(clock-lag)*speed);
          if(state==State::Spaventato||(live&&finishingCalm&&seconds<4)){
            const int group=i%creature_lab::Core::calmGroups;
            const float delay=.64f*unit(i,23);
            const float settling=live&&group<core.soothed()
              ?ease(((now-core.strokeAt(group))*.001f-lag-delay)/(1.25f+.9f*unit(i,7))):0;
            const float agitation=1-settling;
            const float ft=live?(now-fearAt)*.001f-lag:t;
            const float irrit=state==State::Spaventato&&fearTaps?1-ease((now-irritatedAt)/540.f):0;
            // Una stessa corrente resta sotto il moto nervoso e riemerge individuo per individuo.
            pos=orbit(i,(clock-lag)*speed);
            pos.x+=agitation*(23*wave(ft*3.1f+i)+(.8f+irrit)*7*wave(ft*29+i*.8f));
            pos.y+=agitation*(18*wave(ft*3.7f+i*.36f)+(.8f+irrit)*7*wave(ft*32+i));
            if(irrit>0)color={255,uint8_t(255*(1-irrit)),uint8_t(255*(1-irrit))};
          }
          if(i>0&&i<=rewardDots&&!(state==State::Spaventato&&fearTaps&&now-irritatedAt<540)){color=homeInk;strength=dead?.42f:1.f;}
          if(game&&panic)color={255,18,16};
          if(strength<=0)continue;
          if(game&&heart){
            const float unrest=hits*hits*.62f;
            pos.x+=unrest*wave(i*2.39f+t*(2+.1f*(i%13)));
            pos.y+=unrest*wave(i*1.61f-t*(2.5f+.11f*(i%9)));
          }
          float px=centerX+offsetX+joltX+pos.x*size*stretch*radius;
          float py=centerY+offsetY+joltY+pos.y*size*radius;
          if(state==State::Sveglio||state==State::Spaventato||game||boredState){
            if(state==State::Sveglio&&live&&fleeing){
              const float age=(now-fleeAt)*.001f-lag;
              const float push=ease(age/.11f)*(1-ease((age-.12f)/.92f));
              const float dx=px-contactX,dy=py-contactY;
              const float distance=(dx<0?-dx:dx)+(dy<0?-dy:dy)+5;
              px+=52*push*dx/distance;py+=52*push*dy/distance;
              strength*=1-.56f*push;
              px=clamp(px,2,width-3);py=clamp(py,2,height-3);
            }
            const float rest=ease(resting-i);
            const auto perch=bed(i,sleepSeed);
            px+=(centerX+perch.x-px)*rest;py+=(centerY+perch.y-py)*rest;
          }
          float approach=0;
          if(state==State::Sveglio&&live&&curiosity>.002f){
            approach=ease((curiosity-.12f-.53f*unit(i,5))/.35f)*(1-ease(resting-i));
            const float phase=i*2.39996f+clock*(.45f+.35f*unit(i,8));
            const float bite=10+12*unit(i,6)+2.4f*wave(clock*8+i);
            px+=(fingerX+bite*wave(phase)-px)*approach;
            py+=(fingerY+bite*wave(phase+Tau/4)-py)*approach;
          }
          // Il primo individuo emerge dal pasto o dal balletto già sulla traiettoria dell'invito.
          if(i==0&&birth){
            const float appear=ease((sinceTap-lag-6.7f)/1.1f);
            if(appear>0){
              const auto beacon=invitation();
              px+=(centerX+beacon.x-px)*appear;
              py+=(centerY+beacon.y-py)*appear;
              const auto nextInk=white;
              if(!tail)drawEmber(sink,px,py,1+2.2f*appear,clock,appear,0,nextInk);
            }
          }
          if(entering&&!tail&&i<160){
            const auto origin=entryHeads[i%entryCount];
            if(firstFrame){
              displacement[i]={origin.x-px,origin.y-py};
              initialDrift[i]={3.f*origin.vx,3.f*origin.vy};
            }
            const float k=3.6f+2.7f*unit(i,8), z=k*entryAge;
            const float decay=(1-ease(entryAge/2.8f))/(1+z+.5f*z*z+z*z*z/6);
            const float bank=wave(entryAge*(2+unit(i,12)))*(.4f*unit(i,4)-.2f);
            const auto d=displacement[i], v=initialDrift[i];
            px+=decay*((1+z)*d.x+entryAge*v.x-bank*d.y);
            py+=decay*((1+z)*d.y+entryAge*v.y+bank*d.x);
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
          if(capture){
            const auto trailInk=dim(color,strength);
            pathHistory[ring][i]=uint32_t(1+y*width+x)|(uint32_t(trailInk.r>>3)<<17)
              |(uint32_t(trailInk.g>>3)<<22)|(uint32_t(trailInk.b>>3)<<27);
          }
          const float intensity=strength*sink.light;
          const bool near=(approach>.72f||game&&hits>2.5f)&&i%4==0;
          if(!tail&&(near||i%3==0)&&strength>.65f)sink.disc(x,y,near?2:1,dim(color,strength));
          else {
            const auto ink=creature_lab::rgb565(dim(color,intensity*(tail?.095f+.59f*(1-tail/20.f):1)));
            auto &pixel=out[y*width+x];if(ink>pixel)pixel=ink;
          }
        }
      }
      if(capture){ring=(ring+1)%samples;if(filled<samples)++filled;stamp=now;}
      if(sleeping){
        const Point sleeper=live&&lastCount?Point{float(lastHeads[0].x-centerX),float(lastHeads[0].y-centerY)}:sleepingPlace(0);
        const float breath=.5f+.5f*wave(Tau*seconds*.2f);
        drawEmber(sink,centerX+sleeper.x,centerY+sleeper.y-4,2.4f+2.3f*breath,clock,.7f,0,gameInk);
        for(int i=0;i<24;i++){
          const auto perch=sleepingPlace(i*5);
          const float phase=fract(seconds*(.32f+.13f*unit(i,3))+unit(i,4));
          const float x=centerX+perch.x+2*wave(phase*8+i), y=centerY+perch.y-2-29*phase;
          sink.disc(int(x),int(y),1,dim(white,.18f+.36f*(1-phase)));
        }
      }
      if(state==State::Sveglio){
        Point p=invitation();
        if(live&&finishingCalm&&seconds<3){
          const Point path=orbit(0,clock*speed);
          p=between({ox+path.x*awakeScale*awakeSpread,oy+path.y*awakeScale},p,ease(seconds/3));
        }
        if(live&&curiosity>.01f){
          for(int y=-18;y<=18;++y)for(int x=-18;x<=18;++x){
            const float glow=1-(x*x+y*y)/324.f;
            if(glow>0)silkPixel(out,fingerX+x,fingerY+y,.20f*curiosity*glow*glow,white);
          }
        }
        sink.light=1;
        const float reveal=live&&finishingCalm?ease((seconds-.4f)/2.6f):live&&newlyBorn?.3f+.7f*ease(seconds/.7f):1;
        drawEmber(sink,centerX+p.x,centerY+p.y,1+reveal*(4.9f+1.2f*wave(clock*3)),clock,reveal,0,gameInk);
        if(live){lastHeads[0].x=centerX+p.x;lastHeads[0].y=centerY+p.y;}
      }
      if(live)lastCount=count>160?160:count;
      if(game){
        const Point start=heart?(live?caught:target(3)):target(seconds);
        for(int j=18;j>0;--j){
          const float back=j*.045f, pastAge=age-back;
          const float u=clamp(pastAge/.65f,0,1);
          const float remain=1-u*u*(3-2*u);
          Point p=heart?start:target(seconds-back);
          const int x=centerX+roundPixel(p.x*remain), y=centerY+roundPixel(p.y*remain);
          out[y*width+x]=creature_lab::rgb565(dim(gameInk,sink.light*(.52f-.023f*j)));
        }
        const float coreRadius=5.8f+eased*(1.13f*hits+2.f*thump+1.3f*response);
        drawEmber(sink,centerX+joltX+start.x*(1-eased),centerY+joltY+start.y*(1-eased),
                  coreRadius*(1-.22f*alarm),seconds*4,1,alarm,panic?creature_lab::Rgb{255,18,16}:gameInk);
      }
      if(state!=State::Sveglio)return;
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
