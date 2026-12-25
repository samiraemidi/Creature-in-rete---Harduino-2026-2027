#pragma once
#include "creature_lab_core.h"
#include "sveglio3_pcm.h"
namespace lab {
// Suono condiviso fra CoreS3 e preview: mono PCM16 a 22050 Hz.
//
// I segnali del tempo sono intonati sulla reference sveglio3 (quella di Unisono):
// misurata in Fa minore, con il Fa a circa 354 Hz. Ogni frequenza viene portata
// alla nota più vicina della pentatonica minore di Fa (Fa La♭ Si♭ Do Mi♭), così
// interazioni, atmosfera e Storm suonano dentro la stessa armonia di Unisono.
// La risposta ai gesti usa una voce sintetica continua, indipendente dalla scala.
struct SwarmAudio {
  static constexpr int rate=22050, block=512;
  // Pentatonica minore di Fa (Fa ≈ 354 Hz), da 530 a 2832 Hz.
  static constexpr int noteCount=13;
  static float note(int i){
    static constexpr float scale[noteCount]={530.4f,630.8f,708.0f,842.0f,945.1f,1060.8f,
      1261.5f,1416.0f,1683.9f,1890.1f,2121.6f,2523.0f,2832.0f};
    return scale[i<0?0:i>=noteCount?noteCount-1:i];
  }
  static float tuned(float hz){
    float best=note(0), distance=1e9f;
    for(int i=0;i<noteCount;i++){
      const float f=note(i), d=hz>f?hz/f:f/hz;
      if(d<distance){distance=d;best=f;}
    }
    return best;
  }
  struct Bell {
    float phase[4]{}, hz=708, glide=1, edge=.25f;
    int left=0, length=1, attack=1;
  };
  Bell feedback, previous, atmosphere;
  int remaining=0, repeat=0;
  unsigned phrase=0;
  static constexpr int sampleCount=sizeof(sveglio3)/sizeof(sveglio3[0]);
  int mainCursor=0,fragment=0,fragmentLeft=0,fragmentLength=0;
  uint32_t sessionMs=0;   // tempo trascorso della sessione di Unisono
  float gather=0, swell=0, fraction=0, distanceGain=1;
  bool chewing=false;
  int nextBite=0;
  unsigned biteIndex=0;

  void newDot(int count){
    call(false,1+count%2);
  }
  // Guadagno della trama fuori da Storm e Unisono.
  float ambience=.13f;
  creature_lab::State lastState=creature_lab::State::Morto;

  // Due finestre sfalsate leggono la stessa registrazione. Il cursore
  // principale avanza sempre di un campione, anche durante una scossa.
  float bend=1, target=1, phase=512, accent=0, dry=1;
  void motion(float x,float y,bool shake){
    target=clamp(1+.26f*x-.18f*y,.67f,1.44f);
    if(shake)accent=1;
  }
  float readWindow(float offset) const {
    const float at=clamp(mainCursor+offset-512,0,sampleCount-2);
    const int n=int(at);
    return sveglio3[n]+(sveglio3[n+1]-sveglio3[n])*(at-n);
  }
  float shifted(float original){
    bend+=(target+(2.85f-target)*accent-bend)*.0025f;
    accent*=.99987f;
    const float delta=bend-1;
    const float amount=delta<0?-delta:delta;
    dry+=(clamp(1-amount*72,0,1)-dry)*.002f;
    if(dry>.9999f&&amount<.0001f){phase=512;return original;}
    phase+=delta;
    if(phase>=1024)phase-=1024;
    if(phase<0)phase+=1024;
    const float other=phase<512?phase+512:phase-512;
    const float weight=(phase<512?phase:1024-phase)/512;
    const float wet=(weight*readWindow(phase)+(1-weight)*readWindow(other))*(1/32768.f);
    return original*dry+wet*(1-dry);
  }
  static float clamp(float x,float a,float b){return x<a?a:x>b?b:x;}
  // Fino a .7 non tocca nulla; oltre piega piano verso .98, senza spigoli.
  static float softLimit(float x){
    const float a=x<0?-x:x;
    if(a<=.7f)return x;
    const float over=a-.7f,y=.7f+over*creature_lab::detail::inverse(1+over*(1/.28f));
    return x<0?-y:y;
  }
  // Lettura fra due campioni. Con un cursore a velocità variabile, prendere il
  // campione intero più vicino ne ripete o ne salta uno ogni tanto: gratta.
  static float sampled(int n,float f){
    if(n>=sampleCount)n-=sampleCount;
    const int m=n+1==sampleCount?0:n+1;
    return (sveglio3[n]+f*(sveglio3[m]-sveglio3[n]))*(1/32768.f);
  }
  void clip(int start,int length){
    fragment=start;fragmentLength=fragmentLeft=length;
  }
  float fragmentVoice(){
    if(!fragmentLeft)return 0;
    const int elapsed=fragmentLength-fragmentLeft--;
    // Frammento della reference con ingresso e coda morbidi, senza click.
    const float env=clamp(elapsed/900.f,0,1)*clamp(fragmentLeft/3600.f,0,1);
    return env*sveglio3[fragment++%sampleCount]*(1/32768.f);
  }

