#include <M5Unified.h>
#include <atomic>
#include "creature.h"

static lab::Creature creature;
static uint16_t pixels[lab::pixelCount];
static lab::View view=lab::View::live;
static uint32_t lastFrame=0,lastImu=0,lastShake=0,touchStart=0;
static bool pressed=false,displayReady=false,imuEnabled=true,viewDirty=true;
static bool rebirthTouch=false, manualCover=false, handPresent=false;
static uint32_t handChanged=0;

struct TiltCalibration {
  static constexpr int sampleCount=64;
  float anchor[3]={}, sumX=0, sumY=0, neutralX=0, neutralY=0, filteredX=0, filteredY=0;
  int samples=0;

  void begin(){
    samples=0;
    sumX=sumY=0;
    filteredX=filteredY=0;
  }

  void update(float x,float y,float z,float dt){
    const float magnitude=sqrtf(x*x+y*y+z*z);
    const float distance=fabsf(x-anchor[0])+fabsf(y-anchor[1])+fabsf(z-anchor[2]);
    if(samples<sampleCount){
      if(fabsf(magnitude-1.f)>.12f){
        begin();
        return;
      }
      if(samples==0||distance>.08f){
        begin();
        anchor[0]=x;anchor[1]=y;anchor[2]=z;
      }
      sumX+=x;
      sumY+=y;
      if(++samples==sampleCount){
        neutralX=sumX/sampleCount;
        neutralY=sumY/sampleCount;
        Serial.printf("Neutro IMU X/Y: %.3f / %.3f g\n",neutralX,neutralY);
      }
      return;
    }

    filteredX=filterAxis(filteredX,x-neutralX,dt);
    filteredY=filterAxis(filteredY,y-neutralY,dt);
  }

  static float filterAxis(float filtered,float delta,float dt){
    constexpr float deadZone=.06f;
    const float outside=fabsf(delta)-deadZone;
    const float target=outside>0?copysignf(lab::Creature::clamp(outside/(1-deadZone),0,1),delta):0;
    filtered+=(target-filtered)*(dt/(.15f+dt));
    return target==0&&fabsf(filtered)<.001f?0:filtered;
  }
};

static TiltCalibration tilt;

// LTR-553 sul bus di sistema del CoreS3. Registri e profilo dall’esempio M5CoreS3.
static constexpr uint8_t proximityAddress=0x23;
static constexpr uint32_t proximityClock=100000;
static constexpr uint16_t nearEnter=200, nearExit=155;
static constexpr float micFullScaleRms=5000.f;
static uint16_t proximityReading=0;
static uint32_t lastProximity=0,lastMicRequest=0,lastMicSample=0;
static bool proximityAvailable=false,micAvailable=false,micPending=false;
static std::atomic<bool> micReady{false};
static int16_t micWindow[320];

static void micReleased(void*,void*,size_t){
  micReady.store(true,std::memory_order_release);
}

static bool beginProximity(){
  auto& bus=M5.In_I2C;
  uint8_t part=0;
  return bus.readRegister(proximityAddress,0x86,&part,1,proximityClock)
    && (part&0xf0)==0x90
    && bus.writeRegister8(proximityAddress,0x81,0,proximityClock)
    && bus.writeRegister8(proximityAddress,0x82,0x3c,proximityClock)
    && bus.writeRegister8(proximityAddress,0x83,1,proximityClock)
    && bus.writeRegister8(proximityAddress,0x84,1,proximityClock)
    && bus.writeRegister8(proximityAddress,0x81,2,proximityClock);
}

static void sampleBlow(uint32_t now,bool speakerRecent){
  if(proximityAvailable&&now-lastProximity>=50){
    lastProximity=now;
    uint8_t reading[2];
    if(M5.In_I2C.readRegister(proximityAddress,0x8d,reading,2,proximityClock)){
      proximityReading=uint16_t((reading[1]&7)<<8)|reading[0];
      creature.blow.near=proximityReading>=(creature.blow.near?nearExit:nearEnter);
    }else{
      proximityReading=0;
      creature.blow.near=false;
    }
  }
  if(micReady.exchange(false,std::memory_order_acquire)){
    int32_t sum=0;
    int64_t squares=0;
    for(auto& value:micWindow){
      sum+=value;
      squares+=int32_t(value)*int32_t(value);
      value=0;
    }
    constexpr float samples=sizeof(micWindow)/sizeof(micWindow[0]);
    const float mean=sum/samples;
    const float variance=squares/samples-mean*mean;
    creature.blow.raw=lab::Creature::clamp(sqrtf(variance>0?variance:0)/micFullScaleRms,0,1);
    lastMicSample=now;
    micPending=false;
  }
  if(now-lastMicSample>100||speakerRecent)creature.blow.raw=0;
  if(micAvailable&&!micPending&&now-lastMicRequest>=20){
    lastMicRequest=now;
    micPending=M5.Mic.record(micWindow,sizeof(micWindow)/sizeof(micWindow[0]),16000);
  }
}

