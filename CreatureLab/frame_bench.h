#pragma once
// MISURA DEI FOTOGRAMMI. Comando seriale "misura": una sequenza sempre uguale di scene, con dito
// e inclinazione simulati, su una creatura provvisoria. La partita vera viene copiata prima,
// non si salva durante la prova (solo la scena "salvataggio" riscrive la copia vera) e torna alla fine.
namespace bench {
using creature_lab::State;
enum Finger {none,strokes,still};
enum Lean {flat,rocking,abyss};
enum Extra {quiet,purr,ambient,save};
struct Scene {const char *name;State state;int food,energy;Finger finger;Lean lean;Extra extra;int ms;};
static constexpr Scene scenes[]={
  {"sveglia ferma, 60",State::Sveglio,20,100,none,flat,quiet,5000},
  {"sveglia ferma, 300",State::Sveglio,100,100,none,flat,quiet,5000},
  {"stormo, 60",State::Sveglio,20,100,strokes,flat,quiet,6000},
  {"stormo, 300",State::Sveglio,100,100,strokes,flat,quiet,6000},
  {"stormo+fusa sonore, 300",State::Sveglio,100,100,strokes,flat,purr,6000},
  {"stanchi a terra, 300",State::Sveglio,100,45,none,rocking,quiet,8000},
  {"stanchi+carezza, 300",State::Sveglio,100,45,strokes,flat,quiet,6000},
  {"pasto con salti",State::Sveglio,70,100,still,flat,quiet,8000},
  {"sonno fermo, 300",State::Dorme,100,40,none,flat,quiet,9000},
  {"sonno inclinato, 60",State::Dorme,20,40,none,rocking,quiet,8000},
  {"sonno inclinato, 300",State::Dorme,100,40,none,rocking,quiet,8000},
  {"sonno caduta in fondo, 300",State::Dorme,100,40,none,abyss,quiet,12000},
  {"sonno+fusa sonore, 300",State::Dorme,100,40,strokes,flat,purr,6000},
  {"gioco, 300",State::GiocoFisico,100,90,none,flat,quiet,6000},
  {"storm, 300",State::Storm,100,90,none,flat,quiet,17000},
  {"suono casuale, 300",State::Sveglio,100,100,none,flat,ambient,6000},
  {"salvataggio, 300",State::Sveglio,100,100,none,flat,save,8000},
};
static constexpr int total=sizeof(scenes)/sizeof(scenes[0]);
struct Tally {
  uint16_t bins[120];
  uint32_t frames,worst;
  void clear(){memset(this,0,sizeof *this);}
  void add(uint32_t us){const uint32_t ms=us/1000;++bins[ms<119?ms:119];++frames;if(us>worst)worst=us;}
  int part(float q) const {uint32_t seen=0;for(int i=0;i<120;++i){seen+=bins[i];if(seen>=q*frames)return i;}return 119;}
  int over(int ms) const {int n=0;for(int i=ms;i<120;++i)n+=bins[i];return n;}
};
struct Phases {uint32_t gap,logic,save,physics,draw,copy,wait,input;};
struct Mean {uint32_t physics,draw,audio,blocks;};
static Mean sum{};
static progress::Record kept;
static int scene=-1;
static uint32_t began=0,lastStart=0,lastWrite=0;
static bool touching=false,extraDone=false;
static Tally starts;
static Tally shown;
static Phases phase{},worst{};
// Chiamata dal task video a immagine arrivata sul display.
static void presented(){
  static uint32_t before=0;
  const uint32_t t=micros();
  if(scene>=0&&before&&millis()-began>400)shown.add(t-before);
  before=t;
}
static bool on(){return scene>=0;}
static bool sound(){return on()&&(scenes[scene].extra==purr||scenes[scene].extra==ambient);}
// t è l'orario del giro di loop(): con uno più avanti il giro dopo vedrebbe il tempo tornare indietro.
static void enter(lab::Creature& c,uint32_t t){
  const Scene &s=scenes[scene];
  if(touching){c.endTouch(500);touching=false;}
  c.input.premuto=false;
  c.reset(t);
  c.core.resume(t,State::Sveglio,kept.generation?kept.generation:1,5000,3,0,0,c.input.cooldownIncontroMs);
  c.food=s.food;c.energy=s.energy;c.mood=90;c.social=60;c.chance=20261225;c.restoreWins(6);c.resting=100-s.energy;
  c.audible=false;
  if(s.state!=State::Sveglio)c.forceState(s.state);
  began=t;extraDone=false;lastStart=0;starts.clear();shown.clear();worst=Phases{};sum=Mean{};
}
static void begin(lab::Creature& c,uint32_t now){
  kept.capture(c);
  Serial.printf("[MISURA] inizio: cibo=%lu umore=%lu energia=%lu social=%lu vittorie=%lu, copia tenuta\n",
    (unsigned long)kept.food,(unsigned long)kept.mood,(unsigned long)kept.energy,(unsigned long)kept.social,(unsigned long)kept.wins);
  Serial.println("[MISURA] scena | immagini | partenze ms p50 p95 p99 max >40 >60 | a schermo p95 p99 max | stato alla fine | peggiore: intervallo = logica salvataggio disegno copia attesa ingressi (fisica nel disegno) | medie fisica disegno audio per blocco");
  scene=0;enter(c,now);
}
static void finish(lab::Creature& c,uint32_t now){
  if(touching){c.endTouch(500);touching=false;}
  c.input.premuto=false;scene=-1;
  kept.restore(c,now);
  Serial.printf("[MISURA] fine: cibo=%.0f umore=%.0f energia=%.0f social=%.0f vittorie=%d ripristinati\n",c.food,c.mood,c.energy,c.social,c.rewardDots/5);
}
// Dito e inclinazione della scena, al posto di quelli veri.
static void drive(lab::Creature& c,progress::Journal& journal,uint32_t now){
  const Scene &s=scenes[scene];
  const uint32_t t=now-began;
  if(t>=uint32_t(s.ms)){
    const Phases &w=worst;
    Serial.printf("[MISURA] %s | %lu | %d %d %d %lu.%lu %d %d | %d %d %lu.%lu | %s | %lu = %lu %lu %lu %lu %lu %lu us (fisica %lu) | %lu %lu %lu\n",s.name,(unsigned long)starts.frames,
      starts.part(.5f),starts.part(.95f),starts.part(.99f),(unsigned long)(starts.worst/1000),(unsigned long)(starts.worst%1000/100),starts.over(40),starts.over(60),
      shown.part(.95f),shown.part(.99f),(unsigned long)(shown.worst/1000),(unsigned long)(shown.worst%1000/100),
      stateName(c.core.state()),(unsigned long)w.gap,(unsigned long)w.logic,(unsigned long)w.save,(unsigned long)w.draw,(unsigned long)w.copy,(unsigned long)w.wait,(unsigned long)w.input,(unsigned long)w.physics,
      (unsigned long)(sum.physics/(starts.frames+1)),(unsigned long)(sum.draw/(starts.frames+1)),(unsigned long)(sum.blocks?sum.audio/sum.blocks:0));
    if(++scene>=total){finish(c,now);return;}
    enter(c,now);return;
  }
  const float a=t*.001f;
  c.turnRate=0;
  c.tilt=s.lean==rocking?.7f*sinf(a*1.6f):0;c.tiltY=0;
  c.facing=s.lean==abyss?(t<1500?.2f:t<9000?1.f:.2f):.3f;
  if(s.extra==save){if(!journal.phase&&millis()-lastWrite>1500){lastWrite=millis();journal.start(kept,lastWrite);}}
  if(s.extra==ambient&&!extraDone&&t>800){extraDone=true;AudioLock lock;c.playAmbient(0);}
  if(s.finger==none)return;
  if(t<600)return;
  const int x=s.finger==still?110:160+int(100*sinf(a*2.3f)),y=s.finger==still?150:120+int(65*sinf(a*3.7f+1));
  AudioLock lock;
  if(!touching&&(c.onInvitation(x,y)||c.core.state()!=s.state))return;
  if(!touching){touching=true;c.beginTouch(x,y);}
  c.moveTouch(x,y);c.input.premuto=true;
}
static void frame(uint32_t start){
  if(!on())return;
  const uint32_t t=millis()-began;
  if(lastStart&&t>400){
    phase.gap=start-lastStart;
    const uint32_t busy=phase.logic+phase.save+phase.draw+phase.copy+phase.wait;
    phase.input=phase.gap>busy?phase.gap-busy:0;
    if(phase.gap>starts.worst)worst=phase;
    starts.add(phase.gap);
  }
  lastStart=start;
  if(t>400){sum.physics+=phase.physics;sum.draw+=phase.draw;}
}
}