  // Riverbero piccolo (due comb smorzati e un allpass): code lunghe e morbide
  // per le campane. Le linee (~7 KB) sono STATICHE, condivise: Creature viene
  // copiata sullo stack (renderView, vista 'f') e con 7 KB in più lo stack di
  // loop() (8 KB) sforava, corrompendo la memoria -> crash in Speaker.end/NVS.
  static constexpr int combA=1427, combB=1777, diffusion=347;
  static inline int16_t lineA[combA]{}, lineB[combB]{}, lineC[diffusion]{};
  static inline int ia=0, ib=0, ic=0;
  static inline float dampA=0, dampB=0;
  static int16_t pcm(float x){return int16_t(clamp(x,-1,1)*32767);}
  float reverb(float x){
    const float a=lineA[ia]*(1/32768.f), b=lineB[ib]*(1/32768.f);
    dampA+=.32f*(a-dampA); dampB+=.32f*(b-dampB);   // la coda perde gli acuti
    lineA[ia]=pcm(x+.76f*dampA); if(++ia==combA)ia=0;
    lineB[ib]=pcm(x+.72f*dampB); if(++ib==combB)ib=0;
    const float s=.5f*(a+b), delayed=lineC[ic]*(1/32768.f);
    const float w=s+.5f*delayed;
    lineC[ic]=pcm(w); if(++ic==diffusion)ic=0;
    return delayed-.5f*w;
  }