static constexpr float lightShakeStart=.24f, lightShakeRelease=.12f, strongShakeStart=2.f;
static uint32_t motionStarted=0;
static bool motionPulse=false, motionStrong=false;
static bool haveGravity=false;
static float gravityX=0,gravityY=0,gravityZ=0;
static uint32_t playedSequence=0, speakerAt=0;
static bool speakerPlayed=false;

static void detectShake(uint32_t now,float acceleration,float strong){
  if(!motionPulse&&(strong>=strongShakeStart||
     (acceleration>=lightShakeStart&&now-lastShake>=130))){
    motionPulse=true;motionStrong=false;motionStarted=now;
  }
  if(!motionPulse)return;
  if(!motionStrong&&strong>=strongShakeStart){
    creature.gesture(lab::shake);
    motionStrong=true;
  }
  if(acceleration<lightShakeRelease){
    if(!motionStrong&&now-motionStarted<420)creature.gesture(lab::lightShake);
    motionPulse=false;
    lastShake=now;
  }
}

static void syncAudio(uint32_t now){
  if(creature.rhythm.muted){
    if(speakerPlayed){M5.Speaker.stop();speakerPlayed=false;}
    playedSequence=creature.rhythm.soundSequence;
    return;
  }
  if(playedSequence==creature.rhythm.soundSequence)return;
  playedSequence=creature.rhythm.soundSequence;
  M5.Speaker.tone(creature.rhythm.hz,65,0);
  speakerAt=now;speakerPlayed=true;
}

static void reportDisplay(){
  int32_t x,y,w,h;
  M5.Display.getClipRect(&x,&y,&w,&h);
  Serial.printf("Display: board=%d rotation=%u size=%dx%d clip=(%ld,%ld,%ld,%ld) depth=%d swap=%d\n",
                int(M5.getBoard()),unsigned(M5.Display.getRotation()),int(M5.Display.width()),
                int(M5.Display.height()),long(x),long(y),long(w),long(h),
                int(M5.Display.getColorDepth()),int(M5.Display.getSwapBytes()));
  Serial.println("d diagnostica | f fotogramma | l live | s IMU on/off | c calibra | i info");
  Serial.println("g gioco | u invito | o copertura on/off | t variante Storm | r scossa ritmica | e energia 75/85 | n nutrimento zero");
}

static void readDebug(){
  if(!Serial.available())return;
  switch(Serial.read()){
    case 'd': view=lab::View::diagnostic;break;
    case 'f': view=lab::View::reference;break;
    case 'l': view=lab::View::live;break;
    case 's':
      imuEnabled=!imuEnabled;
      motionPulse=false;
      haveGravity=false;
      creature.tilt=creature.tiltY=0;
      tilt.filteredX=tilt.filteredY=0;
      Serial.printf("IMU %s\n",imuEnabled?"attiva":"disattivata");
      return;
    case 'c':
      tilt.begin();
      motionPulse=false;
      haveGravity=false;
      creature.tilt=creature.tiltY=0;
      imuEnabled=true;
      Serial.println("Appoggia il CoreS3 nella posizione neutra e tienilo fermo.");
      return;
    case 'r': if(view==lab::View::live)creature.gesture(lab::lightShake);return;
    case 'g': if(view==lab::View::live)creature.gesture(lab::play);return;
    case 'u': if(view==lab::View::live)creature.gesture(lab::invite);return;
    case 'o':
      if(view==lab::View::live){
        manualCover=!manualCover;creature.input.coperto=manualCover;
        Serial.printf("Copertura %s\n",creature.input.coperto?"attiva":"disattivata");
      }
      return;
    case 't':
      creature.input.storm=creature.input.storm==creature_lab::StormMode::Espansivo
        ?creature_lab::StormMode::Intrusivo:creature_lab::StormMode::Espansivo;
      Serial.printf("Storm %s\n",creature.input.storm==creature_lab::StormMode::Espansivo?"espansivo":"intrusivo");
      return;
    case 'e':
      if(view==lab::View::live){
        creature.energy=creature.energy>80?75:85;
        Serial.printf("Energia %.0f\n",creature.energy);
      }
      return;
    case 'n': if(view==lab::View::live)creature.food=0;return;
    case 'i':
      reportDisplay();
      Serial.printf("Soffio: mic=%d prossimita=%d raw=%.3f filtrato=%.3f IR=%u esito=%d tocchi=%d scala=%.2f\n",
                    micAvailable,proximityAvailable,creature.blow.raw,creature.blow.filtered,
                    unsigned(proximityReading),int(creature.blow.status),creature.core.cracks(),creature.shownScale);
      Serial.printf("Stato=%d generazione=%lu\n",int(creature.core.state()),
                    static_cast<unsigned long>(creature.core.generation()));
      Serial.printf("Ritmo: fase=%d stadio=%d battiti=%d esito=%d eco=%lu/%lu ms\n",
                    int(creature.rhythm.phase),creature.rhythm.stage,creature.rhythm.accepted,
                    int(creature.rhythm.result),static_cast<unsigned long>(creature.rhythm.measured[0]),
                    static_cast<unsigned long>(creature.rhythm.measured[1]));
      return;
    default: return;
  }
  pressed=false;
  creature.input.premuto=false;
  viewDirty=true;
}

