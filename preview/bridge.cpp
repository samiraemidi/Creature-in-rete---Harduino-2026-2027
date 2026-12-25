#include "../CreatureLab/control_center.h"
static lab::ControlCenter panel;

static lab::Creature& simulation(){
    static lab::Creature instance;
    return instance;
}
static uint16_t pixels[lab::pixelCount];

// Sessione radio simulata, con le regole del modulo comune: si entra da ogni stato,
// 60 s, poi 10 s di riposo in cui un nuovo invito viene ignorato.
static struct Session {
  bool active=false,rested=true;
  uint32_t start=0,ended=0,duration=60000;
  int outcome=0;                       // 1 accettato, 2 riposo
  void stop(uint32_t now){if(active){active=rested=false;ended=now;}}
  void invite(uint32_t now){
    if(active)return;
    if(!rested&&now-ended<10000){outcome=2;return;}
    active=true;start=now;outcome=1;
  }
  void follow(lab::Creature &c,uint32_t now){
    if(active&&(now-start>=duration||c.wantsToLeave()||c.input.forzaStato)){
      if(c.wantsToLeave())c.holding=c.unisonTouch=false;
      stop(now);
    }
    c.followSession(active,now-start,duration);
  }
} session;

extern "C" {
[[clang::export_name("sound_rate")]] int soundRate(){return lab::SwarmAudio::rate;}
void reset(uint32_t now){const auto length=session.duration;session={};session.duration=length;simulation().reset(now); }
[[clang::export_name("sound_block")]]
int16_t* soundBlock(){
    static int16_t samples[lab::SwarmAudio::block];
    auto &c=simulation();
    c.audio.render(samples,c.core.state(),c.rhythm.muted);
    return samples;
}
void step(uint32_t now){
  if(panel.resetRequested)session.stop(now);
  panel.apply(simulation());session.follow(simulation(),now);simulation().update(now);
}
[[clang::export_name("panel_touch")]]
int panelTouch(int action,int x,int y,uint32_t now){
  if(action==0)return panel.down(x,y,now);
  if(!panel.captures())return 0;
  if(action==1)panel.move(x,y,now);else panel.up(x,y,now,action==3);
  if(panel.resetRequested)session.stop(now);
  panel.apply(simulation());return 1;
}
[[clang::export_name("panel_status")]]
void panelStatus(int percent,int charging,int bars){
  panel.status.percent=percent;panel.status.charging=charging!=0;panel.status.bars=bars;
}
[[clang::export_name("panel_settings")]]
unsigned panelSettings(){return panel.settings.packed();}
[[clang::export_name("panel_load")]]
void panelLoad(unsigned value){panel.settings.load(value);}
[[clang::export_name("panel_frame")]]
uint16_t* panelFrame(uint32_t now){
  panel.tick(now,simulation());
  if(panel.shown<1)lab::renderView(pixels,simulation(),lab::View::live);
  panel.draw(pixels,simulation());return pixels;
}
[[clang::export_name("tap_beat")]]
void tapBeat(){simulation().gesture(lab::lightShake);}
void gesture(int e){
  if(e==lab::invite)session.invite(simulation().now);
  else if(e==12||e==13)simulation().showPurr(8000,e-12);
  else if(e>=10)simulation().playAmbient(e-10); // 10 respiro interrotto, 11 vetro
  else simulation().gesture(e);
}
[[clang::export_name("contact_at")]]
void contactAt(int x,int y){
    auto &creature=simulation();
    creature.contactX=int(lab::Creature::clamp(x,0,lab::width-1));
    creature.contactY=int(lab::Creature::clamp(y,0,lab::height-1));
    creature.beginTouch(creature.contactX,creature.contactY);
}
[[clang::export_name("move_touch")]]
void moveTouch(int x,int y){simulation().moveTouch(x,y);}
[[clang::export_name("end_touch")]]
void endTouch(uint32_t duration){simulation().endTouch(duration);}
void param(int n,float v){
    auto &creature=simulation();
    switch(n){
        case 73: creature.restoreWins(int(lab::Creature::clamp(v,0,100000)));break;
        case 0: creature.changeNeed(0,creature.food,int(v)-int(creature.food),lab::Creature::manual); break;
        case 1: creature.changeNeed(1,creature.energy,int(v)-int(creature.energy),lab::Creature::manual); break;
        case 2: creature.changeNeed(2,creature.mood,int(v)-int(creature.mood),lab::Creature::manual); break;
        case 3: creature.changeNeed(3,creature.social,int(v)-int(creature.social),lab::Creature::manual); break;
        case 4: creature.elasticity=v; break;
        case 5: creature.speed=v; break;
        case 6: creature.detail=v; break;
        case 7: creature.tilt=v; break;
        case 11: creature.tiltY=v; break;
        case 91: creature.turnRate=v; break;
        case 103: creature.facing=v; break;
        case 8: creature.form=int(v); break;
        case 90: creature.stormIndex=uint32_t(v);break;
        case 9: creature.input.premuto=v!=0; break;
        case 12: creature.blow.raw=lab::Creature::clamp(v,0,1); break;
        case 13: creature.blow.near=v!=0; break;
        case 14: creature.blow.settings.minimum=lab::Creature::clamp(v,.01f,creature.blow.settings.maximum-.01f); break;
        case 15: creature.blow.settings.maximum=lab::Creature::clamp(v,creature.blow.settings.minimum+.01f,1); break;
        case 17: creature.blow.settings.growthPerSecond=lab::Creature::clamp(v,0,.5f); break;
        case 18:
            creature.blow.settings.maxScale=lab::Creature::clamp(v,1,1.8f);
            creature.growth=lab::Creature::clamp(creature.growth,1,creature.blow.settings.maxScale);
            break;
        case 33: creature.rhythm.settings.tolerance=uint32_t(lab::Creature::clamp(v,30,450)); break;
        case 34: creature.rhythm.settings.pauseMs=uint32_t(lab::Creature::clamp(v,500,9000)); break;
        case 36: session.duration=uint32_t(lab::Creature::clamp(v,3000,60000)); break;
        case 37: creature.input.cooldownIncontroMs=uint32_t(lab::Creature::clamp(v,180000,300000)); break;
        case 38: creature.simulatedMature=v!=0; break;
        case 39: creature.rhythm.muted=v!=0; break;
        case 49: creature.input.sogliaEnergiaGioco=int(lab::Creature::clamp(v,0,100)); break;
        case 47: creature.rhythm.settings.responseMs=uint32_t(lab::Creature::clamp(v,1000,10000)); break;
        case 10: creature.input.storm=v!=0?creature_lab::StormMode::Intrusivo:creature_lab::StormMode::Espansivo; break;
    }
}
float get(int n){
    auto &creature=simulation();
    if(n>=62&&n<=65)return creature.needCause[n-62];
    if(n>=66&&n<=69)return creature.needDelta[n-66];
    if(n==71)return lab::winningBeats;
    if(n==72)return creature.invitationColor;
    if(n==70)return creature.foodClock;
    switch(n){
        case 0: return creature.food;
        case 1: return creature.energy;
        case 2: return creature.mood;
        case 3: return creature.social;
        case 4: return creature.elasticity;
        case 5: return creature.speed;
        case 6: return creature.detail;
        case 7: return creature.tilt;
        case 11: return creature.tiltY;
        case 91: return creature.turnRate;
        case 103: return creature.facing;
        case 8: return creature.form;
        case 10: return creature.input.storm==creature_lab::StormMode::Intrusivo;
        case 14: return creature.blow.settings.minimum;
        case 15: return creature.blow.settings.maximum;
        case 17: return creature.blow.settings.growthPerSecond;
        case 18: return creature.blow.settings.maxScale;
        case 19: return creature.blow.filtered;
        case 20: return int(creature.blow.status);
        case 21: return creature.core.cracks();
        case 22: return creature.shownScale;
        case 23: return int(creature.rhythm.phase);
        case 24: return int(creature.rhythm.result);
        case 25: return creature.rhythm.motif[0];
        case 26: return creature.rhythm.motif[1];
        case 27: return creature.rhythm.measured[0];
        case 28: return creature.rhythm.measured[1];
        case 29: return creature.rhythm.stage;
        case 30: return creature.rhythm.accepted;
        case 31: {
            const uint32_t elapsed=creature.now-creature.rhythm.entered;
            return creature.rhythm.phase==lab::RhythmPhase::pause&&elapsed<creature.rhythm.settings.pauseMs
                ?creature.rhythm.settings.pauseMs-elapsed:0;
        }
        case 32: return creature.rhythm.received;
        case 33: return creature.rhythm.settings.tolerance;
        case 34: return creature.rhythm.settings.pauseMs;
        case 35: return creature.input.stormMs;
        case 36: return session.duration;
        case 37: return creature.input.cooldownIncontroMs;
        case 38: return creature.simulatedMature;
        case 39: return creature.rhythm.muted;
        case 40: return creature.rhythm.hz;
        case 41: return creature.rhythm.soundSequence;
        case 42: return creature.core.incontroRestante(creature.now,creature.input.cooldownIncontroMs);
        case 43: return creature.core.ingressoUnisono();
        case 44: return session.outcome;
        case 45: return creature.germoglio;
        case 59: return creature.lastGesture;
        case 60: return creature_lab::illnessDurationMs;
        case 53: return creature.core.soothed();
        case 54: return creature_lab::Core::calmGroups;
        case 56: return creature.pokes;
        case 74: return creature.wrongTaps;
        case 81: return creature.stormPending;
        case 82: return creature.gatherAmount;
        case 76: return creature.curiosity;
        case 77: return creature.eatingAtFinger?int(creature.mealClock):-1;
        case 78: return creature.fearDistance;
        case 79: return creature_lab::illnessDurationMs-creature.core.frame(creature.now,int(creature.food)).elapsedMs;
        case 80: return creature.stormIndex;
        case 57: return creature.energyClock;
        case 58: return creature.boredomClock;
        case 93: case 94: case 95: case 96: return creature.rhythm.pattern[n-93];
        case 97: return (creature.rhythm.cueIndex+3)%4;
        case 92: return lab::Creature::moodPeriodMs;
        case 52: return creature.rewardDots;
        case 101: return creature.coloredDots();
        case 102: return creature.purr;
        case 51: return creature_lab::hatchTouches;
        case 50: return creature.rhythm.lastBeat && creature.now-creature.rhythm.lastBeat<170;
        case 46: return creature.rhythm.accentBeat+1;
        case 47: return creature.rhythm.settings.responseMs;
        case 49: return creature.input.sogliaEnergiaGioco;
        default: return 0;
    }
}
uint16_t* frame(){
    lab::renderView(pixels,simulation(),lab::View::live);
    return pixels;
}
[[clang::export_name("inspect_frame")]]
uint16_t* inspectFrame(int state,uint32_t elapsed){
    using creature_lab::State;
    if(state<int(State::Sveglio) || state>int(State::Nascita)) return frame();
    State shown=static_cast<State>(state);
    simulation().renderFrame(pixels,elapsed,shown,false,false);
    return pixels;
}
[[clang::export_name("comparison_frame")]]
uint16_t* comparisonFrame(int diagnostic){
    lab::renderView(pixels,simulation(),diagnostic?lab::View::diagnostic:lab::View::reference);
    return pixels;
}
[[clang::export_name("frame_hash")]]
uint32_t frameHash(){return lab::frameHash(pixels);}
[[clang::export_name("frame_width")]]
int frameWidth(){return lab::width;}
[[clang::export_name("frame_height")]]
int frameHeight(){return lab::height;}
[[clang::export_name("reference_ms")]]
uint32_t referenceMs(){return lab::referenceMs;}
[[clang::export_name("core_state")]]
int coreState(){return int(simulation().core.state());}
[[clang::export_name("generation")]]
uint32_t generation(){return simulation().core.generation();}
}