  static float oscillator(float &p,float hz){
    p+=hz*(1.f/rate);
    if(p>=1)p-=1;
    return creature_lab::detail::wave(p*creature_lab::detail::Tau);
  }
  static void ring(Bell &b,float hz,float glide,float seconds,float edge){
    b=Bell{};
    b.hz=tuned(clamp(hz,500,2000));b.glide=glide;b.edge=edge;
    b.left=b.length=int(rate*clamp(seconds,.1f,1.6f));
    b.attack=int(rate*(.012f+.02f*(1-edge)));
  }
  void audition(int hz){
    ring(feedback,hz,1,.30f,.35f);
    feedback.hz=hz;                         // il bip di prova resta alla frequenza chiesta
    previous=Bell{};atmosphere=Bell{};repeat=rate;
    remaining=feedback.left;
  }
  // Pulsazione proposta e transizioni non vocali.
  void strike(float pitch,float glide,float seconds,float grit){
    const float length=clamp(seconds*2.6f,.45f,1.4f);
    clip(int(clamp(pitch*18,1100,14000)),int(rate*clamp(length*.8f,.25f,.9f)));
    previous=feedback;
    ring(feedback,780+1.9f*(pitch-150),1+(glide-1)*.15f,length,grit*.3f);
    feedback.attack=int(rate*.045f);
    remaining=feedback.left;
  }
  static float voice(Bell &b){
    if(!b.left)return 0;
    const int age=b.length-b.left;
    const float tail=float(b.left--)*creature_lab::detail::inverse(b.length), u=1-tail;
    const float f=clamp(b.hz*(1+(b.glide-1)*u*.65f),500,2000);
    const float rise=clamp(float(age)*creature_lab::detail::inverse(b.attack),0,1), onset=rise*rise*(3-2*rise);
    // Parziali armoniche (1, 2, 3) e una fondamentale appena stonata per il chorus.
    const float a=oscillator(b.phase[0],f);
    const float shimmer=oscillator(b.phase[3],f*1.004f);
    const float b2=oscillator(b.phase[1],f*2.002f);
    const float b3=f*3<4200?oscillator(b.phase[2],f*3):0;
    return onset*tail*tail*(.30f*a+.24f*shimmer+(.20f+.08f*b.edge)*b2+(.05f+.08f*b.edge)*tail*b3);
  }
  int cryLeft=0,cryLength=1;
  float throat=0,edgePhase=0,flutter=0,air=0;
  unsigned grain=73;
  bool glass=false;
  void impact(bool front){
    glass=front;cryLeft=cryLength=int(rate*(front?.42f:.33f));
    throat=edgePhase=air=0;
    clip(front?3600:7600,cryLength);
  }
  // Voce acuta ad armoniche legate alla fondamentale. La lieve scordatura
  // della seconda voce dà luce senza aggiungere rumore o subarmoniche.
  enum Inflection { pleasure, fear, hit, miss, release };
  Inflection inflection=pleasure;
  int callLeft=0,callLength=1;
  float previousVoice=0,lastVoice=0;
  float tension=0,larynx=0,vibrato=0,haloPhase=0;
  void utter(Inflection kind,int step=1){
    previousVoice=lastVoice;
    inflection=kind;
    tension=clamp(step/(kind==hit?5.f:3.f),0,1);
    const float duration=kind==release?.82f:kind==miss?.24f:kind==fear?.21f+.09f*tension:
                         kind==hit?.27f+.17f*tension:.32f+.11f*tension;
    remaining=callLeft=callLength=int(rate*duration);
    feedback=previous=Bell{};
    fragmentLeft=replyLeft=0;
  }
  void call(bool alarm,int step){utter(alarm?fear:pleasure,step);}
  void flinch(bool calm){call(!calm,1);}
  float vocal(){
    if(!callLeft){lastVoice=0;return 0;}
    const int age=callLength-callLeft--;
    const float t=float(age)/callLength,u=1-t;
    const bool peak=inflection==release, tense=inflection==fear, wrong=inflection==miss;
    const float rise=clamp(t*(peak?5.8f:tense?10.f:4.7f),0,1);
    const float arch=rise*(2-rise);
    const float opening=wrong?u*u:arch*(1-t*t*(peak?.83f:1.f));
    const float vibr=oscillator(vibrato,tense?14.f:6.f+1.6f*opening);
    const float base=peak?749:tense?718+112*tension:wrong?532:573+159*tension;
    const float hz=base+(peak?621:tense?372:wrong?327:242+101*tension)*opening
                  +vibr*(tense?28:peak?26:10)*opening;
    const float a=oscillator(larynx,hz);
    const float halo=oscillator(haloPhase,hz*1.004f+1.5f*vibr);
    const float second=2*a*a-1, third=3*a-4*a*a*a;
    const float shimmer=clamp((4180-3*hz)/600.f,0,1);
    const float voiced=.50f*a+.14f*halo+(.15f+.13f*opening)*second
                       +(.07f+.07f*opening)*shimmer*third;
    const float env=clamp(age/(rate*(tense?.007f:.012f)),0,1)*clamp(u*2.35f,0,1)
                    *(.56f+.44f*opening);
    // Una nuova sillaba può interrompere la precedente senza un salto di ampiezza.
    lastVoice=previousVoice*clamp(1-age/96.f,0,1)+env*(peak?.55f:.36f+.09f*tension)*voiced;
    return lastVoice;
  }
  float cry(){
    if(!cryLeft)return 0;
    const float t=1-float(cryLeft--)/cryLength;
    const float e=clamp(t*100,0,1)*(1-t)*(1-t);
    // Urto secco, tensione verso l'alto e discesa ruvida senza scala di note.
    grain=1664525u*grain+1013904223u;
    const float noise=float(grain>>16)*(1/32768.f)-1;
    air+=.39f*(noise-air);
    const float hz=(glass?650:510)+870*clamp(t*7,0,1)*(1-t)*(1-t)+air*90;
    const float a=oscillator(throat,hz),b=oscillator(edgePhase,1.93f*hz);
    return e*(.37f*a+.19f*b+.62f*air*clamp(1-10*t,0,1));
  }
  int replyLeft=0,replyStep=0,breathIndex=0;
  float replyPos=0,snorePhase=0,rasp=0,throatPhase=0,chewPhase=0;
  float chorusPhase=0, pressure=0;
  void comfort(int step){
    call(false,step);replyStep=step;replyLeft=rate*3/4;replyPos=1800;
    feedback=previous=Bell{};
  }
  float response(){
    if(!replyLeft)return 0;
    float t=1-float(replyLeft--)/(rate*3/4);
    replyPos+=.83f+.14f*replyStep+.24f*creature_lab::detail::wave(3.14159f*t);
    int n=int(replyPos);
    return (sveglio3[n]+(replyPos-n)*(sveglio3[n+1]-sveglio3[n]))*(1/32768.f)*
           clamp(18*t,0,1)*clamp(2-2*t,0,1)*(.28f+.08f*replyStep);
  }
  float breath(){
    // Ciclo di cinque secondi, stessa fase della luce nel sonno.
    float u=float(breathIndex)/(rate*5);
    if(++breathIndex==5*rate)breathIndex=0;
    // Due vocali morbide, con una pausa e una piccola vibrazione solo a fine respiro.
    const float a=clamp(u/.42f,0,1),b=clamp((u-.49f)/.37f,0,1);
    const float rise=4*a*(1-a),fall=4*b*(1-b);
    const float wobble=oscillator(rasp,6.1f+1.9f*a);
    const float lift=rise*rise, release=fall*fall;
    const float pitch=508+94*lift-61*b+9*release*wobble;
    const float vowel=oscillator(snorePhase,pitch);
    const float halo=oscillator(throatPhase,2.008f*pitch+5*lift);
    const float at=u*51000;
    const float grain=sampled(2200+int(at),at-int(at));
    return (.072f*lift+.046f*release*(1+.19f*wobble))*(vowel+.31f*halo)
           +(.26f*lift+.14f*release)*grain;
  }
  // Una sola voce, quattro controlli normalizzati e smussati per blocco.
  struct Needs {float food=.8f,energy=1,mood=.9f,social=.65f;} goal,level;
  float tone=0,fatiguePhase=0,stomachPhase=0,stomachPitch=0,stomachGrain=0;
  void needs(float f,float e,float m,float s){
    goal={clamp(f*.01f,0,1),clamp(e*.01f,0,1),clamp(m*.01f,0,1),clamp(s*.01f,0,1)};
  }
  float hungerVoice(float hunger){
    if(hunger<=.001f){stomachPhase=0;return 0;}
    // Due contrazioni irregolari, con estremi a zero per evitare click.
    stomachPhase+=(.118f+.23f*hunger)/rate;
    if(stomachPhase>=1)stomachPhase-=1;
    const float t=stomachPhase/(.118f+.23f*hunger);
    if(t>.72f)return 0;
    const float a=clamp(t/.43f,0,1), b=clamp((t-.46f)/.26f,0,1);
    const float env=4*a*(1-a)+2.5f*b*(1-b);
    const float folds=oscillator(stomachGrain,19-7*a+4*b);
    const float larynx=oscillator(stomachPitch,575-215*a+102*b+42*folds);
    const float body=larynx*(.72f+.28f*folds)+.33f*(2*larynx*larynx-1);
    return .145f*hunger*env*env*body;
  }
  // PAESAGGIO SONORO: due suoni rari, con brevi buchi di silenzio diversi ogni volta.
  // Sintetizzati campione per campione, senza buffer.
  // respiro: tre parziali lievemente stonate. vetro: quattro sinusoidi che ondeggiano piano.
  enum Ambient { respiro, vetro };
  static constexpr int ambientKinds=2, ambientYield=rate*6/100;
  // Mentre suonano la voce di fondo si abbassa (duck), così si sentono anche a volume basso.
  static float ambientGain(creature_lab::State s){
    return s==creature_lab::State::Dorme?.045f:s==creature_lab::State::Annoiato?.034f:s==creature_lab::State::Malato?.070f:.090f;
  }
  struct Score {int length,in,out,holes,edge,from,span,shortest,extra;};
  static const Score &score(int kind){
    static constexpr Score scores[ambientKinds]={
      {rate*45/10,rate*16/10,rate*18/10, 9,110,rate,rate*26/10,rate*15/1000,rate*55/1000},
      {rate*55/10,rate*18/10,rate*22/10,10,110,rate*13/10,rate*29/10,rate*10/1000,rate*30/1000}};
    return scores[kind];
  }
  int ambientKind=respiro,ambientLeft=0,ambientQuiet=0; // ambientQuiet>0: si sta ritirando
  int holeAt[10]{},holeFor[10]{};
  float ambientPhase[8]{};
  unsigned ambients=0;
  // Un gesto, un urto, una risposta o il pasto hanno la precedenza.
  bool busy() const {return chewing||callLeft||cryLeft||replyLeft||feedback.left||previous.left||fragmentLeft;}
  void startAmbient(int kind,uint32_t seed){
    if(!seed)seed=1;
    const auto next=[&seed]{seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;};
    const Score &s=score(kind);
    for(int k=0;k<s.holes;++k){
      holeAt[k]=s.from+int(next()%uint32_t(s.span+1));
      holeFor[k]=s.shortest+int(next()%uint32_t(s.extra+1));
    }
    for(auto &p:ambientPhase)p=0;
    // Le ondulazioni del vetro partono sfasate di un radiante l'una dall'altra.
    if(kind==vetro)for(int k=0;k<4;++k)ambientPhase[4+k]=k/creature_lab::detail::Tau;
    ambientKind=kind;ambientQuiet=0;ambientLeft=s.length;++ambients;
  }
  void yieldAmbient(){if(ambientLeft&&!ambientQuiet)ambientQuiet=ambientYield;}
  float ambient(){
    if(!ambientLeft)return 0;
    using creature_lab::detail::wave;
    using creature_lab::detail::Tau;
    const Score &s=score(ambientKind);
    const int age=s.length-ambientLeft--;
    float tone=0;
    if(ambientKind==respiro){
      const float hz=440*(1+.004f*oscillator(ambientPhase[3],.3f));
      tone=(oscillator(ambientPhase[0],hz)+.6f*oscillator(ambientPhase[1],1.503f*hz)
            +.35f*oscillator(ambientPhase[2],2.01f*hz))/1.95f;
    }else{
      static constexpr float hz[]={880,884,1322,1760},level[]={.6f,.6f,.35f,.18f},slow[]={.7f,.5f,.9f,1.3f};
      for(int k=0;k<4;++k)
        tone+=level[k]*oscillator(ambientPhase[k],hz[k])*(.6f+.4f*oscillator(ambientPhase[4+k],slow[k]));
      tone/=1.73f;
    }
    float env=1;
    if(age<s.in){const float a=wave(Tau*.25f*age/s.in);env=a*a;}
    else if(ambientLeft<s.out){const float a=wave(Tau*.25f*ambientLeft/s.out);env=a*a;}
    for(int k=0;k<s.holes;++k){
      const int in=age-holeAt[k],out=holeAt[k]+holeFor[k]-age;
      if(in<=0||out<=0)continue;
      const int edge=in<out?in:out;
      const float u=edge>=s.edge?1:float(edge)*(1/110.f);
      env*=1-u*u*(3-2*u);              // 5 ms ad angoli tondi: il buco si sente, il click no
    }
    if(ambientQuiet){
      env*=float(ambientQuiet)/ambientYield;
      if(!--ambientQuiet)ambientLeft=0;
    }
    return env*tone;
  }
  // Parte ancora da suonare, da 1 a 0.
  float ambientRest() const {return ambientLeft?float(ambientLeft)/score(ambientKind).length:0;}