void setup(){
  auto cfg=M5.config();
  M5.begin(cfg);
  Serial.begin(115200);
  proximityAvailable=beginProximity();
  micAvailable=M5.Mic.isEnabled()&&M5.Mic.begin();
  if(micAvailable)M5.Mic.setBufferReleaseCallback(nullptr,micReleased);
  M5.Speaker.setVolume(65);

  M5.Display.setRotation(0);
  M5.Display.setColorDepth(16);
  // M5GFX interpreta uint16_t come rgb565_t con swap abilitato.
  M5.Display.setSwapBytes(true);
  M5.Display.clearClipRect();
  displayReady=M5.Display.width()==lab::width&&M5.Display.height()==lab::height;
  reportDisplay();
  if(!displayReady)Serial.println("Errore: il display logico deve essere 320x240.");
  M5.Display.fillScreen(TFT_BLACK);
  lastFrame=lastImu=millis();
  creature.reset(lastFrame);
}

void loop(){
  M5.update();
  readDebug();
  const uint32_t now=millis();
  sampleBlow(now,speakerPlayed&&now-speakerAt<110);
  if(view==lab::View::live){
    if(handPresent!=creature.blow.near){handPresent=creature.blow.near;handChanged=now;}
    creature.input.coperto=manualCover||(handPresent&&now-handChanged>=900);
    if(imuEnabled&&now-lastImu>=10){
      const float dt=lab::Creature::clamp((now-lastImu)*.001f,0,.1f);
      lastImu=now;
      float x,y,z;
      if(M5.Imu.getAccel(&x,&y,&z)){
        tilt.update(x,y,z,dt);
        creature.tilt=tilt.filteredX;
        creature.tiltY=tilt.filteredY;
        const float deviation=fabsf(sqrtf(x*x+y*y+z*z)-1.f);
        if(tilt.samples==tilt.sampleCount){
          if(!haveGravity){gravityX=x;gravityY=y;gravityZ=z;haveGravity=true;}
          const float dx=x-gravityX,dy=y-gravityY,dz=z-gravityZ;
          const float weight=dt/(.20f+dt);
          gravityX+=dx*weight;gravityY+=dy*weight;gravityZ+=dz*weight;
          detectShake(now,sqrtf(dx*dx+dy*dy+dz*dz),deviation);
        }
      }
    }

    auto t=M5.Touch.getDetail();
    const bool dead=creature.core.state()==creature_lab::State::Morto;
    creature.input.premuto=t.isPressed();
    if(t.isPressed()){
      if(!pressed){
        pressed=true;touchStart=now;
        rebirthTouch=dead;
        if(!dead){creature.beginTouch(t.x,t.y);}
      }
      if(!dead&&!rebirthTouch)creature.moveTouch(t.x,t.y);
    }else if(pressed){
      if(!dead&&!rebirthTouch)creature.endTouch(now-touchStart);
      pressed=false;
    }
  }

  if(!displayReady||now-lastFrame<33)return;
  lastFrame=now;
  if(view==lab::View::live){creature.update(now);syncAudio(now);}
  else if(!viewDirty)return;
  lab::renderView(pixels,creature,view);
  M5.Display.pushImage(0,0,lab::width,lab::height,pixels);
  if(view!=lab::View::live){
    Serial.printf("RGB565 FNV-1a: %08lx\n",static_cast<unsigned long>(lab::frameHash(pixels)));
  }
  viewDirty=false;
}
