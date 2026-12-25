#pragma once
#include <stdint.h>
// Sandbox di forma/reazione; non è il nucleo ufficiale del corso.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC push_options
#pragma GCC optimize ("O2,fp-contract=off")
#elif defined(__clang__)
#pragma clang fp contract(off)
#endif
#include "creature_lab_core.h"
#include "fireflies.h"
#include "swarm_audio.h"
#include "swarm_motion.h"
#define CREATURE_APART __attribute__((noinline))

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
  uint32_t tolerance=320, pauseMs=1100, responseMs=5000;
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
  // L'anticipo del gesto non deve spostare il battito che si vede e si sente.
  uint32_t pattern[4]={1080,1080,1080,1080},cueIndex=0,scoreIndex=0;
  void begin(uint32_t now,int wins=0){
    static constexpr uint16_t patterns[][4]={
      {1080,1080,1080,1080},{980,980,980,980},{1020,940,860,980},
      {980,820,820,1060},{760,1160,760,1160},{940,700,980,1100},
      {720,1060,880,760},{1020,680,720,1080},{740,940,700,1140}
    };
    const int level=wins<4?wins:4+(wins-4)%5;
    for(int i=0;i<4;i++)pattern[i]=patterns[level][i];
    heartActive=true;errorShown=false;started=false;
    heartStart=now; nextBeat=now+650; lastBeat=0; scoredBeat=0;
    due=nextBeat; entered=now; beats=received=accepted=0;
    cueIndex=scoreIndex=0;
    motif[0]=pattern[0];motif[1]=pattern[1]; measured[0]=measured[1]=0;
    phase=RhythmPhase::echo; result=RhythmResult::none;
  }
  void heartbeat(uint32_t now,bool light){
    const uint32_t bar=pattern[0]+pattern[1]+pattern[2]+pattern[3];
    if(int32_t(now-nextBeat)>=0){
      nextBeat+=((now-nextBeat)/bar)*bar;
      do{
        lastBeat=nextBeat;
        motif[0]=pattern[cueIndex++%4];motif[1]=pattern[cueIndex%4];
        nextBeat+=motif[0];
      }while(int32_t(now-nextBeat)>=0);
      pulse(now,523);
    }
    if(int32_t(now-due)>int32_t(settings.tolerance)){
      due+=((now-due-settings.tolerance-1)/bar)*bar;
      while(int32_t(now-due)>int32_t(settings.tolerance))due+=pattern[scoreIndex++%4];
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
    due+=pattern[scoreIndex++%4];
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
  // Pesi interi (6 bit per asse): è la funzione più chiamata del disegno.
  const int ix=int(x),iy=int(y);
  const int right=int((x-ix)*64+.5f),low=int((y-iy)*64+.5f);
  const int r8=int(power*color.r*32),g8=int(power*color.g*64),b8=int(power*color.b*32);
  auto *pixel=out+iy*width+ix;
  const auto add=[&](uint16_t &p,int weight){
    const int r=(p>>11)+((r8*weight+(1<<19))>>20);
    const int g=((p>>5)&63)+((g8*weight+(1<<19))>>20);
    const int b=(p&31)+((b8*weight+(1<<19))>>20);
    p=uint16_t(((r>31?31:r)<<11)|((g>63?63:g)<<5)|(b>31?31:b));
  };
  add(pixel[0],(64-right)*(64-low));add(pixel[1],right*(64-low));
  add(pixel[width],(64-right)*low);add(pixel[width+1],right*low);
}
// Pavimento e soffitto proiettati sullo stesso punto di fuga. I piani
// lontani occupano meno righe e riflettono meno luce.
inline void drawDepthGrid(uint16_t* out,float dx,float dy){
  const float vanX=centerX+dx, vanY=centerY+dy;
  for(int side=-1;side<=1;side+=2){
    int lastBand=-1;
    for(int row=0;row<height;++row){
      const int y=side<0?row:height-1-row;
      const float projection=(y-vanY)/(side*120.f-dy);
      if(projection<.19f)break;
      const int band=int((1/projection-1)*3.2f);
      const uint8_t gray=uint8_t(9+65*projection*projection);
      const auto ink=creature_lab::rgb565({gray,gray,gray});
      const float left=vanX+(-8-vanX)*projection, pitch=42*projection;
      if(lastBand>=0&&lastBand!=band){
        for(int x=int(left);x<=int(left+8*pitch);++x)
          if(x>=0&&x<width)out[y*width+x]=ink;
      }else for(int rail=0;rail<=8;++rail){
        const int x=int(left+rail*pitch+.5f);
        if(x>=0&&x<width)out[y*width+x]=ink;
      }
      lastBand=band;
    }
  }
}
// Lettere 7x7 con gradini da tre pixel e alone rosso sul fondo della stanza.
inline void drawGameOver(uint16_t *out,float seconds){
  static constexpr uint8_t rows[8][7]={
    {31,48,96,103,99,51,31}, {28,54,99,99,127,99,99},
    {99,119,127,107,99,99,99}, {127,96,96,124,96,96,127},
    {62,99,99,99,99,99,62}, {99,99,99,99,54,28,8},
    {127,96,96,124,96,96,127}, {126,99,99,126,108,102,99}
  };
  using namespace creature_lab::detail;
  const float y0=110+5*wave(seconds*2.2f);
  const float light=(.93f+.07f*wave(seconds*2.2f))*fireflies::ease(seconds/.42f);
  for(int n=0;n<8;n++)for(int row=0;row<7;row++)for(int col=0;col<7;col++){
    if(!(rows[n][row]&(64>>col)))continue;
    const int x=54+n*24+(n>=4?24:0)+col*3;
    const float top=y0+row*3;
    for(int dy=-3;dy<7;dy++)for(int dx=-3;dx<6;dx++){
      const int y=int(top)+dy;
      const float a=dx<0?-dx:dx>2?dx-2:0;
      const float b=y<top?top-y:y>top+2?y-top-2:0;
      const float d=a*a+b*b;
      const float glow=light/(1+.38f*d+.22f*d*d);
      auto &px=out[y*width+x+dx];
      const auto ink=creature_lab::rgb565(dim({255,45,57},glow));
      if(ink>px)px=ink;
    }
  }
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
    // La curva si calcola ogni tre punti e si interpola: lo scarto è di pochi centesimi di pixel.
    const float body=.09f+.12f*seed+.34f*(ripple*ripple);
    constexpr int stride=3;
    static_assert(steps%stride==0);
    float px=0,py=0,power=0;
    for(int j=0;j<=steps;j+=stride){
      const float x=longitude[j], arch=section[j];
      const float winding=base+twist*x+arch*(.65f+tension*.65f+ripple*.16f);
      const float depth=wave(winding), y=wave(winding+Tau*.25f);
      const float z=.38f*arch*depth;
      const float k=perspective(z);
      const float nx=centerX+k*radius*(x+.24f*arch*arch*depth);
      const float ny=centerY+k*radius*arch*y+arch*arch*ripple*(8+10*tension);
      const float next=intact*depthLight(z)*body;
      const int points=j?stride:1;
      for(int n=1;n<=points;++n){
        const float a=float(n)/points;
        const float qx=px+(nx-px)*a,qy=py+(ny-py)*a;
        silkPixel(out,qx,qy,power+(next-power)*a,ink);
        const float gap=(j-points+n)-glint*steps;
        const float sparkle=1-(gap<0?-gap:gap);
        if(sparkle>0)silkPixel(out,qx,qy,intact*.92f*sparkle,white);
      }
      px=nx;py=ny;power=next;
    }
  }
  const float glow=breaking?1-ease(age/.45f):1;
  for(int i=0;i<38;++i){
    const float phase=i*2.39996f+clock*(.21f+.18f*unit(i,2))+ripple*.17f;
    const float r=bubbleRadius*(.22f+.68f*unit(i,3));
    const float z=.50f*wave(phase+Tau/4)*wave(i+.13f*clock+Tau/4);
    const Point p=project({r*wave(phase),r*wave(phase+Tau/4)*wave(i+.13f*clock)},z);
    silkPixel(out,centerX+p.x,centerY+p.y,glow*depthLight(z)*(.55f+.4f*unit(i,5)),white);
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
    const float fall=bounded(released/(.66f+.56f*unit(i,2)));
    const float x=centerX+source.x+(floor.x-source.x)*ease(fall);
    const float y=centerY+source.y+(floor.y-source.y)*fall*fall;
    const float dim=1-ease((age-4.1f-unit(i,3)*.25f)/.55f);
    const int px=int(x+.5f),py=int(y+.5f);
    out[py*width+px]=creature_lab::rgb565({uint8_t((i%5?49:179)*dim),uint8_t(186*dim),uint8_t((i%5?179:88)*dim)});
  }
}

// Dita sullo schermo: riconosce i giri completi, in un verso o nell'altro.
// Somma quanto ruota la direzione del dito. Un'inversione di marcia azzera il conto,
// così strofinare avanti e indietro resta una carezza e non un cerchio.
struct CircleStroke {
  int anchorX=0,anchorY=0,turns=0,way=1;
  int minX=0,maxX=0,minY=0,maxY=0;
  float heading=0,turn=0,centerX=0,centerY=0,radius=0;
  bool moving=false,known=false;
  void box(int x,int y){minX=maxX=x;minY=maxY=y;}
  void begin(int x,int y){*this=CircleStroke{};anchorX=x;anchorY=y;box(x,y);}
  void measure(){
    centerX=(minX+maxX)*.5f;centerY=(minY+maxY)*.5f;radius=(maxX-minX+maxY-minY)*.25f;known=true;
  }
  // Vero quando si chiude un giro.
  bool follow(int x,int y){
    const int dx=x-anchorX,dy=y-anchorY;
    if(dx*dx+dy*dy<64)return false;
    anchorX=x;anchorY=y;
    if(x<minX)minX=x;if(x>maxX)maxX=x;
    if(y<minY)minY=y;if(y>maxY)maxY=y;
    const float to=fireflies::angleOf(dx,dy),d=fireflies::wrapAngle(to-heading);
    heading=to;
    if(!moving){moving=true;return false;}
    if(d>1.9f||d< -1.9f){turn=0;turns=0;known=false;box(x,y);return false;}
    turn+=d;
    const float amount=turn<0?-turn:turn;
    if(amount>2.1f){way=turn<0?-1:1;if(!turns)measure();}
    if(amount<.93f*fireflies::Tau)return false; // si chiude un attimo prima del giro intero
    measure();box(x,y);
    turn+=turn<0?fireflies::Tau:-fireflies::Tau;
    if(radius<9)return false;
    ++turns;
    return true;
  }
};