  // FUSA, scelte da Claudia: "di respiro" con 100 pallini o più, "a granelli" sotto i 100.
  // Partono con la carezza e durano finché dura. Il suono si sceglie all'inizio.
  // Il respiro segue purrClock, lo stesso che gonfia e stringe lo sciame.
  enum Purr { purrBreathing, purrGrains };
  static constexpr int purrFew=100, purrTick=64;
  static constexpr float purrLevel=.27f, purrSleepLevel=.58f;
  static float purrCycle(bool asleep){return asleep?3.f:1.5f;}
  int purrKind=purrBreathing;
  bool purrOn=false,purrSoft=false,purrCut=false;
  float purrClock=0,purrGain=0;
  void startPurr(int kind,bool asleep,float clock,uint32_t seed){
    purrOn=true;purrCut=false;
    if(purrGain>0)return;                 // riprende la stessa carezza, stesso suono
    purrKind=kind;purrSoft=asleep;purrClock=purrAt=clock;purrDice=seed?seed:1;
    purrTicks=0;purrTrem=purrWait=0;purrBreath=purrBreathStep=0;
    for(auto &p:purrPhase)p=0;
    for(auto &g:grains)g=Speck{};
  }
  void stopPurr(bool now=false){purrOn=false;purrCut=now;}
  bool purring() const {return purrGain>0;}
  // x^0.2 senza libm, per 0<=x<=1.
  static float fifthRoot(float x){
    if(x<=.00001f)return 0;
    float y=.3f+.7f*x;
    for(int k=0;k<9;++k){const float y2=y*y;y-=(y2*y2*y-x)/(5*y2*y2);}
    return y;
  }
  // Una inspirazione breve e una espirazione più ampia.
  static float purrEnvelope(float p){
    using creature_lab::detail::wave;
    using creature_lab::detail::Tau;
    if(p<.42f){const float a=wave(Tau*.5f*p/.42f);return a<=0?.12f:.12f+.66f*a*fifthRoot(a);}
    const float a=wave(Tau*.5f*(p-.42f)/.58f);
    return a<=.0001f?.12f:.12f+.88f*a/__builtin_sqrtf(fifthRoot(a));
  }
  float purrSample(){
    if(!purrTicks){
      // Controlli ogni 64 campioni, uniti da una retta: nessun gradino.
      purrTicks=purrTick;
      const float span=float(purrTick)/rate;
      float drift=purrClock-purrAt;drift-=int(drift);
      if(drift>.5f)drift-=1;else if(drift<-.5f)drift+=1;
      purrAt+=span/purrCycle(purrSoft)+clamp(drift,-.1f,.1f)*.02f;
      purrAt-=int(purrAt);if(purrAt<0)purrAt+=1;
      float level=purrEnvelope(purrAt);
      if(purrKind==purrBreathing){
        const float am=clamp(.5f+.5f*oscillator(purrTrem,(purrSoft?11.f:18.f)*purrTick),0,1);
        level*=.5f+.5f*am*__builtin_sqrtf(am); // a 18 Hz, più profondo di così sembra un raschio
      }
      purrBreathStep=(level-purrBreath)/purrTick;
    }
    --purrTicks;purrBreath+=purrBreathStep;
    const float fade=purrOn?(purrSoft?.9f:.4f):purrCut?.12f:purrSoft?1.6f:.9f;
    purrGain=clamp(purrGain+(purrOn?1:-1)*creature_lab::detail::inverse(fade*rate),0,1);
    float tone=0;
    if(purrKind==purrBreathing){
      const float hz=440*(1+.004f*oscillator(purrPhase[4],.3f));
      tone=.45f*(oscillator(purrPhase[0],hz)+.5f*oscillator(purrPhase[1],1.503f*hz)
           +.45f*oscillator(purrPhase[2],2.004f*hz)+.12f*oscillator(purrPhase[3],3.005f*hz));
    }else{
      if(--purrWait<=0){
        static constexpr float notes[]={330,440,495,660,880};
        const float dense=purrSoft?14:24;
        purrWait+=rate*(.6f+.8f*dice())/dense;
        for(auto &g:grains)if(!g.left){
          g.phase=0;g.hz=notes[int(dice()*4.999f)]*(.995f+.01f*dice());
          g.size=.4f+.6f*dice();g.left=g.length=int(rate*(.030f+.040f*dice()));break;
        }
      }
      for(auto &g:grains)if(g.left){
        // Finestra di Hann: ogni granello nasce e muore a zero.
        const float u=float(g.length-g.left--)*creature_lab::detail::inverse(g.length);
        tone+=g.size*(.5f-.5f*creature_lab::detail::wave(creature_lab::detail::Tau*(u+.25f)))*oscillator(g.phase,g.hz);
      }
      tone*=.62f;
    }
    // Dissolvenza a coseno, morbida ai due estremi.
    const float soft=purrGain*purrGain*(3-2*purrGain);
    return purrLevel*(purrSoft?purrSleepLevel:1)*soft*purrBreath*tone;
  }
  struct Speck {float phase=0,hz=440,size=0;int left=0,length=1;};
  Speck grains[5];
  float purrPhase[5]{},purrAt=0,purrTrem=0,purrWait=0,purrBreath=0,purrBreathStep=0;
  int purrTicks=0;
  uint32_t purrDice=1;
  float dice(){purrDice^=purrDice<<13;purrDice^=purrDice>>17;purrDice^=purrDice<<5;return float(purrDice>>8)*(1/16777216.f);}
  // ASCOLTO GUIDATO (comando "ascolta"): una parte del suono alla volta, per capire
  // a orecchio quale gratta. Non tocca bisogni né salvataggi.
  enum Part { everything, silence, pureTone, recording, voiceOnly, purrOnly, lessBass };
  int part=everything,partCursor=0;
  float partPhase=0,thin=0,thinner=0;
  void listenTo(int which){
    part=which;joinLeft=joinLength;partPhase=thin=thinner=0;
    partCursor=rate;                      // la registrazione comincia con quasi mezzo secondo muto
  }
  float duck=1;   // quanto resta della voce di fondo sotto paesaggio e fusa

