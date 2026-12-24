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
    // In una sessione radio si salva lo stato sospeso: un uovo resta uovo, Morto resta Morto.
    if(c.core.sospesa()){st=c.core.statoSospeso();age=c.core.etaSospesa();}
    if(st==State::GiocoFisico||st==State::Storm||st==State::Unisono){
      st=c.food<=creature_lab::sickFood?State::Malato:c.mood<20?State::Annoiato:State::Sveglio;age=0;
    }
    state=uint32_t(st);taps=c.core.cracks();calm=c.core.soothed();
    if(st==State::Nascita)age=c.now-c.core.lastCrack()-c.core.sospesaDa(c.now);
    motion=st==State::Malato&&age>c.collisionPauseMs?age-c.collisionPauseMs:0;
    food=c.food;energy=c.energy;mood=c.mood;social=c.social;
    wins=c.rewardDots/5;stage=c.rhythm.stage;storms=c.stormIndex;
    flags=c.germoglio|(c.inherited<<1)|(c.earlyWake<<2)|(uint32_t(c.lostDots)<<3);
    foodClock=c.foodClock;energyClock=c.energyClock;moodClock=c.boredomClock;
    socialClock=c.solitudeClock;cooldown=c.core.incontroRestante(c.now,c.input.cooldownIncontroMs);
  }
  void restore(lab::Creature& c,uint32_t now)const{
    c.reset(now);
    c.core.resume(now,State(state),generation,age,taps,calm,cooldown,c.input.cooldownIncontroMs);
    c.food=food;c.energy=energy;c.mood=mood;c.social=social;
    c.restoreWins(wins);c.rhythm.stage=stage;c.stormIndex=storms;
    c.germoglio=flags&1;c.inherited=flags&2;c.earlyWake=flags&4;
    if(int(flags>>3)<c.rewardDots)c.lostDots=flags>>3;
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
      if(phase){file.close();phase=0;}
      Record fresh;fresh.capture(c);
      // Sostituisci anche la copia di sicurezza, conservando preferenze e WAV.
      if(!ready||!store(fresh,p,c.now)||!store(fresh,p,c.now)){
        p.saveError=true;
        Serial.println("[VITA] reset SD incompleto");
      }else Serial.println("[VITA] reset verificato su entrambe le copie");
      return;
    }
    if(phase){advance(p,c.now);return;}
    if(!ready||!p.saveEnabled)return;
    uint32_t now=c.now;
    if(now-attempt<(p.saveError?10000u:1200u))return;
    Record r;r.capture(c);
    // I passaggi importanti si salvano subito. I bisogni cambiano di continuo
    // (da malata ogni 4 s): si raccolgono e si salvano al massimo ogni 10 s.
    const bool event=!last.seq||r.state!=last.state||r.wins!=last.wins||r.taps!=last.taps||
      r.generation!=last.generation||r.calm!=last.calm||r.stage!=last.stage||(r.flags&7)!=(last.flags&7);
    const bool needs=r.food!=last.food||r.energy!=last.energy||r.social!=last.social||r.mood!=last.mood;
    if(!event&&!(needs&&now-savedAt>=10000)&&
       (!c.hasHatched()||c.core.sospesa()||now-savedAt<30000))return;
    start(r,now);
  }
  // Una scrittura completa blocca il ciclo per quasi 50 ms. Divisa in passi, uno per
  // fotogramma, non si vede. Finché la verifica non riesce resta valida l'altra copia.
  int phase=0;
  Record pending;
  File file;
  bool good=false;
  void start(const Record& r,uint32_t now){
    pending=r;attempt=now;pending.seq=last.seq+1;pending.check=pending.checksum();
    good=true;phase=1;
  }
  void advance(lab::ControlCenter& p,uint32_t now){
    BusLock bus;   // il display può essere a metà di un fotogramma
    switch(phase++){
      case 1: file=SD.open(path(pending.seq),FILE_WRITE);good=bool(file);break;
      case 2: good=good&&file.write((const uint8_t*)&pending,sizeof pending)==sizeof pending;break;
      case 3: if(file)file.flush();break;
      case 4: if(file)file.close();break;
      default: {
        phase=0;
        Record verify;
        good=good&&read(pending.seq,verify)&&verify.seq==pending.seq&&verify.check==pending.check;
        p.saveError=!good;
        if(good){last=pending;savedAt=now;}
        else Serial.println("[VITA] scrittura non verificata, conservata la copia precedente");
      }
    }
  }
  bool store(const Record& r,lab::ControlCenter& p,uint32_t now){
    start(r,now);
    while(phase)advance(p,now);
    return good;
  }
};
}