// Accelerometro. Nel gioco ogni piccola scossa batte il tempo. Fuori dal gioco conta solo
// una scossa davvero forte: tre picchi distinti in un secondo. Un urto solo, come quando
// la si appoggia sul tavolo, non basta.
struct ShakeDetector {
  static constexpr float beatStart=.24f, beatRelease=.12f, beatStrong=2.f; // g, solo in Gioco
  static constexpr float strongStart=3.f;                                 // g oltre la gravità
  static constexpr int strongPeaks=3;
  static constexpr uint32_t peakGapMs=80, windowMs=1000;
  enum Event { none, beat, peak, strong };
  bool pulse=false,struck=false;
  uint32_t started=0,ended=0,first=0,lastPeak=0;
  int peaks=0;
  // motion: scarto dalla gravità stimata. deviation: scarto del modulo da 1 g.
  Event update(uint32_t now,float motion,float deviation,bool playing){
    if(playing){
      peaks=0;
      if(!pulse&&(deviation>=beatStrong||(motion>=beatStart&&now-ended>=130))){
        pulse=true;struck=false;started=now;
      }
      if(!pulse)return none;
      Event result=none;
      if(!struck&&deviation>=beatStrong){struck=true;result=beat;}
      if(motion<beatRelease){
        if(!struck&&now-started<420)result=beat;
        pulse=false;ended=now;
      }
      return result;
    }
    pulse=false;ended=now;
    if(peaks&&now-first>windowMs)peaks=0;
    if(deviation<strongStart||(peaks&&now-lastPeak<peakGapMs))return none;
    if(!peaks++)first=now;
    lastPeak=now;
    if(peaks<strongPeaks)return peak;
    peaks=0;
    return strong;
  }
};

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
  float energy=100, food=creature_lab::birthFood, mood=90, social=65;
  float elasticity=.55f, speed=1, detail=.65f, tilt=0, tiltY=0;
  float facing=0; // 1 schermo verso l'alto, 0 in verticale, -1 verso il basso
  int form=0, pokes=0, rewardDots=0;
  int invitationColor=0,stormColor=0;
  static constexpr uint32_t awakeEnergyMs=60000, sleepEnergyMs=10000, moodPeriodMs=20000;
  uint32_t participatedAt=0, previousTap=0, panicAt=0;
  static constexpr uint32_t tapGapMs=800, panicMs=250;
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
  creature_lab::Rgb memoryInk(int i) const {return gamePalette[((i+lostDots-1)/5)%6];}
  // Pallini vinti e ancora colorati. Da malata si perdono prima loro, dal più vecchio,
  // e il cibo restituisce solo pallini bianchi. Persi tutti, si azzerano le vittorie.
  int lostDots=0;
  int coloredDots() const {return rewardDots-lostDots;}
  void loseColors(int points){
    if(points<=0||!rewardDots)return;
    const int left=food<=1?0:3*int(food)-1; // quelli che restano visibili, senza l'invito
    const int kept=coloredDots()-3*points;
    lostDots=rewardDots-int(clamp(kept,0,left));
    if(!coloredDots()){restoreWins(0);rhythm.stage=0;}
  }
  // Permutazione stabile dei 299 posti: riposo indipendente dall'ordine dei premi.
  float restAmount(int i) const {
    if(!i)return 0;
    const unsigned rank=((i-1)*113u+12u+(core.generation()%299u)*47u)%299u;
    return fireflies::ease(resting-int(rank/3));
  }
  void restoreWins(int wins){
    rewardDots=wins*5;lostDots=0;invitationColor=wins%6;
  }
  // Comando seriale "vittorie N". A 60 tutti i 300 pallini sono già colorati: oltre non cambia nulla.
  static constexpr int mostWins=60;
  // Da 0 a mostWins se il testo è un numero ammesso, altrimenti -1.
  static int parseWins(const char *text){
    int n=0;
    if(!text||!*text)return -1;
    for(;*text;++text){
      if(*text<'0'||*text>'9')return -1;
      n=n*10+(*text-'0');
      if(n>mostWins)return -1;
    }
    return n;
  }
  // Colorati che si vedono ora: con pochi pallini gli altri arrivano mangiando.
  int visibleColored() const {
    const int present=3*int(clamp(food,0,100))-1,won=coloredDots();
    return present<0?0:won<present?won:present;
  }
  fireflies::Point invitation() const {
    using namespace fireflies;
    const float t=flightClock;
    Point p={85*wave(.61f*t)+12*wave(1.13f*t),56*wave(.83f*t+.8f)};
    p.x+=7*cameraX;p.y+=5*cameraY;
    p=between(aloft(0,project(p,beaconZ())),sleepingPlace(0),ease((32-energy)/3.f));
    return between(p,{-52*cameraX,-32*cameraY},1-1/(1+1.55f*fearDistance*fearDistance));
  }
  float beaconZ() const {return -.26f+.94f*fireflies::wave(flightClock*1.15f);}
  bool onInvitation(int x,int y) const {
    const auto p=invitation();
    const float dx=x-centerX-p.x,dy=y-centerY-p.y;
    if(dx*dx+dy*dy<=26*26)return true;
    if(!freeFlight(creature_lab::State(drawnState))||!lastCount)return false;
    const int sx=x-lastHeads[0].x,sy=y-lastHeads[0].y;
    return sx*sx+sy*sy<=26*26;
  }
  float cameraX=0,cameraY=0,turnRate=0,cameraTurn=0;
  // Il peso dello sciame: la gravità lo spinge, una molla lo richiama, l'aria lo frena.
  // Supera di poco il punto d'arrivo e poi si ferma.
  float swayX=0,swayY=0,swayVX=0,swayVY=0;
  static constexpr float swayWidth=36, swayHeight=26, swaySpring=30, swayDamping=5;
  void swing(float seconds){
    const float toX=swayWidth*clamp(tilt,-1,1),toY=swayHeight*clamp(tiltY,-1,1);
    for(;seconds>0;seconds-=.01f){
      const float dt=seconds<.01f?seconds:.01f;
      swayVX+=(swaySpring*(toX-swayX)-swayDamping*swayVX)*dt;swayX+=swayVX*dt;
      swayVY+=(swaySpring*(toY-swayY)-swayDamping*swayVY)*dt;swayY+=swayVY*dt;
    }
  }
  // Ogni pallino sente il peso in modo un po' diverso e rimbalza piano sulle pareti.
  fireflies::Point aloft(int i,fireflies::Point p,float amount=1) const {
    const float weight=amount*(.6f+.8f*fireflies::unit(i,19));
    return {fireflies::softWall(p.x+swayX*weight,3-centerX,width-4-centerX),
            fireflies::softWall(p.y+swayY*weight,3-centerY,height-4-centerY)};
  }
  uint32_t energyClock=0;
  uint32_t foodClock=0, solitudeClock=0, boredomClock=0;
  uint32_t mealClock=0;
  float fearDistance=0, fearTarget=0;
  uint32_t stormIndex=0, lastMealAt=0;
  float flightClock=0;
  static bool freeFlight(creature_lab::State st){
    return st==creature_lab::State::Sveglio||st==creature_lab::State::Annoiato;
  }
  uint32_t collisionPauseMs=0, impactClock=0, fadeAt=0;
  bool localTest=false, fading=false;
  int fadingX=0,fadingY=0;
  // Da malata ogni tocco brucia: lo sciame diventa rosso per un istante.
  bool stung=false;
  uint32_t stungAt=0;
  float sting() const {return stung?1-fireflies::ease((float(now-stungAt)-110)/240):0;}
  bool eatingAtFinger=false;
  // Carezze. Lo sciame sveglio segue il cerchio del dito, la dormiente si ricarica prima.
  static constexpr uint32_t strokeMoodMs=2000;   // al massimo +1 di umore ogni 2 s
  static constexpr uint32_t sleepStrokeFactor=4; // nel sonno +1 energia ogni 2,5 s invece di 10
  static constexpr uint32_t strokeHoldMs=1200;   // il conforto dura ancora un poco dopo il gesto
  CircleStroke circle;
  bool strokeSeen=false,moodStroked=false,asleepTouch=false;
  uint32_t strokedAt=0,moodStrokeAt=0;
  motion::Flock flock; // lo stormo che insegue il dito
  motion::Pile pile;   // il mucchio che dorme
  uint32_t movedAt=0;
  bool soothing() const {return strokeSeen&&now-strokedAt<strokeHoldMs;}
  // ---- RISPOSTA ALLA CAREZZA: LE FUSA (scelta di Claudia) ----
  // Lo sciame respira ampio, onde lo attraversano e i pallini si tingono d'ambra e rosa.
  // Valori da regolare: prima riga da sveglia, seconda nel sonno. Il suono è in swarm_audio.h.
  struct PurrSettings {
    float breath;     // quanto cambia la misura fra gonfio e stretto (.32 = 32%)
    float dome;       // quanto si solleva il mucchio che dorme, in pixel
    float swell;      // ampiezza delle onde, in pixel
    float buzz;       // ampiezza della vibrazione, in pixel
    float waveHz;     // onde al secondo
    float buzzHz;     // vibrazioni al secondo
    float waveLength; // distanza fra due onde, in pixel
    float warmth;     // quanto si colora la cresta (1 = del tutto)
    float light;      // quanta luce porta la cresta
  };
  static constexpr PurrSettings purrAwake {.32f, 0,4.0f,1.0f,.80f,3.6f, 92,.92f,.65f};
  static constexpr PurrSettings purrAsleep{.24f,20,3.0f, .5f,.40f,1.8f,120,.75f,.70f};
  static constexpr creature_lab::Rgb purrAmber{255,166,62},purrPink{255,118,176};
  static constexpr float purrInMs=240, purrOutMs=700;
  static constexpr uint32_t purrHoldMs=1200, purrSleepHoldMs=1800; // dopo l'ultimo movimento del dito
  float purr=0,purrWave=0,purrBuzz=0,purrBreath=0;
  float purrX=centerX,purrY=centerY,purrReach=100; // centro e raggio, calcolati a ogni fotogramma
  bool purrOn=false,purrSoft=false,purrShown=false;
  int purrAsked=-1,purrAskedSoft=-1;
  uint32_t purrShowUntil=0;
  unsigned purrs=0;
  const PurrSettings& purring() const {return purrSoft?purrAsleep:purrAwake;}
  bool purrAllowed(creature_lab::State s) const {
    return (freeFlight(s)&&!(finishingCalm&&now-transitionAt<4000))||s==creature_lab::State::Dorme;
  }
  // Le mostra senza carezza: non tocca umore, energia né sonno.
  // kind: -1 secondo i pallini, 0 di respiro, 1 a granelli. soft: -1 secondo lo stato, 1 come nel sonno.
  bool showPurr(uint32_t ms=6000,int kind=-1,int soft=-1){
    if(!purrAllowed(core.state()))return false;
    if(purrOn){purrOn=false;audio.stopPurr(true);audio.purrGain=0;}
    purrShown=true;purrShowUntil=now+ms;purrAsked=kind;purrAskedSoft=soft;return true;
  }
  void hidePurr(){purrShown=false;}
  void updatePurr(uint32_t dt,creature_lab::State state){
    if(purrShown&&int32_t(now-purrShowUntil)>=0)purrShown=false;
    const bool asleep=state==creature_lab::State::Dorme;
    const bool stroked=strokeSeen&&now-strokedAt<(asleep?purrSleepHoldMs:purrHoldMs);
    const bool on=purrAllowed(state)&&(stroked||purrShown);
    if(on&&!purrOn){
      purrOn=true;++purrs;
      if(!audio.purring())purrSoft=purrShown&&purrAskedSoft>=0?purrAskedSoft:asleep;
      if(purr<.05f)purrBreath=purrWave=0;
      const int kind=purrShown&&purrAsked>=0?purrAsked:3*int(food)<SwarmAudio::purrFew?SwarmAudio::purrGrains:SwarmAudio::purrBreathing;
      audio.startPurr(kind,purrSoft,purrBreath,draw32());
    }else if(!on&&purrOn){purrOn=false;audio.stopPurr();}
    if(!purrAllowed(state)&&audio.purring())audio.stopPurr(true);
    purr+=((on?1.f:0.f)-purr)*smoothing(dt,on?purrInMs:purrOutMs*(purrSoft?1.7f:1));
    if(!on&&purr<.004f)purr=0;
    const auto &k=purring();
    const auto turn=[dt](float &v,float hz){v+=hz*dt*.001f;v-=int(v);};
    turn(purrWave,k.waveHz);turn(purrBuzz,k.buzzHz);turn(purrBreath,1/SwarmAudio::purrCycle(purrSoft));
    audio.purrClock=purrBreath;
  }
  // Da -1 (stretto) a 1 (gonfio): si gonfia inspirando, si stringe espirando, come il suono.
  float purrSwell() const {
    return 2*fireflies::ease(purrBreath<.42f?purrBreath/.42f:(1-purrBreath)/.58f)-1;
  }
  struct Warm {float mix=0,pink=0;};
  struct {float amount=0,each=0,tremble=0,swell=0,reach=0;} purrNow; // uguale per tutti: una volta per immagine
  // Sposta e illumina un pallino già in posizione.
  Warm applyPurr(float &px,float &py,float &strength,float &gain) const {
    using namespace fireflies;
    const auto &k=purring();
    const float amount=purrNow.amount;
    const bool asleep=core.state()==creature_lab::State::Dorme;
    const float dx=px-purrX,dy=py-purrY,distance=creature_lab::detail::root(dx*dx+dy*dy);
    // In volo l'onda parte dal centro; nello stormo e nel mucchio lo percorre per il lungo.
    const float across=.8f*dx+.6f*dy, along=asleep?dx:distance+(across-distance)*flock.amount;
    const float each=purrNow.each;
    const float turn=along*each-purrWave+9; // sempre positivo
    const float crest=wave(Tau*(turn-int(turn))),up=.5f+.5f*crest;
    const float tremble=purrNow.tremble;
    const float reach=distance>1?creature_lab::detail::inverse(distance):0;
    const float size=.5f*k.breath*(purrNow.swell-.15f)*(1-.4f*flock.amount);
    if(asleep){
      // Il mucchio si solleva come un fianco che respira, contro la gravità.
      const float u=bounded(1-distance*distance*purrNow.reach);
      const float lift=k.dome*u*(.5f+.5f*purrNow.swell)+k.swell*up+tremble;
      const float gx=clamp(tilt,-1,1),gy=1-(gx<0?-gx:gx);
      px+=amount*(size*dx*gy-lift*gx);py+=amount*(size*dy*(1-gy)-lift*gy);
    }else{
      px+=amount*(size*dx+k.swell*crest*dx*reach-tremble*dy*reach);
      py+=amount*(size*dy+k.swell*crest*dy*reach+tremble*dx*reach);
    }
    gain=amount*k.light*(.25f+up*up);strength=clamp(strength+gain,0,1);
    const float tint=.5f+.5f*wave(Tau*(turn-int(turn))*.5f+1.3f*along*each);
    return {amount*k.warmth*(.45f+.55f*up*up),tint};
  }
  // Pezzi rari del disegno, tenuti fuori dal ciclo dei punti: così il ciclo resta nella
  // memoria veloce del CoreS3. Dentro al ciclo lo rallentavano anche quando non servivano.
  CREATURE_APART void joinFlock(int i,int tail,float &px,float &py,float &z,float clock) const {
    using namespace fireflies;
    auto &swarm=motion::pool();
    const auto &bird=swarm.birds[i];
    if(bird.weight>0){
      const float w=ease(bird.weight);
      px+=(bird.x-px)*w;py+=(bird.y-py)*w;z+=(.1f+.45f*wave(i*2.4f+clock)-z)*w*.7f;
    }
    if(!tail)swarm.shown[i]={px,py};
  }
  CREATURE_APART void purrPoint(int i,int tail,float &px,float &py,float &strength,bool sleeping,Warm &warm) const {
    // La scia cambia poco da un punto all'altro: l'onda si calcola una volta ogni quattro.
    auto *kept=i<motion::most?&motion::pool().ripples[i]:nullptr;
    if(kept&&tail%4&&tail<19){
      px+=kept->x*.125f;py+=kept->y*.125f;strength=clamp(strength+kept->light*(1/255.f),0,1);
      warm={kept->mix*(1/255.f),kept->pink*(1/255.f)};
      return;
    }
    const float x0=px,y0=py,light0=strength;
    float gain=0;
    warm=applyPurr(px,py,strength,gain);
    const float flying=sleeping?1:1-restAmount(i); // da svegli chi è a terra non partecipa
    if(flying<1){
      px=x0+(px-x0)*flying;py=y0+(py-y0)*flying;strength=light0+(strength-light0)*flying;gain*=flying;warm.mix*=flying;
    }
    if(tail&&kept)*kept={int8_t(clamp(8*(px-x0),-127,127)),int8_t(clamp(8*(py-y0),-127,127)),
      uint8_t(255*clamp(gain,0,1)),uint8_t(255*warm.mix),uint8_t(255*warm.pink)};
  }
  // I pallini vinti si tingono meno: il loro colore si riconosce anche durante le fusa.
  CREATURE_APART static creature_lab::Rgb warmInk(creature_lab::Rgb color,const Warm &warm,bool won){
    const float m=warm.mix*(won?.5f:1);
    const creature_lab::Rgb tint={255,uint8_t(purrAmber.g+(purrPink.g-purrAmber.g)*warm.pink),uint8_t(purrAmber.b+(purrPink.b-purrAmber.b)*warm.pink)};
    return {uint8_t(color.r+(tint.r-color.r)*m),uint8_t(color.g+(tint.g-color.g)*m),uint8_t(color.b+(tint.b-color.b)*m)};
  }
  // Luce di chi è caduto in fondo, e di chi si sveglia laggiù e torna.
  CREATURE_APART float veilOf(int i,bool sleeping,float waking) const {
    using namespace fireflies;
    if(sleeping)return sight(i);
    float veil=waking<1.6f?1-(1-motion::pool().veil[i]/255.f)*(1-ease(waking/1.6f)):1;
    const float tired=resting>.05f?restAmount(i):0;
    if(tired>0)veil*=1-tired*(1-sight(i));
    return veil;
  }
  // Centro e raggio di ciò che fa le fusa.
  void placePurr(int count){
    if(core.state()==creature_lab::State::Dorme){
      float x=0,y=0,far=0;
      for(int i=1;i<count;++i){const auto p=sleepingPlace(i);x+=p.x;y+=p.y;}
      if(count>1){x/=count-1;y/=count-1;}
      for(int i=1;i<count;++i){const auto p=sleepingPlace(i);const float d=(p.x-x)*(p.x-x)+(p.y-y)*(p.y-y);if(d>far)far=d;}
      purrX=centerX+x;purrY=centerY+y;purrReach=__builtin_sqrtf(far)+8;
    }else{
      purrX=centerX+swayX+(flock.centerX-centerX-swayX)*flock.amount;
      purrY=centerY+swayY+(flock.centerY-centerY-swayY)*flock.amount;
    }
    const auto &k=purring();
    purrNow={fireflies::ease(purr),1/k.waveLength,k.buzz*creature_lab::detail::wave(creature_lab::detail::Tau*purrBuzz),
      purrSwell(),purrReach>0?1/(purrReach*purrReach):0};
  }
  // ---- fine della risposta visiva ----
  // Il pallino appena nato dal cibo salta ad arco dal bordo del pasto e ci ricade,
  // come un anello di corona solare. Tre pallini per punto, partenze sfalsate.
  static constexpr uint32_t hopMs=800,hopDelayMs=70;
  float hopPhase(int fromLast) const {
    if(!lastMealAt)return -1;
    const uint32_t age=now-lastMealAt,start=hopDelayMs*fromLast;
    return age<start||age>=start+hopMs?-1:float(age-start)/hopMs;
  }
  // Angolo e distanza dal dito lungo il salto. A u=1 coincide con il posto a tavola.
  static void hop(float u,float &angle,float &distance){
    using namespace fireflies;
    angle-=1.25f*(1-u);distance+=38*wave(Tau*.5f*u);
  }
  // Paesaggio sonoro: un solo timer casuale per tutti i suoni, mai sopra un altro suono.
  static constexpr uint32_t ambientMinMs=60000, ambientMaxMs=180000, ambientCalmMs=3000;
  uint32_t chance=2463534242u,ambientAt=0;
  bool ambientPlanned=false;
  uint32_t draw32(){chance^=chance<<13;chance^=chance>>17;chance^=chance<<5;return chance;}
  void planAmbient(){ambientPlanned=true;ambientAt=now+ambientMinMs+draw32()%(ambientMaxMs-ambientMinMs+1);}
  // Perché un suono già pronto sta aspettando. Il timer non si azzera mai con stati e tocchi.
  enum Wait { counting, wrongState, silent, otherSound, touching, settling };
  Wait ambientWait=counting;
  bool audible=true;      // falso con volume a zero o altoparlante spento: il suono aspetta
  unsigned ambientCuts=0; // interrotti da un gesto prima di farsi sentire: ripartono presto
  void updateAmbient(creature_lab::State state){
    if(!ambientPlanned)planAmbient();
    const bool covered=audio.busy()||purrOn||audio.purring();
    if(audio.ambientLeft&&!audio.ambientQuiet&&(covered||!ambientAllowed(state))){
      if(audio.ambientRest()>.4f){++ambientCuts;ambientAt=now+20000+draw32()%20001;}
      audio.yieldAmbient();
    }
    ambientWait=int32_t(now-ambientAt)<0?counting:!ambientAllowed(state)?wrongState:!audible?silent:
      covered||audio.ambientLeft?otherSound:holding?touching:now-transitionAt<ambientCalmMs?settling:counting;
    if(int32_t(now-ambientAt)>=0&&ambientWait==counting)playAmbient();
  }
  static bool ambientAllowed(creature_lab::State s){
    using creature_lab::State;
    return s==State::Sveglio||s==State::Annoiato||s==State::Dorme||s==State::Malato;
  }
  // kind<0: ne sceglie uno a caso. Falso se adesso non può suonare.
  bool playAmbient(int kind=-1){
    if(!ambientAllowed(core.state())||audio.busy()||audio.purring()||purrOn||audio.ambientLeft)return false;
    if(kind<0)kind=(draw32()>>8)%SwarmAudio::ambientKinds;
    audio.startAmbient(kind,draw32());planAmbient();
    return true;
  }
  enum Cause { initial, metabolism, beat, victory, activity, sleep, fear, illness, stroke, speech, solitude, boredom, meeting, manual, fingerMeal };
  Cause needCause[4]={initial,initial,initial,initial};
  int needDelta[4]={};
  void changeNeed(int id,float &value,int amount,Cause cause){
    const float next=clamp(value+amount,0,100);
    if(next==value)return;
    needDelta[id]=int(next-value);
    needCause[id]=cause;
    value=next;
  }
  // Vincere stanca, ma non porta da solo a Malato (cibo <=10) o Dorme (energia <30).
  // Il margine di 5 copre anche i consumi ordinari durante Storm.
  static constexpr int victoryFoodFloor=25, victoryEnergyFloor=35;
  static int victoryCost(float value,int cost,int floor){
    const int available=int(value)-floor;
    return available<0?0:available<cost?available:cost;
  }
  static int ticks(uint32_t &clock,uint32_t dt,uint32_t period){
    const uint64_t total=uint64_t(clock)+dt;
    clock=total%period;
    return total/period;
  }
  // Per le prove tocca solo le soglie necessarie allo stato richiesto.
  void forceState(creature_lab::State state){
    using creature_lab::State;
    if(state==State::Malato)changeNeed(0,food,creature_lab::sickFood-int(food),manual);
    else if(state!=State::Morto&&state!=State::Nessuno&&state!=State::Nascita&&food<=creature_lab::sickFood)
      changeNeed(0,food,creature_lab::sickFood+1-int(food),manual);
    if(state==State::Annoiato)changeNeed(2,mood,12-int(mood),manual);
    if(state==State::Sveglio&&mood<20)changeNeed(2,mood,20-int(mood),manual);
    if((freeFlight(state)||state==State::GiocoFisico)&&energy<30)earlyWake=true;
    input.statoForzato=state;input.forzaStato=true;
  }
  bool hasHatched() const {
    using creature_lab::State;
    return core.state()!=State::Nessuno&&core.state()!=State::Nascita&&core.state()!=State::Morto;
  }
  bool earlyWake=false;
  float resting=0;
  uint32_t sleepSeed=0,fearAt=0,calmAt=0;
  int calmStep=0;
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
  inline static PixelPoint lastHeads[300]{}, entryHeads[300]{};
  mutable uint32_t entryStart=0;
  mutable int drawnState=-1, drawnBefore=-1, lastCount=0, entryCount=0;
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
    const uint32_t luck=chance;
    *this=Creature{};
    blow.settings=settings;
    rhythm.settings=rhythmSettings;
    rhythm.muted=soundMuted;chance=luck;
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
  int lastGesture=-1, dragDistance=0;
  bool strokeQueued=false;
  bool touchBeganAwake=false, fearTouch=false, holding=false, unisonTouch=false;
  int fingerX=centerX,fingerY=centerY, pathLength=0;
  uint32_t holdStart=0;
  float curiosity=0;
  // Dove dorme ogni pallino: lo decide la fisica del mucchio.
  float floorZ(int i) const {
    if(!pile.ready){motion::Grain g;motion::Pile::lay(g,i,sleepSeed);return motion::Pile::depth(g.z);}
    return motion::Pile::depth(motion::pool().grains[i].z);
  }
  fireflies::Point vanishing() const {return {-52*cameraX+30*cameraTurn,-32*cameraY};} // come la griglia
  fireflies::Point sleepingPlace(int i) const {
    motion::Grain g;
    if(pile.ready)g=motion::pool().grains[i];else motion::Pile::lay(g,i,sleepSeed);
    const float k=fireflies::perspective(motion::Pile::depth(g.z));
    const auto v=vanishing();
    return {v.x+(g.x-v.x)*k,v.y+(g.y-v.y)*k};
  }
  // Fa avanzare mucchio e stormo. Fuori da update(): non trattiene l'audio.
  bool dropAsleep=false,wasAsleep=false;
  float sight(int i) const {return pile.ready?motion::Pile::sight(motion::pool().grains[i].z):1;}
  uint32_t ghostUntil=0;
  // Chi segue il dito e mangia. Dorme non c'è: nel sonno i pallini obbediscono solo alla gravità
  // (Claudia: "i pallini che dormono non seguono il dito e non mangiano"). Unico punto della regola.
  static bool followsFinger(creature_lab::State s){return freeFlight(s)||s==creature_lab::State::Malato;}
  // Il pallino i lascia il volo: parte da dove si vede, con la sua velocità. Poi decide la gravità.
  void letFall(int i){
    auto &g=motion::pool().grains[i];
    const auto v=vanishing();const auto &head=lastHeads[i];
    const float k=1/fireflies::perspective(motion::Pile::depth(g.z)),r=motion::Pile::radius(i);
    g.x=clamp(v.x+(head.x-centerX-v.x)*k,r-motion::Pile::wall,motion::Pile::wall-r);
    g.y=clamp(v.y+(head.y-centerY-v.y)*k,r-motion::Pile::floor,motion::Pile::floor-r);
    g.vx=clamp(1.5f*head.vx,-90,90);g.vy=clamp(1.5f*head.vy,-90,90);g.vz=0;
  }
  // Da sveglia. Chi è stanco (restAmount > 0) cade una volta sola e resta al mucchio: carezza,
  // stormo, fusa, dito e cibo non lo toccano. Si rialza solo quando l'energia risale.
  // Spaventato, Malato, Unisono e nascita usano tutto lo sciame: all'uscita gli stanchi ricadono.
  void settleTired(creature_lab::State state,int count){
    using creature_lab::State;
    auto &p=motion::pool();
    const bool gathered=state==State::Spaventato||state==State::Malato||state==State::Unisono||state==State::Nascita||state==State::Nessuno||state==State::Morto;
    for(int i=0;i<motion::most;++i){
      const bool tired=!gathered&&i<count&&restAmount(i)>0;
      if(tired&&!p.down[i]){
        const bool fed=lastMealAt&&now-lastMealAt<400&&i>=count-3; // appena nato dal cibo: cade da lì
        if(fed)lastHeads[i]={int16_t(fingerX),int16_t(fingerY),0,0};
        motion::Pile::lay(p.grains[i],i,sleepSeed);
        if(state!=State::Storm&&(fed||i<lastCount)){letFall(i);pile.disturb();}
      }
      p.down[i]=tired;
    }
  }
  CREATURE_APART void moveSwarm(){
    using creature_lab::State;
    const auto state=core.state();
    const float seconds=movedAt?clamp((now-movedAt)*.001f,0,.1f):0;
    auto &p=motion::pool();
    if(!movedAt)for(auto &b:p.birds)b.weight=0;
    movedAt=now;
    const int count=3*int(clamp(food,0,100));
    const bool lying=state==State::Dorme||resting>.05f;
    if(!lying)pile.ready=false;
    else{
      const bool first=!pile.ready;
      if(first){
        for(int i=0;i<motion::most;++i){motion::Pile::lay(p.grains[i],i,sleepSeed);p.down[i]=0;}
        pile=motion::Pile{};pile.ready=true;
        if(!dropAsleep)pile.age=9; // già a terra
      }
      if(state==State::Dorme){
        // Chi era in volo cade da dove si vede, con la sua velocità, e rimbalza.
        for(int i=0;i<motion::most;++i){
          if(dropAsleep&&!p.down[i]&&i<lastCount)letFall(i);
          p.down[i]=1;
        }
        if(dropAsleep){pile.age=0;pile.disturb();}
      }else settleTired(state,count);
      pile.step(tilt,tiltY,state==State::Dorme?facing:0,purrOn||state!=State::Dorme,seconds,count>1?count:1);
    }
    // Chi si sveglia in fondo riprende luce mentre torna.
    if(state!=State::Dorme&&wasAsleep)
      for(int i=0;i<motion::most;++i)p.veil[i]=uint8_t(255*motion::Pile::sight(p.grains[i].z));
    wasAsleep=state==State::Dorme;
    dropAsleep=false;
    // Lo stormo riguarda le carezze: in volo libero, non nel gioco.
    bool follow=holding&&flock.length>2&&followsFinger(state)&&freeFlight(state)&&strokeSeen&&now-strokedAt<900;
    float leadX=fingerX,leadY=fingerY;
    if(!holding&&int32_t(ghostUntil-now)>0&&ghostUntil){ // dito finto per le prove
      const float a=now*.0011f;follow=freeFlight(state);
      leadX=160+105*creature_lab::detail::wave(a*1.7f);leadY=120+70*creature_lab::detail::wave(a*2.9f+1);
      if(follow)flock.mark(int(leadX),int(leadY),now);
    }else ghostUntil=0;
    if(!freeFlight(state)){flock.on=false;flock.amount=0;for(auto &b:p.birds)b.weight=0;}
    else flock.step(now,seconds,follow,leadX,leadY,count<lastCount?count:lastCount,[this](int i){return restAmount(i);});
    if(purr>0)placePurr(count);
  }
  // Unico punto d'ingresso dell'orologio comune, usato da firmware e preview.
  void followSession(bool active,uint32_t elapsed=0,uint32_t duration=0,int bpm=90){
    input.radioUnisono=active;
    input.tempoSessioneMs=active?elapsed:0;
    input.incontroMs=active?duration:creature_lab::Input::durataIncontroLocale;
    input.bpm=bpm;
    if(active)localTest=false;
  }
  // Uscita personale: dito fermo per 2 s, appoggiato quando l'Unisono era già iniziato.
  // Il dito che ha appena raccolto lo Storm o che nutre lo sciame non deve far uscire.
  static constexpr uint32_t leaveMs=2000;
  bool wantsToLeave() const {
    return unisonTouch&&holding&&input.radioUnisono&&core.state()==creature_lab::State::Unisono&&
           dragDistance<15&&now-holdStart>=leaveMs;
  }
  static constexpr uint32_t gatherMs=2500,answerMs=5000;
  bool stormTouch=false,stormPending=false,stormSent=false;
  uint32_t stormAskedAt=0;
  int gatherX=centerX,gatherY=centerY;
  float gatherAmount=0;
  void beginTouch(int x,int y){
    mealClock=0;holding=true;holdStart=now;fingerX=x;fingerY=y;pathLength=0;
    fearTouch=core.state()==creature_lab::State::Spaventato;
    unisonTouch=core.state()==creature_lab::State::Unisono;
    if(core.state()==creature_lab::State::Malato){stung=true;stungAt=now;}
    contactX=x;contactY=y;dragDistance=0;trailLength=0;rememberStroke(x,y);
    circle.begin(x,y);flock.clear();flock.mark(x,y,now);chance^=now+1;if(!chance)chance=1;
    touchBeganAwake=freeFlight(core.state());
    asleepTouch=core.state()==creature_lab::State::Dorme;
    if(touchBeganAwake){
      if(onInvitation(x,y)&&energy>input.sogliaEnergiaGioco){
        touchBeganAwake=false;gesture(play);
      }
    }
    else if(core.state()==creature_lab::State::Storm){
      stormTouch=!stormPending;stormSent=stormPending;
      if(stormTouch){gatherX=x;gatherY=y;}
    }else if(!fearTouch&&!unisonTouch&&!asleepTouch)gesture(contact); // nel sonno decide il rilascio
  }
  void moveTouch(int x,int y){
    int dx=x-contactX,dy=y-contactY;
    int distance=(dx<0?-dx:dx)+(dy<0?-dy:dy);
    const auto &last=trail[(trailCursor+19)%20];
    if((x-last.x)*(x-last.x)+(y-last.y)*(y-last.y)>=9){
      pathLength+=(x>last.x?x-last.x:last.x-x)+(y>last.y?y-last.y:last.y-y);
      rememberStroke(x,y);
      const auto st=core.state();
      if(freeFlight(st)||st==creature_lab::State::Dorme){
        if(pathLength>=24&&distance>=10){strokedAt=now;strokeSeen=true;}
        if(circle.follow(x,y))strokeQueued=true;
      }
    }
    fingerX=x;fingerY=y;flock.mark(x,y,now);
    if(distance>dragDistance)dragDistance=distance;
  }
  void endTouch(uint32_t duration){
    holding=false;
    if(stormTouch){
      if(core.state()==creature_lab::State::Storm&&!stormSent&&duration<450&&dragDistance<15)gesture(contact);
      stormTouch=false;return;
    }
    if(unisonTouch){
      // Il muto scatta al rilascio, così la pressione lunga può uscire senza cambiarlo.
      unisonTouch=false;
      if(core.state()==creature_lab::State::Unisono&&duration<450&&dragDistance<15){gesture(contact);return;}
    }
    if(dragDistance>40||(pathLength>=48&&dragDistance>=10)){
      if(duration>=270){
        gesture(caress);
      }
    }else if(asleepTouch){
      if(dragDistance<15&&core.state()==creature_lab::State::Dorme)gesture(contact); // un tocco la sveglia
    }else if(fearTouch&&duration<450&&core.state()==creature_lab::State::Spaventato)gesture(contact);
    else if(touchBeganAwake&&freeFlight(core.state()))
      {if(duration<450)gesture(contact);}
    touchBeganAwake=false;
  }
  void gesture(int event){
    lastGesture=event;
    switch(event){
      case caress: input.carezza=true;strokedAt=now;strokeSeen=true; accent=caress;touchQueued=true;break;
      case shake:
        if(core.state()==creature_lab::State::GiocoFisico)lightQueued=true;
        else input.scossaForte=true;
        break;
      case feed: break;
      case cover: input.coperto=true;break;
      case voice: accent=voice;touchQueued=true;break;
      case uncover:
        input.coperto=false;input.wake=true;

        break;
      case play: input.gioco=true;break;
      case invite: break; // gli inviti arrivano dalla radio, non da un gesto
      case lightShake: lightQueued=true;break;
      case contact:
        contactQueued=true;
        if(core.state()==creature_lab::State::Dorme)input.wake=true;
        if(freeFlight(core.state())){
          pokes=now-previousTap<=tapGapMs?pokes+1:1;
          previousTap=now;
          if(pokes>=3)input.scossaForte=true;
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
    const bool wasLocal=localTest;
    input.shaken=input.scossaForte;
    swing(clamp(dt*.001f,0,.1f));
    cameraX+=(clamp(tilt,-1,1)-cameraX)*smoothing(dt,155);
    cameraY+=(clamp(tiltY,-1,1)-cameraY)*smoothing(dt,155);
    // Rotazione attorno alla normale del display. Rientro elastico senza deriva.
    cameraTurn+=(turnRate-cameraTurn)*smoothing(dt,140);
    audio.motion(tilt,tiltY,previous==State::Unisono&&input.shaken);
    if(holding&&!input.premuto&&now-holdStart>0)holding=false;
    if(stormPending&&now-stormAskedAt>=answerMs)stormPending=false;
    const bool gathering=previous==State::Storm&&stormTouch&&holding&&dragDistance<24&&
                         !stormSent&&!core.incontroRestante(now,input.cooldownIncontroMs);
    if(gathering){
      gatherX=fingerX;gatherY=fingerY;
      if(now-holdStart>=gatherMs){stormPending=stormSent=true;stormAskedAt=now;}
    }
    input.richiamoStorm=stormPending;
    // Lascia al gruppo il tempo di staccarsi dal dito anche a Storm già scaduto.
    input.trattieniStorm=stormPending||gathering||(previous==State::Storm&&gatherAmount>.035f);
    const float pull=stormPending?1:gathering?clamp(float(now-holdStart)/gatherMs,0,1):0;
    gatherAmount+=(pull-gatherAmount)*smoothing(dt,140);
    audio.gather=gatherAmount;
    const bool exploring=holding&&followsFinger(previous)&&(touchBeganAwake||previous==State::Malato)&&dragDistance<15&&food<100; // sazia: non mangia
    curiosity+=((exploring?clamp((now-holdStart)/850.f,0,1):0)-curiosity)*smoothing(dt,exploring?80:360);
    updatePurr(dt,previous);
    if(pokes&&now-previousTap>tapGapMs)pokes=0;
    if(panic&&previous==State::GiocoFisico&&now-panicAt>=panicMs)input.scossaForte=true;
    if(input.scossaForte&&previous!=State::Unisono){shakeAt=now;shakeActive=true;rhythm.stop();}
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

    const uint32_t held=now-holdStart;
    const uint32_t eating=exploring?(held<dt?held:dt):0;
    eatingAtFinger=exploring&&held>=300;
    const int meals=exploring?ticks(mealClock,eating,1000):0;
    if(!exploring)mealClock=0;
    input.mangia=eatingAtFinger;
    input.pastoCompleto=meals>0;
    // In Unisono i bisogni sono sospesi.
    if(hasHatched()&&previous!=State::Unisono&&!input.radioUnisono){
      if(previous!=State::Dorme){
        if(previous!=State::Malato||food>1){
          const int before=int(food);
          changeNeed(0,food,-ticks(foodClock,dt-eating,60000),metabolism);
          if(previous==State::Malato)loseColors(before-int(food));
        }
        if((strokeQueued||input.carezza)&&freeFlight(previous)&&(!moodStroked||now-moodStrokeAt>=strokeMoodMs)){
          moodStroked=true;moodStrokeAt=now;changeNeed(2,mood,1,stroke);
        }
        if(previous!=State::GiocoFisico&&previous!=State::Storm)
          changeNeed(2,mood,-ticks(boredomClock,dt,moodPeriodMs),boredom);
      }
      changeNeed(3,social,-ticks(solitudeClock,dt,345600000u),solitude);
    }
    strokeQueued=false;
    const float pace=mood<20?.12f*mood/20:.12f+.88f*fireflies::ease((mood-20)/30);
    flightClock+=dt*.001f*(freeFlight(previous)?pace:1);
    const bool active=previous==State::Sveglio||previous==State::Annoiato||
                      previous==State::GiocoFisico||previous==State::Storm;
    if(active||previous==State::Dorme){
      energyClock+=previous==State::Dorme&&soothing()?dt*sleepStrokeFactor:dt;
      const uint32_t ticks=energyClock/(previous==State::Dorme?sleepEnergyMs:awakeEnergyMs);
      energyClock%=previous==State::Dorme?sleepEnergyMs:awakeEnergyMs;
      if(ticks){
        changeNeed(1,energy,previous==State::Dorme?int(ticks):-int(ticks),previous==State::Dorme?sleep:activity);
        if(energy>=30)earlyWake=false;
      }
    }
    if(previous==State::Malato){
      // Il pasto sospende il movimento, non il limite di un'ora.
      const uint32_t age=core.frame(now,int(food)).elapsedMs;
      if(exploring)collisionPauseMs+=eating;
      const uint32_t motion=age>collisionPauseMs?age-collisionPauseMs:0;
      const unsigned strikes=(motion+2000)/4000;
      if(strikes>(impactClock+2000)/4000&&!exploring){
        audio.impact(strikes%2==1);
        if(food>1){
          const int last=coloredDots()?1:3*int(food)-1;
          const auto hit=fireflies::collision((strikes*4-2)*1.f);
          float z;
          const auto pt=fireflies::ailingFlock(last,strikes*4-2,hit,z);
          fadingX=int(clamp(centerX+pt.x*fireflies::perspective(z),4,width-5));
          fadingY=int(clamp(centerY+pt.y*fireflies::perspective(z),4,height-5));
          fadeAt=now;fading=true;
          const int before=int(food);
          changeNeed(0,food,-int(clamp(strikes-(impactClock+2000)/4000,1,food-1)),illness);
          loseColors(before-int(food));
        }
      }
      impactClock=motion;
    }
    audio.chewing=eatingAtFinger;
    if(meals&&food<100){
      changeNeed(0,food,meals,fingerMeal);
      lastMealAt=now;
      audio.newDot(int(food));
    }
    input.tired=energy<30&&!earlyWake;
    resting+=(100-energy-resting)*smoothing(dt,230);
    input.energia=int(clamp(energy,0,100)+.5f);
    input.umore=int(clamp(mood,0,100)+.5f);

    if(previous==State::Spaventato){
      if(input.scossaForte||tapSound)fearTarget=clamp(fearTarget+.19f,0,1);
      if(input.carezza)fearTarget=clamp(fearTarget-1.f/3,0,1);
    }
    if(hasHatched()&&food<1)changeNeed(0,food,1,illness);
    input.nutrimento=int(food);
    const bool calming=previous==State::Spaventato&&input.carezza;
    if(calming){
      calmStep=core.soothed()+1;calmAt=now;
      fearTarget=(3-calmStep)/3.f;
    }
    const bool forced=input.forzaStato;
    input.provaLocale=localTest;
    const auto effects=core.update(now,input);
    input.carezza=input.gioco=input.scossaForte=input.forzaStato=false;
    const auto state=core.state();
    if(previous==State::Malato&&state==State::Sveglio&&input.pastoCompleto){
      touchBeganAwake=holding;
      foodClock=0;
    }
    if(!forced&&previous==State::GiocoFisico&&state==State::Storm){
      stormColor=invitationColor;
      invitationColor=(invitationColor+1)%6;
      rewardDots+=5;
      changeNeed(1,energy,-victoryCost(energy,20,victoryEnergyFloor),victory);
      changeNeed(2,mood,10,victory);
      changeNeed(0,food,-victoryCost(food,10,victoryFoodFloor),victory);

    }

    if(state==State::Storm&&previous!=state&&previous!=State::Unisono)++stormIndex;
    // Al ritorno dall'Unisono la malattia riprende dal punto in cui si era fermata.
    if(state==State::Malato&&(forced||(previous!=state&&previous!=State::Unisono))){
      collisionPauseMs=impactClock=0;fading=false;
    }
    if(fading&&now-fadeAt>=680)fading=false;
    if(stung&&(state!=State::Malato||now-stungAt>=350))stung=false;
    if(state!=State::Unisono)localTest=false;
    if(state!=State::Spaventato)fearTarget=0;
    else if(previous!=state)fearTarget=1-core.soothed()/float(creature_lab::Core::calmGroups);
    if(freeFlight(state)&&previous==state){
      if(pokes)fearTarget=(pokes==1?.22f:.46f)*(1-fireflies::ease((float(now-previousTap)-150)/600));
      if(holding&&touchBeganAwake&&now-holdStart<180&&fearTarget<.18f)fearTarget=.18f;
    }
    fearDistance+=(fearTarget-fearDistance)*smoothing(dt,fearTarget>fearDistance?100:255);
    if(!forced&&state==State::Unisono&&previous!=state){changeNeed(3,social,8,meeting);}
    if(state!=previous){
      if(state==State::Dorme){if(resting<.1f)sleepSeed=now;dropAsleep=true;energyClock=0;}
      if(previous==State::Dorme){earlyWake=energy<30;energyClock=0;}
    }
    input.wake=false;
    if(state!=previous){
      if(state==State::Spaventato){fearAt=now;calmStep=core.soothed();}
      newlyBorn=previous==State::Nascita&&state==State::Sveglio;
      finishingCalm=previous==State::Spaventato&&state==State::Sveglio;
    }
    if(previous==State::Storm&&state!=previous){stormPending=stormTouch=stormSent=false;}
    if(state!=previous){panic=false;wrongTaps=0;pokes=0;transitionAt=now;}
    if(state==State::GiocoFisico&&previous!=state){
      shownHits=0; rhythm.accepted=0;
      participatedAt=gameAt=now; rhythm.stop(); caught=invitation(); rhythm.begin(now,rewardDots/5);
    }
    if(previous==State::GiocoFisico)shownHits+=(rhythm.accepted-shownHits)*smoothing(dt,155);
    if(previous==State::GiocoFisico&&state!=previous)rhythm.stop();
    if(previous==State::Sveglio&&state!=previous&&
       (rhythm.phase==RhythmPhase::capture||rhythm.phase==RhythmPhase::replay))rhythm.stop();
    if(state==State::Unisono){
      // Il battito nasce dall'inizio della sessione, uguale su tutte le schede.
      audio.sessionMs=core.stateAge(now);
      const uint32_t beat=uint64_t(audio.sessionMs)*input.bpm/60000;
      if(previous!=state){
        matureMeeting=rhythm.stage==3&&simulatedMature;
        rhythm.pulse(now,523);
      }else if(beat!=lastEncounterBeat)rhythm.pulse(now,392+131*(beat%3));
      lastEncounterBeat=beat;
    }
    if(previous==State::Unisono&&state!=previous&&!wasLocal){
      encounterTrace=true;
      if(matureMeeting)germoglio=true;
    }
    if(state==State::Nascita&&previous!=state)rhythm.pulse(now,392);
    if(state==State::Storm&&previous!=state)audio.utter(SwarmAudio::release);
    else if(calming)audio.comfort(calmStep);
    else if(!forced&&core.cracks()>cracksBefore)audio.call(false,core.cracks());
    else if(previous==State::GiocoFisico&&rhythm.accepted>priorHits)
      audio.utter(SwarmAudio::hit,rhythm.accepted);
    else if(state==State::GiocoFisico&&previous!=state)audio.call(false,1);
    else if(tapSound&&previous==State::Dorme&&freeFlight(state))audio.call(false,2);
    else if(state==State::Spaventato&&(previous!=state||tapSound||input.shaken))audio.call(true,3);
    else if(tapSound&&freeFlight(state)&&pokes)audio.call(true,pokes);
    else if(previous!=state)audio.transition(state);
    else if(state==State::Malato||state==State::Spaventato){
      if(tapSound||strokeSound||voiceSound||input.shaken)audio.flinch(strokeSound);
    }
    else if(rhythm.errorShown&&(!hadError||priorError!=rhythm.errorAt))audio.utter(SwarmAudio::miss);
    else if(tapSound&&(state==State::Nessuno||state==State::Nascita))audio.call(false,1);
    else if(rhythm.soundSequence!=priorSound)audio.strike(rhythm.hz,state==State::Unisono?1.12f:.55f,.14f,.08f);
    else if(hasHatched()&&strokeSound&&state!=State::Dorme)audio.call(false,2);
    else if(hasHatched()&&voiceSound)audio.call(false,1);
    else if(tapSound&&hasHatched())audio.call(false,1);
    audio.distanceGain=1-.60f*fearDistance;

    shownScale+=(growth-shownScale)*smoothing(elapsed,93);
    if(effects.rinato||(forced&&state==State::Nessuno)){
      const creature_lab::Input defaults;
      energyClock=0;earlyWake=false;resting=0;energy=defaults.energia;
      mood=defaults.umore;
      food=defaults.nutrimento;
      social=65;
      foodClock=solitudeClock=boredomClock=lastMealAt=mealClock=0;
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
    audio.needs(food,energy,mood,social);
    // Il paesaggio cede a qualsiasi altro suono e agli stati in cui non è ammesso.
    updateAmbient(state);
  }
  uint32_t physicsUs=0; // durata dell'ultima fisica, solo sulla scheda
  void render(uint16_t* out){
#if defined(ARDUINO)
    const uint32_t from=micros();
#endif
    moveSwarm();
#if defined(ARDUINO)
    physicsUs=micros()-from;
#endif
    const auto state=core.state();
    const auto frame=core.frame(now,int(clamp(food,0,100)+.5f));
    const uint32_t pause=state==creature_lab::State::Malato?collisionPauseMs:0;
    draw(out,state,frame.visual,frame.elapsedMs>=pause?frame.elapsedMs-pause:0,true);
    if(state!=creature_lab::State::Morto)paintStroke(out);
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
      if(state==State::Unisono){
        const float fadeIn=clamp(seconds/.8f,.18f,1);
        const float fadeOut=clamp((input.incontroMs*.001f-seconds)/.95f,.18f,1);
        scale=fadeIn*fadeOut*(1+.07f*wave(Tau*seconds*1.5f));
        light=clamp(.60f+.40f*scale,0,1);spread=1.15f;
      }
    }
    ox+=roundPixel(7*cameraX);oy+=roundPixel(5*cameraY);
    SwarmSink sink{out,scale,spread,light,ox,oy,
      state==State::Morto||state==State::Unisono?0:form};
    const uint32_t frameMs=now-lastDrawAt;
    if(live)lastDrawAt=now;
    if(live&&drawnState!=int(state)){
      entryCount=state==State::Dorme?0:(freeFlight(state)&&freeFlight(State(drawnState)))?0:((drawnState==int(State::Nascita)||drawnState==int(State::Storm)||finishingCalm)&&state==State::Sveglio)?0:lastCount;
      for(int i=0;i<entryCount;i++)entryHeads[i]=lastHeads[i];
      drawnBefore=drawnState;drawnState=int(state); lastCount=0;entryStart=now;
    }
    {
      using namespace fireflies;
      sink.clear({0,0,0});

      const float retreat=live?fearDistance:(state==State::Spaventato?1.f:0);
      drawDepthGrid(out,-52*cameraX+30*cameraTurn,-32*cameraY);
      if(state==State::Morto){drawGameOver(out,seconds);return;}
      const bool game=state==State::GiocoFisico, storm=state==State::Storm;
      const bool unison=state==State::Unisono, sleeping=state==State::Dorme;
      const bool sickState=state==State::Malato, dead=state==State::Morto;
      const bool birth=state==State::Nessuno||state==State::Nascita;
      const int cracks=core.cracks();
      const float sinceTap=(now-core.lastCrack())*.001f;

      const bool screenSpace=sleeping||birth||game||storm||unison||sickState||dead;
      const bool boredState=state==State::Annoiato;
      const bool heart=game&&(live?rhythm.heartActive:seconds>=3);
      const float age=heart?(live?(now-rhythm.heartStart)*.001f:seconds-3):0;
      const float settle=age>=.65f?1:age/.65f;
      const float eased=settle*settle*(3-2*settle);
      const float hits=live?shownHits:0;
      const float beatAge=heart&&live&&rhythm.cueIndex?
        float(now-rhythm.lastBeat)/(rhythm.nextBeat-rhythm.lastBeat):(age-.65f)/1.08f;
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
      const int biological=int(clamp(food,sickState?1:0,100));
      // Tre teste per punto. In malattia l'ultimo individuo resta da solo.
      const int population=sickState&&biological==1?1:3*biological;
      const int colored=coloredDots();
      const int count=birth&&cracks<creature_lab::hatchTouches?0:population;
      // Nell'incontro radio le correnti usano la fase comune anche per la profondità.
      const float clock=!live?seconds:unison?(input.radioUnisono?seconds:now*.001f):flightClock;
      const float entryAge=(now-entryStart)*.001f;
      // Scarto rispetto alla corrente di arrivo, calcolato una volta per individuo.
      static Point displacement[300];
      const bool entering=live&&entryCount&&entryAge<2.8f;
      const bool firstFrame=!lastCount;
      const float settledEntry=1-ease(entryAge/2.8f);
      const float recoil=1/(1+1.55f*retreat*retreat);
      const bool canRest=state==State::Sveglio||state==State::Spaventato||game||boredState;
      const float perSecond=frameMs?333.f/frameMs:0;

      const auto gameInk=gamePalette[storm?stormColor:invitationColor];
      // I due tipi di scia non sono mai attivi insieme.
      static uint32_t trailPool[6144]{};
      if(storm||unison){
        // Tre posizioni già rasterizzate: una sola valutazione di moto per individuo e fotogramma.
        constexpr int maxParticles=2048;
        auto *history=trailPool;
        static unsigned slot=0,frames=0;
        static uint32_t previousTime=0;
        static int previousScene=-1;
        const int scene=int(state);
        if(previousScene!=scene||elapsed<=previousTime||elapsed-previousTime>180)frames=0;
        previousScene=scene;previousTime=elapsed;
        int n=storm?(maxParticles*biological+50)/100:int(clamp(24*biological,0,maxParticles));
        if(n<population)n=population;
        const float pulling=live&&storm?gatherAmount:0;
        // Il gruppo si ricompone per correnti, con partenze sfalsate.
        const float returnAge=storm?seconds-13:0;
        // Le correnti cambiano orientamento, torsione e velocità a ogni vittoria.
        const float seed=2.399963f*(stormIndex%4096);
        const float angle=seed+seconds*(stormIndex%2?.28f:-.23f);
        const float sn=wave(angle),cs=wave(angle+Tau*.25f);
        const float cloudMix=ease((seconds-3)/1.2f);
        const float oldLight=sink.light;
        sink.light=1;
        static int16_t links[maxParticles];
        int heads[12];
        for(auto &head:heads)head=-1;
        const float depthTime=clock*(unison?2.45f:1.75f);
        const float sway[]={.18f*wave(seconds*2),.18f*wave(seconds*2+1),.18f*wave(seconds*2+2),.18f*wave(seconds*2+3)};
        constexpr uint32_t pixelMask=0x1ffff;
        constexpr float depthUnit=8191;
        static_assert(pixelCount<int(pixelMask));
        const CloudFrame currents(seconds+seed*.13f);
        for(int i=n-1;i>=0;--i){
          const float z=flightZ(i,depthTime)+sway[i%4];
          // La profondità serve anche al disegno: viaggia nei 15 bit liberi della scia più vecchia.
          auto &oldest=history[slot*maxParticles+i];
          oldest=(oldest&pixelMask)|(uint32_t(int((z+2)*depthUnit+.5f))<<17);
          const int layer=int(clamp((z+1.4f)*5,0,11));
          links[i]=heads[layer];heads[layer]=i;
        }
        for(const int head:heads)for(int i=head;i>=0;i=links[i]){
          const float lag=returnAge>0?.81f*unit(i,23):0;
          const float returning=returnAge>lag?ease((returnAge-lag)/(3-lag))*(1-pulling):0;
          const bool memory=i>0&&i<=colored;
          const auto stored=memory?memoryInk(i):white;
          Point pos;
          // Due terzi dei duplicati riprendono il capogioco. Gli altri evocano i premi e il bianco.
          const auto echoInk=(colored&&i%9!=8)?memoryInk(1+(i/3)%colored):white;
          auto ink=storm?(memory?stored:i%3==2?echoInk:gamePalette[stormColor]):spectrum[i%8];
          float brightness=.72f+.28f*unit(i,17);
          const float motionZ=(history[slot*maxParticles+i]>>17)*(1/depthUnit)-2;
          if(unison){
            pos=project(jelly(i,seconds),motionZ);
            if(live&&core.ingressoUnisono()==1&&seconds<1){
              const float release=1-ease(seconds);
              pos.x+=(gatherX-centerX)*release;pos.y+=(gatherY-centerY)*release;
            }
            if(memory)ink=stored;
          }else{
            if(cloudMix<=0)pos=burst(i,seconds,false);
            else {
              Point q=cloud(i,currents);
              float u=q.x*(1/150.f),v=q.y*(1/110.f);
              u+=.22f*wave(seed+v*(3+stormIndex%4)+seconds*1.7f);
              v+=.19f*wave(u*4-seconds*1.3f+seed);
              Point current={148*(cs*u-sn*v),108*(sn*u+cs*v)};
              pos=cloudMix>=1?current:between(burst(i,seconds,false),current,cloudMix);
            }
            pos=project(pos,motionZ);
            if(returning>0){
              if(i<population){
                Point home=orbit(i,clock*speed);
                home={ox+home.x*awakeScale*awakeSpread,oy+home.y*awakeScale};
                home=between(aloft(i,project(home,flightZ(i,clock*speed))),sleepingPlace(i),restAmount(i));
                if(i==0)home=invitation();
                const float bend=(unit(i,27)-.5f)*1.32f*returning*(1-returning);
                const Point arc={bend*(pos.y-home.y),bend*(home.x-pos.x)};
                pos=between(pos,home,returning);
                pos.x+=arc.x;pos.y+=arc.y;
                const auto dest=i==0?gamePalette[invitationColor]:stored;
                ink={uint8_t(ink.r+(dest.r-ink.r)*returning),uint8_t(ink.g+(dest.g-ink.g)*returning),uint8_t(ink.b+(dest.b-ink.b)*returning)};
              }else brightness*=1-returning;
            }
          }
          // Dalla traiettoria del gioco alla spinta dello Storm, senza teletrasporto.
          if(storm&&entering&&i<entryCount&&entryAge<.42f){
            const auto &h=entryHeads[i];
            const float carry=1-ease(entryAge/(.25f+.17f*unit(i,7)));
            pos.x+=carry*(h.x-centerX+entryAge*h.vx);
            pos.y+=carry*(h.y-centerY+entryAge*h.vy);
          }
          const float drift=(1-returning)*(.33f+.11f*motionZ);
          pos.x+=swayX*drift;pos.y+=swayY*drift;
          if(pulling>.001f){
            const float p=ease(pulling*(1.22f-.22f*unit(i,9)));
            const float phase=i*2.39996f+clock*(.8f+.6f*unit(i,2));
            const float bite=3+9*unit(i,5)+2*wave(clock*7+i);
            pos=between(pos,{gatherX-centerX+bite*wave(phase),gatherY-centerY+bite*wave(phase+Tau/4)},p);
          }
          ink=distanceTint(ink,motionZ*(1-returning));
          brightness*=depthLight(motionZ)*(1-returning)+returning;
          const int x=roundPixel(centerX+pos.x),y=roundPixel(centerY+pos.y);
          const bool visible=x>=0&&x<width&&y>=0&&y<height;
          for(unsigned back=1;back<=frames&&back<=3;back++){
            const auto idx=history[((slot+3-back)%3)*maxParticles+i]&pixelMask;
            if(idx&&idx<=pixelCount&&brightness>.04f)out[idx-1]=creature_lab::rgb565(dim(ink,brightness*(.48f-.10f*back)));
          }
          const uint32_t idx=visible?1+y*width+x:0;
          history[slot*maxParticles+i]=idx;
          if(idx&&brightness>.04f){
            const auto head=creature_lab::rgb565(dim(ink,brightness));
            out[idx-1]=head;
            if(motionZ>.13f&&i%2==0&&x+1<width)out[idx]=head;
          }
          // Due compagne della stessa corrente, con fase e traiettoria proprie.
          if(storm&&brightness*(1-returning)>.04f){
            float spread=ease(seconds*(1/.44f))*(1-pulling);
            float a=i*2.39996f+seconds*(1.1f+.14f*(i%9));
            for(int j=0;j<2;j++){
              int sx=x+roundPixel(spread*(8+i%27)*wave(a+3.7f*j));
              int sy=y+roundPixel(spread*(8+i%21)*wave(a*.81f+1.6f+2.6f*j));
              if(sx<0||sx>=width||sy<0||sy>=height)continue;
              out[sy*width+sx]=creature_lab::rgb565(dim(ink,brightness*(1-returning)));
            }
          }
          if(memory&&i<population&&returning>.72f&&visible)
            sink.disc(x,y,returning>.91f?2:1,dim(stored,brightness));
          if(i<300&&live)lastHeads[i]={int16_t(x),int16_t(y),0,0};
        }
        slot=(slot+1)%3;if(frames<3)++frames;
        if(live)lastCount=n>300?300:n;
        sink.light=oldLight;
        return;
      }
      if(birth){
        drawMembrane(out,cracks,clock,sinceTap);
        if(cracks==creature_lab::hatchTouches)drawCrumbs(out,sinceTap);

      }
      // In live, ricampiona le posizioni realmente disegnate. Il confronto statico resta analitico.
      const float hitAge=seconds-4*int(seconds*.25f)-2;
      const bool flash=sickState&&hitAge>=0&&hitAge<.16f&&curiosity<.25f;
      const float burn=live&&sickState?sting():0;
      const auto redden=[burn](creature_lab::Rgb c){
        return creature_lab::Rgb{uint8_t(c.r+(255-c.r)*burn),uint8_t(c.g+(22-c.g)*burn),uint8_t(c.b+(12-c.b)*burn)};
      };
      constexpr int samples=9, tracks=300;
      auto *pathHistory=trailPool;
      static uint32_t stamp=0,sceneStart=0;
      static int scene=-1,ring=0,filled=0;
      const bool replay=live&&!birth&&!dead&&!boredState&&count<=tracks;
      if(replay&&finishingCalm&&scene==int(State::Spaventato)&&state==State::Sveglio){
        scene=int(state);sceneStart=transitionAt;
      }
      if(replay&&(scene!=int(state)||sceneStart!=transitionAt||now-stamp>300)){
        filled=ring=0;stamp=now;sceneStart=transitionAt;scene=int(state);
      }
      const bool capture=replay&&(now-stamp>=79||!filled);
      if(replay){
        for(int k=filled;k>0;--k){
          const auto *row=pathHistory+((ring+samples-k)%samples)*tracks;
          const float light=(.11f+.50f*(1-k/10.f))*sink.light*(freeFlight(state)?ease((mood-20)/30):1);
          for(int i=state==State::Sveglio?1:0;i<count;i++){
            const uint32_t sample=row[i], idx=sample&0x1ffffu;
            if(!idx||idx>pixelCount)continue;
            const creature_lab::Rgb recorded={uint8_t(((sample>>17)&31)*255/31),uint8_t(((sample>>22)&31)*255/31),uint8_t((sample>>27)*255/31)};
            const auto ink=(panic||flash)?creature_lab::Rgb{255,18,16}:burn>0?redden(recorded):recorded;
            out[idx-1]=creature_lab::rgb565(dim(ink,light));
          }
        }
        if(capture)for(int i=0;i<tracks;++i)pathHistory[ring*tracks+i]=0;
      }
      const auto paintBeacon=[&](Point p){
        const float old=sink.light;
        const float z=beaconZ();
        sink.light=depthLight(z);
        const float reveal=live&&finishingCalm?ease((seconds-.4f)/2.6f):live&&newlyBorn?.3f+.7f*ease(seconds/.7f):1;
        drawEmber(sink,centerX+p.x,centerY+p.y,1+reveal*perspective(z)*(4.9f+wave(clock*3))/(1+1.55f*retreat*retreat),clock,reveal,0,distanceTint(gameInk,z));
        sink.light=old;
      };
      // Ordinamento per profondità anche per sciami piccoli. L'invito viene
      // dipinto nello stesso strato delle teste e può essere occultato.
      int16_t layerNext[300],layerHead[12];
      for(auto &head:layerHead)head=-1;
      for(int i=count-1;i>=0;--i){
        float z=sleeping?floorZ(i):flightZ(i,clock*speed);
        if(freeFlight(state)&&i==0)z=beaconZ();
        const int layer=int(clamp((z+2)*4,0,11));
        layerNext[i]=layerHead[layer];layerHead[layer]=i;
      }
      // Nel mucchio e nello stormo la scia nasce dal movimento già disegnato: i punti calcolati
      // cadrebbero tutti sotto la testa, quindi si saltano.
      const bool purrs=live&&purr>0;
      const bool veiled=motion::sleepAbyss&&live&&(sleeping||resting>.05f||(entering&&drawnBefore==int(State::Dorme)));
      const bool flocking=live&&freeFlight(state)&&flock.amount>0;
      for(int tail=(dead||replay||boredState||(live&&sleeping))?0:birth?5:19;tail>=0;--tail){
        const float sampleTime=seconds-tail*.018f;
        const Collision motion=sickState?collision(sampleTime>0?sampleTime:0):Collision{};
        for(int head:layerHead)for(int i=head;i>=0;i=layerNext[i]){
          if(flocking&&tail&&i>0&&i<motion::most&&motion::pool().birds[i].weight>=1)continue;
          const float lag=tail*(sickState?.018f:.059f);
          const float t=seconds-lag;
          if((boredState||sickState)&&t<0)continue;
          float strength=1;

          float sickZ=0;
          Point pos;
          const float tired=canRest?restAmount(i):0;
          const bool grounded=tired>=1&&state!=State::Spaventato; // del volo non serve calcolare nulla
          if(freeFlight(state)&&i==0&&!(finishingCalm&&seconds<3)){
            if(!tail)paintBeacon(invitation());
            continue;
          }
          const auto homeInk=i>0&&i<=colored?memoryInk(i):white;
          auto color=homeInk;
          if(game){
            const float colored=bounded(hits-(i%winningBeats));
            color={uint8_t(homeInk.r+(gameInk.r-homeInk.r)*colored),uint8_t((homeInk.g+(gameInk.g-homeInk.g)*colored)*(1-.95f*alarm)),uint8_t((homeInk.b+(gameInk.b-homeInk.b)*colored)*(1-.95f*alarm))};
          }
          if(sickState){
            pos=ailingFlock(i,t,motion,sickZ);
          }else if(sleeping){
            pos=sleepingPlace(i);
            if(!live&&i==0&&seconds<1.6f){
              const float phase=(clock-seconds);
              Point start={85*wave(.61f*phase)+12*wave(1.13f*phase),56*wave(.83f*phase+.8f)};
              pos=between(between(start,pos,ease((32-energy)/3.f)),pos,ease((seconds-.6f)/1.f));
            }
            color=i==0?gamePalette[invitationColor]:white; sink.light=1;
          }else if(state==State::Spaventato){
            pos={0,0};
            color=white;
          }else if(birth){
            const float age=sinceTap-lag;
            if(age<0)continue;
            const Point path=orbit(i,(clock-lag)*speed);
            pos=hatching(i,age,{ox+path.x*awakeScale*awakeSpread,oy+path.y*awakeScale});
          }else pos=grounded?Point{0,0}:orbit(i,(clock-lag)*speed);
          if(!grounded&&(state==State::Spaventato||(live&&finishingCalm&&seconds<4))){
            const int group=i%creature_lab::Core::calmGroups;
            const float delay=.64f*unit(i,23);
            const float settling=live&&group<core.soothed()
              ?ease(((now-core.strokeAt(group))*.001f-lag-delay)/(1.25f+.9f*unit(i,7))):0;
            const float agitation=1-settling;
            const float ft=live?(now-fearAt)*.001f-lag:t;
            pos=between(orbit(i,(clock-lag)*speed),trembling(i,ft),agitation);
          }
          if(game&&panic)color={255,18,16};
          if(strength<=0)continue;
          if(game&&heart){
            const float unrest=hits*hits*.62f;
            pos.x+=unrest*wave(i*2.39f+t*(2+.1f*(i%13)));
            pos.y+=unrest*wave(i*1.61f-t*(2.5f+.11f*(i%9)));
          }
          float px=centerX+offsetX+joltX+pos.x*size*stretch*radius;
          float py=centerY+offsetY+joltY+pos.y*size*radius;
          float z=grounded?0:flightZ(i,(clock-lag)*speed);
          if(state==State::Spaventato)z=.62f*z-retreat;
          if(sickState)z=sickZ;
          if(birth)z*=1-ease((sinceTap-lag-2)/1.4f)+ease((sinceTap-lag-5)/1.7f);
          if(sleeping)z=floorZ(i);
          else{
            const float k=perspective(z);
            px=centerX+(px-centerX)*k;py=centerY+(py-centerY)*k;
          }
          if(!sleeping&&!sickState&&!grounded){
            // Alla nascita il peso arriva solo quando lo sciame si alza dal pasto.
            const float free=birth?ease((sinceTap-lag-5)/1.7f):1;
            const Point air=aloft(i,{px-centerX,py-centerY},game?0:1);
            px+=(centerX+air.x-px)*free;py+=(centerY+air.y-py)*free;
          }
          if(sickState){
            px=clamp(px,3,width-4);py=clamp(py,3,height-4);
          }
          // Sotto il dito lo sciame arretra: chi è a terra no. Solo lo spavento vero solleva tutti.
          if(retreat>.001f&&(state==State::Spaventato||freeFlight(state))){
            px=centerX+(px-centerX)*recoil-52*cameraX*(1-recoil);
            py=centerY+(py-centerY)*recoil-32*cameraY*(1-recoil);
            strength*=1-.24f*retreat*(state==State::Spaventato?1:1-tired);
          }
          if(tired>0){ // chi vola non ha bisogno del suo posto a terra
            const float rest=state==State::Spaventato?tired*(1-retreat):tired;
            const auto perch=sleepingPlace(i);
            px+=(centerX+perch.x-px)*rest;py+=(centerY+perch.y-py)*rest;z+=(floorZ(i)-z)*rest;
          }
          float approach=0;
          if((freeFlight(state)||sickState)&&live&&curiosity>.002f){
            approach=ease((curiosity-.12f-.53f*unit(i,5))*(1/.35f))*(1-tired);
            const float phase=i*2.39996f+now*.001f*(.45f+.35f*unit(i,8));
            const float bite=29+17*unit(i,6)+4*wave((now-holdStart)*.0462f+i*.11f);
            px+=(fingerX+bite*wave(phase)-px)*approach;
            py+=(fingerY+bite*wave(phase+Tau/4)-py)*approach;
          }
          if((flocking||(live&&!tail&&freeFlight(state)))&&i>0&&i<motion::most)joinFlock(i,tail,px,py,z,clock);
          Warm warm;
          if(purrs&&!grounded&&(freeFlight(state)||sleeping))purrPoint(i,tail,px,py,strength,sleeping,warm);
          const float leap=live&&!tail&&i>=count-3&&(sickState||(freeFlight(state)&&tired<=0))?hopPhase(count-1-i):-1;
          if(leap>=0){
            const float seat=i*2.39996f+now*.001f*(.45f+.35f*unit(i,8)), table=29+17*unit(i,6);
            float angle=seat,distance=table;
            hop(leap,angle,distance);
            const float hold=1-ease((leap-.72f)/.28f);
            const float stay=approach+(1-approach)*hold;
            const float nx=fingerX+distance*wave(angle),ny=fingerY+distance*wave(angle+Tau/4);
            px+=(nx-px)*(hold>0?stay:0)*(1-ease((leap-.86f)/.14f));
            py+=(ny-py)*(hold>0?stay:0)*(1-ease((leap-.86f)/.14f));
            // Il filo luminoso dell'arco, più caldo e tenue verso la coda.
            for(int j=1;j<=26;++j){
              const float back=leap-j*.018f;
              if(back<0)break;
              float pa=seat,pd=table;
              hop(back,pa,pd);
              silkPixel(out,fingerX+pd*wave(pa),fingerY+pd*wave(pa+Tau/4),
                        1.5f*(1-j/27.f)*(1-ease((leap-.8f)/.2f)),{255,uint8_t(224-4*j),uint8_t(170-5*j)});
            }
            sink.disc(roundPixel(px),roundPixel(py),leap<.9f?2:1,white);
          }
          z+=(.63f-z)*approach;
          color=distanceTint(color,z);
          strength*=depthLight(z);
          if(!sickState&&i>0&&i<=colored&&!birth){
            if(!panic)color=homeInk;
            strength=.55f+.45f*strength;
          }
          if(warm.mix>0)color=warmInk(color,warm,i>0&&i<=colored);
          if(sickState&&i==0)strength=1;
          if(live&&calmStep&&now-calmAt<780&&(state==State::Spaventato||freeFlight(state))){
            const float beat=wave((now-calmAt)*.0040277f);
            if(i%3==calmStep-1){
              strength=clamp(strength+.5f*beat,0,1);
              if(!tail)silkPixel(out,px+1,py,beat*.85f,{186,244,255});
            }
          }
          float veil=1;
          if(veiled&&i<motion::most)veil=veilOf(i,sleeping,entering&&drawnBefore==int(State::Dorme)?entryAge:9);
          if(flash){
            color={255,22,12};
            strength=1;
          }else if(burn>0){
            color=redden(color);
            strength+=(1-strength)*burn;
          }
          if(sleeping)strength*=.77f+.23f*wave(seconds*Tau*.2f+i*.26f);
          if(sleeping&&!tail)strength+=(1-strength)*.85f*warm.mix; // la brace delle fusa si vede anche al buio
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
          if(entering&&!tail&&i<300){
            const auto origin=entryHeads[i%entryCount];
            if(firstFrame){
              displacement[i]={origin.x-px,origin.y-py};
            }
            const float k=3.6f+2.7f*unit(i,8), z=k*entryAge;
            // Chi è a terra non scivola verso il nuovo stato: è già caduto da dov'era.
            const float decay=(state==State::Spaventato?1:1-tired)*settledEntry*creature_lab::detail::inverse(1+z+.5f*z*z+z*z*z*(1/6.f));
            const float bank=wave(entryAge*(2+unit(i,12)))*(.4f*unit(i,4)-.2f);
            const auto d=displacement[i];
            const Point v={3.f*origin.vx,3.f*origin.vy};
            px+=decay*((1+z)*d.x+entryAge*v.x-bank*d.y);
            py+=decay*((1+z)*d.y+entryAge*v.y+bank*d.x);
          }
          const int x=roundPixel(px),y=roundPixel(py);
          if(live&&!tail&&i<300){
            auto &head=lastHeads[i];
            if(frameMs&&i<lastCount){
              head.vx=int8_t(clamp((x-head.x)*perSecond,-110,110));
              head.vy=int8_t(clamp((y-head.y)*perSecond,-110,110));
            }
            head.x=int16_t(x);head.y=int16_t(y);
          }
          if(veil<.02f)continue;
          strength*=veil;
          if(x<0||x>=width||y<0||y>=height)continue;
          if(capture){
            const auto trailInk=dim(color,strength);
            pathHistory[ring*tracks+i]=uint32_t(1+y*width+x)|(uint32_t(trailInk.r>>3)<<17)
              |(uint32_t(trailInk.g>>3)<<22)|(uint32_t(trailInk.b>>3)<<27);
          }
          const float intensity=strength*sink.light;
          if(!tail&&!sickState&&i%3!=0)silkPixel(out,px+.82f,py,.34f*intensity,color);
          const bool near=(z>.24f||approach>.72f||game&&hits>2.5f)&&i%4==0;
          if(!tail&&sickState&&motion.front&&z>.66f&&approach<.1f)
            sink.disc(x,y,1+int(2.4f*motion.contact),dim(color,strength));

          else if(!tail&&sleeping&&i>0){
            const float size=perspective(z)*(.95f+.38f*wave(seconds*Tau*.2f+i*.26f));
            silkPixel(out,px,py,strength+.22f*veil,color);
            silkPixel(out,px+.82f,py,size*strength*.70f,color);
            if(warm.mix>.5f&&i%2)sink.disc(x,y,1,dim(color,strength)); // la cresta dell'onda si accende
          }else if(!tail&&i>0&&i<=colored&&!sickState&&!birth){
            sink.disc(x,y,z<-.48f?1:2,dim(color,.35f+.65f*strength));
          }else if(!tail&&(near||i%3==0||(warm.mix>.68f&&i%3==1))&&strength>.65f)sink.disc(x,y,near?2:1,dim(color,strength));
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
        const float seen=live?sight(0):1,small=live?clamp(1.05f*perspective(floorZ(0)),.2f,1):1;
        sink.light=1;
        if(seen>.02f)drawEmber(sink,centerX+sleeper.x,centerY+sleeper.y-4*small,(2.4f+2.3f*breath)*small,clock,.7f,0,dim(gameInk,seen));
        if(seen>.02f)for(int j=0;j<3;++j){
          const float u=fract(seconds*.40f+j/3.f);
          const float x=centerX+sleeper.x+3+3*wave(u*7+j);
          const float y=centerY+sleeper.y-9-33*u;
          const float r=1+1.4f*u;
          for(int k=0;k<8;++k)
            silkPixel(out,x+r*wave(k*Tau/8),y+r*wave((k+2)*Tau/8),.68f*seen*(1-u*u),{160,160,160});
        }
        for(int i=1;i<24;i++){
          const auto perch=sleepingPlace(i*5);
          const float phase=fract(seconds*(.32f+.13f*unit(i,3))+unit(i,4));
          const float x=centerX+perch.x+2*wave(phase*8+i), y=centerY+perch.y-2-29*phase;
          const float glow=live?sight(i*5):1;
          if(glow>.02f)sink.disc(int(x),int(y),1,dim(white,glow*(.18f+.36f*(1-phase))));
        }
      }
      if(live&&sickState&&fading){
        const float u=(now-fadeAt)/680.f;
        const float radius=2+7*ease(u*3);
        for(int j=0;j<20;j++)
          silkPixel(out,fadingX+radius*wave(j*Tau/20),fadingY+radius*wave((j+5)*Tau/20),1-u,{255,42,18});
        sink.disc(fadingX,fadingY,1+int(3*(1-u)),dim({255,50,24},1-ease(u)));
      }
      if(freeFlight(state)||sickState){
        Point p=invitation();
        if(live&&finishingCalm&&seconds<3){
          const Point path=orbit(0,clock*speed);
          p=between({ox+path.x*awakeScale*awakeSpread,oy+path.y*awakeScale},p,ease(seconds/3));
        }
        if(live&&curiosity>.01f){
          // Alone su pixel interi: stesso risultato di silkPixel, senza i quattro pesi.
          const float power=.36f*curiosity;
          for(int y=-52;y<=52;++y){
            const int row=fingerY+y;
            if(row<0||row>=height-1)continue;
            for(int x=-52;x<=52;++x){
              const int column=fingerX+x, d=x*x+y*y;
              if(d>=2704||column<0||column>=width-1)continue;
              const float glow=power*(1-d*(1/2704.f));
              const int add5=int(glow*31.875f+.5f), add6=int(glow*63.75f+.5f);
              if(!add6)continue;
              auto &pixel=out[row*width+column];
              const int r=(pixel>>11)+add5,g=((pixel>>5)&63)+add6,b=(pixel&31)+add5;
              pixel=uint16_t(((r>31?31:r)<<11)|((g>63?63:g)<<5)|(b>31?31:b));
            }
          }
        }
        if(finishingCalm&&seconds<3)paintBeacon(p);

        if(live&&!sickState){lastHeads[0].x=centerX+p.x;lastHeads[0].y=centerY+p.y;}
      }
      if(live)lastCount=count;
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
    sample.reset(0);sample.food=80; // fotogramma di confronto invariato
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