  void render(int16_t *out,creature_lab::State state,bool muted){
    using creature_lab::State;


    const bool animated=state==State::Storm||state==State::Unisono;
    const bool sick=state==State::Malato, anxious=sick||state==State::Spaventato;
    if(state!=lastState){
      joinLeft=joinLength;
      breathIndex=0;tone=0;swell=chorusPhase=pressure=0;
      if(state==State::Dorme||state==State::Morto)callLeft=replyLeft=0;
      if(anxious)atmosphere=feedback=previous=Bell{};
      if(!sick)cryLeft=0;
      mainCursor=0;fraction=0;repeat=1;phrase=0;
      if(state==State::Unisono){
        // Chi entra a metà riprende la frase e il respiro dal punto comune.
        mainCursor=int(uint64_t(sessionMs)*rate/1000%sampleCount);
        swell=float(sessionMs%2000)*.0015f;swell-=int(swell);
        chorusPhase=float(sessionMs%4000)*.00075f;chorusPhase-=int(chorusPhase);
      }
      bend=dry=1;phase=512;
      if(state!=State::Unisono)accent=0;
      if(animated){feedback=previous=atmosphere=Bell{};fragmentLeft=0;}
      lastState=state;
    }
    // Stessa registrazione, diverse altezze e articolazioni.
    static constexpr float playback[]={1,1.5f,1, .75f,.667f,1.06f,.89f,1,1,.84f,1.125f};
    const float step=playback[int(state)];
    const bool alive=state!=State::Morto&&state!=State::Nessuno&&state!=State::Nascita;
    const bool resting=state==State::Dorme;
    const float quiet=ambientGain(state);
    const float follow=.095f; // circa 230 ms a 22050 Hz
    level.food+=follow*(goal.food-level.food);
    level.energy+=follow*(goal.energy-level.energy);
    level.mood+=follow*(goal.mood-level.mood);
    level.social+=follow*(goal.social-level.social);
    float tired=alive?1-level.energy:0;
    const float hunger=alive&&!resting?clamp(1-2*level.food,0,1):0;
    const float bright=alive?level.mood:1;
    const float cutoff=.085f+.78f*bright*bright;
    const float echo=alive?.34f*level.social:0;
    for(int i=0;i<block;i++){
      float mouth=0;
      if(chewing){
        if(--nextBite<=0){++biteIndex;nextBite=rate*136/1000;chewPhase=0;}
        const float u=1-float(nextBite)/(rate*136/1000);
        const float envelope=clamp(u*14,0,1)*clamp((.76f-u)*2,0,1);
        const float h=oscillator(chewPhase,1020-550*u+30*(biteIndex%3));
        const float at=u*2450;
        mouth=envelope*(.102f*h+.50f*sampled(3300+(biteIndex%7)*815+int(at),at-int(at)));
      }else nextBite=0;
      // Il fondo non scandisce note ripetute. Le voci brevi appartengono ai gesti.
      float source=0;
      if(state!=State::Morto){
        source=sampled(mainCursor,fraction);
        if(animated)source=shifted(source);
        if(state==State::Storm){
          // Una pulsazione per ogni respiro della nube (1,5 s).
          const float tide=.5f+.5f*oscillator(swell,2.f/3);
          const float echo=sampled(mainCursor+sampleCount-3860,fraction);
          source=(.71f+.26f*tide)*source+(.17f+.20f*gather)*echo;
        }else if(state==State::Unisono){
          // Le ottave e la quinta si aprono sul battito comune a 90 bpm.
          const float beat=.5f+.5f*oscillator(swell,1.5f);
          const float crest=beat*beat*beat;
          const float arc=.5f+.5f*oscillator(chorusPhase,.75f);
          // La quinta avanza di un campione e mezzo e non torna al punto di partenza
          // con il giro della registrazione: si ritira per 50 ms prima e dopo.
          const int edge=mainCursor<sampleCount-mainCursor?mainCursor:sampleCount-mainCursor;
          const float fifth=sampled((mainCursor*3/2+2700)%sampleCount,(mainCursor&1)*.5f)*(edge<1100?edge*(1/1100.f):1.f);
          const float high=sveglio3[(mainCursor*2+5200)%sampleCount]*(1/32768.f);
          const float wide=sampled(mainCursor+sampleCount-7000,fraction);
          const float mass=(1.03f+.30f*crest)*source+(.37f+.28f*arc)*fifth+
            (.22f+.45f*crest+.19f*accent)*high+.28f*wide;
          pressure+=.08f*(mass-pressure);
          const float full=mass+.20f*(mass-pressure);
          source=full*creature_lab::detail::inverse(1+.38f*(full<0?-full:full));
        }
        // La voce stanca cede e ondeggia senza spostare il battito radio.
        const float sway=oscillator(fatiguePhase,.47f+1.24f*tired);
        float playbackStep=step;
        if(!animated)playbackStep*=1-.16f*tired+.052f*tired*tired*sway;
        source*=1-.16f*tired*(1-sway);
        if(anxious){
          const float tremor=oscillator(flutter,sick?8.7f:2.1f);
          playbackStep+=tremor*(sick?.060f:.026f);
          source*=.84f+.16f*tremor;
        }
        if(alive){
          // Risposta della stessa registrazione, 158 ms più indietro.
          source=(1-.35f*echo)*source+echo*sampled(mainCursor+sampleCount-3484,fraction);
          if(resting)source=.045f*source+breath()*(1-.12f*tired*(1-sway));
          tone+=cutoff*(source-tone);
          source=tone+(.10f+.37f*bright)*(source-tone);
          source*=(.77f+.23f*bright)*(.78f+.22f*level.food);
        }
        fraction+=playbackStep;
        mainCursor+=int(fraction);fraction-=int(fraction);
        if(mainCursor>=sampleCount)mainCursor-=sampleCount;
      }
      const float detail=.30f*voice(feedback)+.08f*voice(previous)+
                         (animated?.10f:ambience)*voice(atmosphere)+.45f*fragmentVoice();
      const float utterance=vocal();
      const float bells=detail+.8f*reverb(detail+.23f*utterance);
      const float bed=state==State::Unisono?1.12f:state==State::Storm?.76f:state==State::Annoiato?.23f:state==State::Dorme?.26f:.56f;
      float mix=distanceGain*(bed*(animated?1:.87f+ambience)*source+(animated?.36f:.75f)*bells)
               +mouth+cry()+response()+utterance*(.59f+.41f*distanceGain);
      if(resting)mix=source+.06f*detail;
      else mix+=hungerVoice(hunger)*(chewing?.12f:1.f)*(animated?.32f:1.f);
      duck+=.0004f*((purrOn?.35f:ambientLeft&&!ambientQuiet?.5f:1.f)-duck);
      mix*=duck;
      if(ambientLeft)mix+=quiet*ambient();
      const float purr=purrOn||purrGain>0?purrSample():0;
      mix+=purr;
      if(part==voiceOnly)mix=(resting?1.f:bed*(animated?1:.87f+ambience))*source;
      else if(part==purrOnly)mix=purr;
      low+=.057f*(mix-low); // passa-alto a circa 200 Hz, prima della conversione mono PCM16
      deep+=.057f*(mix-low-deep); // secondo passa-alto: l'altoparlantino non rende i bassi, li fa gracchiare
      float sound=mix-low-deep;
      if(part==silence)sound=0;
      else if(part==pureTone)sound=.11f*oscillator(partPhase,660); // picco come la voce
      else if(part==recording){
        sound=.3f*sveglio3[partCursor]*(1/32768.f);
        if(++partCursor==sampleCount)partCursor=0;
      }else if(part==lessBass){
        thin+=.133f*(sound-thin);         // altri due passa-alto, a circa 500 Hz
        thinner+=.133f*(sound-thin-thinner);
        sound-=thin+thinner;
      }
      if(joinLeft){
        // Nel nuovo stato la registrazione riparte: il salto si scioglie in 15 ms.
        if(joinLeft==joinLength)join=lastSound-sound;
        const float u=float(joinLeft--)*(1.f/joinLength);
        sound+=join*u*u*(3-2*u);
      }
      lastSound=sound;
      out[i]=muted?0:int16_t(32767*softLimit(sound));
    }
    remaining=feedback.left>callLeft?feedback.left:callLeft;
  }
  static constexpr int joinLength=rate*15/1000;
  int joinLeft=0;
  float low=0,deep=0,join=0,lastSound=0;
  void transition(creature_lab::State state){
    if(state==creature_lab::State::Dorme){fragmentLeft=0;feedback=previous=Bell{};return;}
    if(state==creature_lab::State::Malato||state==creature_lab::State::Spaventato){flinch(false);return;}
    static constexpr int notes[]={295,440,523,190,228,698,349,175,784,220,330};
    repeat=1;
    strike(notes[int(state)],state==creature_lab::State::Spaventato?.68f:1.04f,
           state==creature_lab::State::Morto?.48f:.31f,.38f);
  }
};
}
