#pragma once
// Record esplicito, senza puntatori, buffer audio, sessioni radio o tempo da spento.
namespace progress {
using creature_lab::State;
struct Record {
  uint32_t version=0x48530101, seq=0, generation=0, state=0, age=0, taps=0, calm=0;
  uint32_t food=0,energy=0,mood=0,social=0,wins=0,stage=0,storms=0,flags=0;
  uint32_t foodClock=0,energyClock=0,moodClock=0,socialClock=0,cooldown=0,motion=0;
  uint32_t check=0;
  uint32_t checksum()const{
    const auto *data=(const uint8_t*)this;
    uint32_t hash=2166136261u;
    for(unsigned i=0;i<sizeof(Record)-4;++i)hash=(hash^data[i])*16777619u;
    return hash;
  }
  bool valid()const{
    return version==0x48530101&&check==checksum()&&state<=10&&taps<=3&&calm<=3&&
      food<=100&&energy<=100&&mood<=100&&social<=100&&wins<=100000&&stage<=3&&
      foodClock<60000&&energyClock<60000&&moodClock<lab::Creature::moodPeriodMs&&socialClock<345600000&&
      cooldown<=240000&&motion<=age;
  }
  void capture(const lab::Creature& c){
    generation=c.core.generation();
    State st=c.core.state();
    age=c.core.stateAge(c.now);
    if(st==State::GiocoFisico||st==State::Storm||st==State::Unisono){
      st=c.food<=20?State::Malato:c.mood<20?State::Annoiato:State::Sveglio;age=0;
    }
    state=uint32_t(st);taps=c.core.cracks();calm=c.core.soothed();
    if(st==State::Nascita)age=c.now-c.core.lastCrack();
    motion=st==State::Malato&&age>c.collisionPauseMs?age-c.collisionPauseMs:0;
    food=c.food;energy=c.energy;mood=c.mood;social=c.social;
    wins=c.rewardDots/5;stage=c.rhythm.stage;storms=c.stormIndex;
    flags=c.germoglio|(c.inherited<<1)|(c.earlyWake<<2);
    foodClock=c.foodClock;energyClock=c.energyClock;moodClock=c.boredomClock;
    socialClock=c.solitudeClock;cooldown=c.core.incontroRestante(c.now,c.input.cooldownIncontroMs);
  }
  void restore(lab::Creature& c,uint32_t now)const{
    c.reset(now);
    c.core.resume(now,State(state),generation,age,taps,calm,cooldown,c.input.cooldownIncontroMs);
    c.food=food;c.energy=energy;c.mood=mood;c.social=social;
    c.restoreWins(wins);c.rhythm.stage=stage;c.stormIndex=storms;
    c.germoglio=flags&1;c.inherited=flags&2;c.earlyWake=flags&4;
    c.foodClock=foodClock;c.energyClock=energyClock;c.boredomClock=moodClock;c.solitudeClock=socialClock;
    c.resting=100-energy;c.transitionAt=now-age;
    if(State(state)==State::Malato){c.collisionPauseMs=age-motion;c.impactClock=motion;}
    if(State(state)==State::Spaventato){c.fearTarget=c.fearDistance=1-calm/3.f;c.fearAt=now-age;}
  }
};
struct Journal {
  Record last{};
  uint32_t savedAt=0,attempt=0;
  bool ready=false,enabled=false;
  static const char *path(unsigned slot){return slot&1?"/harduino/vita1.bin":"/harduino/vita0.bin";}
  static bool read(unsigned i,Record& r){
    if(!SD.exists(path(i)))return false;
    File f=SD.open(path(i),FILE_READ);
    return f&&f.size()==sizeof r&&f.read((uint8_t*)&r,sizeof r)==sizeof r&&r.valid();
  }
  void begin(lab::Creature& c,lab::ControlCenter& p,bool mounted,bool on,uint32_t now){
    p.demo=false;p.hasSD=ready=mounted;p.saveEnabled=enabled=on;
    if(!ready)return;
    Record r;
    for(int i=0;i<2;++i)if(read(i,r)&&int32_t(r.seq-last.seq)>0)last=r;
    savedAt=now;
    if(enabled&&last.seq){
      last.restore(c,now);
      Serial.printf("[VITA] ripresa %u, pallini %u, vittorie %u\n",last.seq,last.food,last.wins);
    }
  }
  void tick(lab::Creature& c,lab::ControlCenter& p){
    if(p.resetStorage){
      p.resetStorage=false;
      Record fresh;fresh.capture(c);
      // Sostituisci anche la copia di sicurezza, conservando preferenze e WAV.
      if(!ready||!store(fresh,p,c.now)||!store(fresh,p,c.now)){
        p.saveError=true;
        Serial.println("[VITA] reset SD incompleto");
      }else Serial.println("[VITA] reset verificato su entrambe le copie");
      return;
    }
    if(!ready||!p.saveEnabled)return;
    uint32_t now=c.now;
    if(now-attempt<(p.saveError?10000u:1200u))return;
    Record r;r.capture(c);
    bool event=r.state!=last.state||r.food!=last.food||r.wins!=last.wins||r.taps!=last.taps||
      r.generation!=last.generation||r.energy!=last.energy||r.social!=last.social||
      r.calm!=last.calm||r.mood!=last.mood||r.stage!=last.stage||r.flags!=last.flags;
    if(!event&&last.seq&&(!c.hasHatched()||now-savedAt<30000))return;
    store(r,p,now);
  }
  bool store(Record r,lab::ControlCenter& p,uint32_t now){
    attempt=now;r.seq=last.seq+1;r.check=r.checksum();
    File f=SD.open(path(r.seq),FILE_WRITE);
    bool ok=f&&f.write((const uint8_t*)&r,sizeof r)==sizeof r;
    if(f){f.flush();f.close();}
    Record verify;
    ok=ok&&read(r.seq,verify)&&verify.seq==r.seq&&verify.check==r.check;
    p.saveError=!ok;
    if(ok){last=r;savedAt=now;}
    else Serial.println("[VITA] scrittura non verificata, conservata la copia precedente");
    return ok;
  }
};
}
