// Arduino compila per spazio (-Os). Qui il disegno è il limite e la flash è a metà.
#pragma GCC optimize ("O2")
#include <M5Unified.h>
#include <atomic>
#include <Preferences.h>
#include "control_center.h"
#include <WiFi.h>
#include <esp_wifi.h>
#include <esp_rom_crc.h>
#include <esp_system.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
// UNISONO COMUNE: file del docente, identico in ogni progetto. Non si modifica qui.
#define UNISONO_SPECIE 5   // provvisorio, da confermare con il docente
#include "unisono_comune.h"
static lab::ControlCenter panel;

// ============================================================================
// DIAGNOSTICA SU SERIALE (115200 baud). Ogni riga ha un'etichetta fissa:
// [BOOT] [FSM] [AUDIO] [VIDEO] [STAT] [BENCH] [CMD]. Gli avvisi partono da soli;
// [STAT] si accende con 'p'; '?' elenca i comandi. Guida: DEBUG.md.
// ============================================================================
static const char* stateName(creature_lab::State s){
  static const char* names[]={"Sveglio","Gioco","Storm","Dorme","Annoiato","Spaventato",
                              "Malato","Morto","Unisono","Nessuno","Nascita"};
  const int i=int(s);
  return i>=0&&i<int(sizeof(names)/sizeof(names[0]))?names[i]:"?";
}
static constexpr uint32_t slowFrameMs=70;
static bool statsOn=false, timedReport=false;
static uint32_t reportStart=0, baseGaps=0, baseBlocks=0;
static std::atomic<uint32_t> peakPCM{0}, limitSamples{0}, audioRejected{0};
static uint32_t baseLimit=0,baseRejected=0;
struct FrameStats {
  uint32_t frames=0, updSum=0, updMax=0, drawSum=0, drawMax=0, lcdSum=0, lcdMax=0;
  void add(uint32_t upd,uint32_t draw,uint32_t lcd){
    ++frames; updSum+=upd; drawSum+=draw; lcdSum+=lcd;
    if(upd>updMax)updMax=upd; if(draw>drawMax)drawMax=draw; if(lcd>lcdMax)lcdMax=lcd;
  }
};
static FrameStats stats;
static uint32_t statsSince=0, lastSlowWarn=0, lastUnderrunWarn=0, reportedUnderruns=0;

// Audio in un task FreeRTOS dedicato (core 0): il loop() riempiva lo speaker una
// volta per giro, 46 ms di margine contro fotogrammi fino a 95 ms -> click e buchi.
// Il mutex protegge creature.audio e M5.Speaker, toccati da loop e task.
static SemaphoreHandle_t audioMutex=nullptr;
static TaskHandle_t audioHandle=nullptr;
static volatile bool audioWanted=false;
static std::atomic<uint32_t> audioBlocks{0}, audioUnderruns{0};
struct AudioLock {
  AudioLock(){xSemaphoreTake(audioMutex,portMAX_DELAY);}
  ~AudioLock(){xSemaphoreGive(audioMutex);}
};

// Display e microSD usano gli stessi fili. Mentre il display riceve un fotogramma
// dal task video, chi tocca la SD aspetta qui che i fili siano liberi.
// Ordine fisso: prima BusLock, poi AudioLock.
static SemaphoreHandle_t busFree=nullptr;
struct BusLock {
  BusLock(){if(busFree)xSemaphoreTake(busFree,portMAX_DELAY);}
  ~BusLock(){if(busFree)xSemaphoreGive(busFree);}
};

#include "audio_sd.h"
#include "progress_sd.h"
static progress::Journal journal;
static lab::Creature creature;
#include "frame_bench.h"
alignas(4) static uint16_t pixels[lab::pixelCount];
static lab::View view=lab::View::live;
static uint32_t lastFrame=0,lastImu=0,touchStart=0;
static bool pressed=false,displayReady=false,imuEnabled=true,viewDirty=true;
static bool rebirthTouch=false, manualCover=false, handPresent=false;
static uint32_t handChanged=0;

struct TiltCalibration {
  static constexpr int sampleCount=64;
  float neutralZ=0,sumZ=0;
  float anchor[3]={}, sumX=0, sumY=0, neutralX=0, neutralY=0, filteredX=0, filteredY=0, facing=0;
  int samples=0;

  void begin(){
    samples=0;
    sumX=sumY=sumZ=0;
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
      sumZ+=z;sumX+=x;
      sumY+=y;
      if(++samples==sampleCount){
        neutralZ=sumZ/sampleCount;neutralX=sumX/sampleCount;
        neutralY=sumY/sampleCount;
        Serial.printf("Neutro IMU X/Y: %.3f / %.3f g\n",neutralX,neutralY);
      }
      return;
    }

    facing+=(z-facing)*(dt/(.12f+dt)); // schermo in su = 1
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

static lab::ShakeDetector shakes; // soglie in creature.h
static bool haveGravity=false;
static float gravityX=0,gravityY=0,gravityZ=0;
static volatile uint32_t speakerAt=0;
static volatile bool speakerPlayed=false;
static Preferences settings;
static bool preferencesReady=false;
static volatile bool speakerReady=false;
static bool lastListen=false, listenKnown=false;
static int savedWins=0;
static uint32_t renderUs=0, transferUs=0, worstFrameUs=0, lastSoundRetry=0;
// Volume dell'altoparlante quando la tendina è a 100, in percentuale. Il comando
// "massimo 80" lo prova a orecchio fino al riavvio; per tenerlo si cambia qui.
static int speakerMax=100;
static uint8_t speakerVolume(int volume){return uint8_t(volume*speakerMax*255/10000);}
static void routeAudio(uint32_t now){
  // CoreS3: ES7210 e AW88298 condividono I2S1. Mai aprire RX e TX insieme.
  const bool listen=!bench::sound()&&(creature.rhythm.muted||panel.settings.volume==0||
      (handPresent&&now-handChanged>=900&&creature.core.state()==creature_lab::State::Dorme));
  if(!listenKnown||listen!=lastListen){
    listenKnown=true;lastListen=listen;
    Serial.printf("[AUDIO] %s (muto=%d volume=%d)\n",
      listen?"speaker SPENTO, microfono acceso":"speaker acceso, microfono spento",
      int(creature.rhythm.muted),panel.settings.volume);
  }
  if(listen&&speakerReady){
    AudioLock lock;
    M5.Speaker.stop();M5.Speaker.end();speakerReady=false;speakerPlayed=false;
  }
  if(!listen&&micAvailable){
    M5.Mic.end();micAvailable=micPending=false;micReady.store(false);creature.blow.raw=0;
  }
  if(now-lastSoundRetry<120)return;
  if(listen&&!micAvailable){
    lastSoundRetry=now;micAvailable=M5.Mic.begin();
    if(micAvailable)M5.Mic.setBufferReleaseCallback(nullptr,micReleased);
    else Serial.println("[AUDIO] ERRORE: M5.Mic.begin() fallito, riprovo");
  }
  if(!listen&&!speakerReady){
    lastSoundRetry=now;
    AudioLock lock;
    speakerReady=M5.Speaker.begin();
    if(speakerReady){M5.Speaker.setVolume(speakerVolume(panel.settings.volume));M5.Speaker.setChannelVolume(0,255);}
    else Serial.println("[AUDIO] ERRORE: M5.Speaker.begin() fallito, riprovo");
  }
}
// Il comando aereo spegne anche ESP-NOW: se era in sessione esce solo questa creatura.
static bool applyAirplane(bool enabled){
  if(enabled){
    unisono::ferma();
    return WiFi.mode(WIFI_OFF);
  }
  return unisono::inizia();
}

// Regola 14: si accetta sempre, si propone quando lo decide la specie.
// Nascita, energia e pausa di 4 minuti valgono solo qui.
static void requestUnisono(){
  if(!unisono::radioOk){Serial.println("Unisono: radio spenta. Invia radio on.");return;}
  if(view!=lab::View::live){Serial.println("Unisono: usa la vista live.");return;}
  if(unisono::attivo()){unisono::stampaStato();return;}
  if(unisono::puoRientrare()){unisono::rientra();return;}
  const uint32_t pause=creature.core.incontroRestante(millis(),creature.input.cooldownIncontroMs);
  if(!creature.hasHatched())Serial.println("Invito non avviato: la creatura non e' nata.");
  else if(creature.energy<=creature.input.sogliaEnergiaUnisono)
    Serial.printf("Invito non avviato: energia %.0f, serve > %d.\n",creature.energy,creature.input.sogliaEnergiaUnisono);
  else if(pause)Serial.printf("Invito non avviato: pausa di specie, ancora %lu s. Accettare resta possibile.\n",(unsigned long)(pause/1000));
  else unisono::proponi();
}
static void leaveUnisono(){
  if(unisono::attivo())unisono::esci();
  else Serial.println("Unisono: nessuna sessione in corso.");
}

static void stepWithRadio(uint32_t now){
  unisono::annStato=uint8_t(creature.core.state());
  unisono::annBisogni[0]=uint8_t(creature.food);unisono::annBisogni[1]=uint8_t(creature.energy);
  unisono::annBisogni[2]=uint8_t(creature.mood);unisono::annBisogni[3]=uint8_t(creature.social);
  unisono::annGenerazione=uint8_t(creature.core.generation());
  // Il richiamo dello Storm aspetta 5 s: apre la sessione appena c'e' qualcuno nella stanza.
  if(creature.stormPending&&!unisono::attivo()&&!unisono::inRiposo()&&unisono::vicini()>0)unisono::proponi();
  // Dito fermo per 2 s, oppure uno stato scelto a mano: esce solo questa creatura.
  if(unisono::attivo()&&(creature.wantsToLeave()||creature.input.forzaStato)){
    creature.holding=creature.unisonTouch=false;
    unisono::esci();
  }
  const double elapsed=unisono::trascorsoMs();
  creature.followSession(unisono::attivo(),elapsed>0?uint32_t(elapsed):0,1000u*unisono::durata,unisono::bpm);
  creature.update(now);
}

// Il CoreS3 usa il PMIC AXP2101. Leggere con esito I2C evita falsi 0% su errore.
static void sampleDeviceStatus(uint32_t now){
  static uint32_t previous=0;
  static bool visible=false;
  if(!panel.open&&!panel.shown&&panel.touch!=lab::ControlCenter::opening){visible=false;return;}
  if(visible&&now-previous<1000)return;
  visible=true;previous=now;
  lab::DeviceStatus reading;
  uint8_t presence=0,level=0,direction=0;
  auto &pmic=M5.Power.Axp2101;
  if(pmic.readRegister(0x00,&presence,1)){
    reading.absent=(presence&0x08)==0;
    if(!reading.absent){
      if(pmic.readRegister(0xA4,&level,1)&&level<=100)reading.percent=level;
      reading.charging=pmic.readRegister(0x01,&direction,1)&&(direction&0x60)==0x20;
    }
  }
  wifi_ap_record_t ap{};
  reading.bars=!panel.settings.airplane&&esp_wifi_sta_get_ap_info(&ap)==ESP_OK
    ?lab::DeviceStatus::signalBars(ap.rssi):0;
  panel.status=reading;
}
// In quiete il pannello copre il framebuffer. Ricomponilo solo al cambio di pixel.
static bool unchangedPanel(){

  static bool valid=false;
  if(panel.shown!=1||view!=lab::View::live){valid=false;return false;}
  const int current[]={panel.page,panel.key,panel.previewValue,int(creature.core.state()),int(panel.saveEnabled),int(panel.saveError),
    panel.page==1?int(creature.now/200):0,int(panel.settings.packed()),int(panel.touch),panel.status.percent,panel.status.bars,
    int(panel.status.charging),int(panel.status.absent),
    int(panel.flightMix*255),int(panel.dayMix*255),
    int(creature.food+.5f),int(creature.mood+.5f),int(creature.energy+.5f),int(creature.social+.5f),
    int(1.26f*panel.barLength[0]+.5f),int(1.26f*panel.barLength[1]+.5f),
    int(1.26f*panel.barLength[2]+.5f),int(1.26f*panel.barLength[3]+.5f)};
  static int last[sizeof(current)/sizeof(current[0])]{};
  const bool same=valid&&memcmp(last,current,sizeof(current))==0;
  memcpy(last,current,sizeof(current));valid=true;return same;
}
static unsigned savedSettings;
static void applyControls(const lab::DeviceSettings &before){
  auto &s=panel.settings;
  if(before.airplane!=s.airplane&&!applyAirplane(s.airplane)){
    s.airplane=before.airplane;Serial.println("Cambio radio fallito");
  }
  if(before.volume!=s.volume&&speakerReady){AudioLock lock;M5.Speaker.setVolume(speakerVolume(s.volume));}
  if(before.brightness!=s.brightness)M5.Display.setBrightness(s.backlight());
  if(!panel.captures()&&preferencesReady&&s.packed()!=savedSettings){
    if(settings.putUInt("control",s.packed()))savedSettings=s.packed();
  }
}

static void detectShake(uint32_t now,float acceleration,float strong){
  using lab::ShakeDetector;
  switch(shakes.update(now,acceleration,strong,creature.core.state()==creature_lab::State::GiocoFisico)){
    case ShakeDetector::beat: creature.gesture(lab::lightShake);break;
    case ShakeDetector::strong: creature.gesture(lab::shake);[[fallthrough]];
    case ShakeDetector::peak:
      Serial.printf("[SCOSSA] picco %.1f g oltre la gravita', %d di %d\n",strong,
        shakes.peaks?shakes.peaks:ShakeDetector::strongPeaks,ShakeDetector::strongPeaks);
      break;
    default: break;
  }
}

static void audioTask(void*){
  // Ogni invio porta 2 blocchi (46 ms): con i 2 posti della coda dello speaker il
  // margine sale da 46 a 93 ms, abbastanza per le scritture in flash (salvataggio
  // volume) e i picchi del sistema che prima davano qualche buco al cambio stato.
  constexpr int perSend=2, samples=lab::SwarmAudio::block*perSend;
  static int16_t buffers[3][samples];
  int next=0;
  bool primed=false;
  for(;;){
    bool fed=false;
    {
      AudioLock lock;
      if(audioWanted&&speakerReady){
        const size_t queued=M5.Speaker.isPlaying(0);
        if(queued<2){
          if(queued==0&&primed)++audioUnderruns;   // coda vuota mentre suonava: buco udibile
          if(creature.audio.remaining>0)speakerAt=millis();
          const uint32_t from=micros();
          for(int k=0;k<perSend;k++){
            // Fra un blocco e l'altro loop() può passare: due blocchi di fila lo fermavano 9 ms.
            if(k){xSemaphoreGive(audioMutex);vTaskDelay(1);xSemaphoreTake(audioMutex,portMAX_DELAY);}
            creature.audio.render(buffers[next]+k*lab::SwarmAudio::block,creature.core.state(),false);
          }
          bench::sum.audio+=micros()-from;bench::sum.blocks+=perSend;
          card.mix(buffers[next],samples,creature.core.state(),creature.audio.bend);
          uint32_t peak=0,limited=0;
          for(int i=0;i<samples;++i){
            const uint32_t amp=abs(int(buffers[next][i]));
            if(amp>peak)peak=amp;
            if(amp>=32111)++limited;
          }
          if(peak>peakPCM.load())peakPCM.store(peak);
          limitSamples+=limited;
          // Nel varco lo speaker può essere stato spento: playRaw lo riaccenderebbe sopra il microfono.
          if(audioWanted&&speakerReady&&M5.Speaker.playRaw(buffers[next],samples,lab::SwarmAudio::rate,false,1,0)){
            next=(next+1)%3;speakerPlayed=true;primed=true;audioBlocks+=perSend;fed=true;
          }else ++audioRejected;
        }
      }else primed=false;
    }
    if(!fed)vTaskDelay(pdMS_TO_TICKS(2));
  }
}

static const char *ambientReason(){
  switch(creature.ambientWait){
    case lab::Creature::wrongState: return "stato senza paesaggio";
    case lab::Creature::silent: return "volume a zero o altoparlante spento";
    case lab::Creature::otherSound: return "altro suono in corso";
    case lab::Creature::touching: return "dito sullo schermo";
    case lab::Creature::settling: return "stato appena cambiato";
    default: return "nessuno";
  }
}
static void syncAudio(uint32_t now){
  const bool wanted=!creature.rhythm.muted&&view==lab::View::live;
  if(!wanted&&speakerPlayed){
    AudioLock lock;
    M5.Speaker.stop(0);speakerPlayed=false;
  }
  audioWanted=wanted;
  static unsigned heardAmbients=0;
  if(creature.audio.ambients!=heardAmbients){
    heardAmbients=creature.audio.ambients;
    Serial.printf("[AUDIO] paesaggio: %s, stato=%s, prossimo fra circa %lu s\n",
      creature.audio.ambientKind==lab::SwarmAudio::respiro?"respiro interrotto":"vetro",
      stateName(creature.core.state()),(unsigned long)((creature.ambientAt-creature.now)/1000));
  }
  creature.audible=speakerReady&&panel.settings.volume>0&&wanted;
  static int heardWait=lab::Creature::counting;
  if(int(creature.ambientWait)!=heardWait){
    heardWait=creature.ambientWait;
    if(heardWait!=lab::Creature::counting)Serial.printf("[AUDIO] paesaggio rimandato: %s\n",ambientReason());
  }
  static unsigned heardCuts=0;
  if(creature.ambientCuts!=heardCuts){
    heardCuts=creature.ambientCuts;
    Serial.printf("[AUDIO] paesaggio interrotto da un gesto, riprova fra circa %ld s\n",long(int32_t(creature.ambientAt-creature.now)/1000));
  }
  static unsigned heardPurrs=0;
  if(creature.purrs!=heardPurrs){
    heardPurrs=creature.purrs;
    Serial.printf("[AUDIO] fusa %s%s, pallini=%d\n",creature.audio.purrKind==lab::SwarmAudio::purrGrains?"a granelli":"di respiro",
      creature.purrSoft?" nel sonno":"",3*int(creature.food));
  }
  if(audioUnderruns.load()!=reportedUnderruns&&now-lastUnderrunWarn>=1000){
    Serial.printf("[AUDIO] WARN flusso interrotto %lu volte (totale), stato=%s\n",
      (unsigned long)audioUnderruns.load(),stateName(creature.core.state()));
    reportedUnderruns=audioUnderruns.load();lastUnderrunWarn=now;
  }
}

static void setVolume(int volume){
  panel.settings.volume=lab::DeviceSettings::limited(volume);
  if(speakerReady){AudioLock lock;M5.Speaker.setVolume(speakerVolume(panel.settings.volume));}
  if(preferencesReady&&settings.putUInt("control",panel.settings.packed()))savedSettings=panel.settings.packed();
  Serial.printf("[CMD] volume=%d (salvato)%s\n",panel.settings.volume,
    panel.settings.volume==0?" -> speaker spento, microfono acceso":"");
}

// ASCOLTO GUIDATO: sette parti del suono, una alla volta. Se gratta anche il tono
// puro è l'altoparlante; se gratta il silenzio è elettrico; altrimenti è il nostro suono.
static constexpr uint32_t listenMs=4000, listenGapMs=700;
static int listenStep=-1, listenLast=0;
static uint32_t listenAt=0;
static bool listenGap=false;
static void stopListening(){
  if(listenStep<0)return;
  listenStep=-1;
  AudioLock lock;creature.audio.listenTo(lab::SwarmAudio::everything);creature.hidePurr();
}
static void playPart(uint32_t now){
  using A=lab::SwarmAudio;
  static constexpr struct {const char *name;int part;bool purr;} parts[]={
    {"silenzio",A::silence,false},{"tono puro",A::pureTone,false},{"registrazione originale",A::recording,false},
    {"solo voce",A::voiceOnly,false},{"solo fusa",A::purrOnly,true},{"tutto, con meno bassi",A::lessBass,true},
    {"tutto",A::everything,true}};
  const auto &p=parts[listenStep];
  bool purring=true;
  {AudioLock lock;creature.audio.listenTo(p.part);if(p.purr)purring=creature.showPurr(listenMs);}
  listenAt=now;listenGap=false;
  Serial.printf("[ASCOLTA] %d di 7: %s%s\n",listenStep+1,p.name,purring?"":" (fusa non disponibili in questo stato)");
}
static void startListening(const char *what){
  if(!strcmp(what,"stop")){stopListening();Serial.println("[ASCOLTA] fermato");return;}
  if(bench::on()||!creature.hasHatched()||!speakerReady||panel.settings.volume==0){
    Serial.println("[ASCOLTA] serve la creatura nata, il volume sopra zero e nessuna misura in corso");return;
  }
  const int n=atoi(what);
  if(*what&&(n<1||n>7)){Serial.println("[ASCOLTA] scrivi ascolta, ascolta 1 ... ascolta 7, oppure ascolta stop");return;}
  stopListening();
  listenStep=n?n-1:0;listenLast=n?n-1:6;
  playPart(millis());
}
static void serviceListening(uint32_t now){
  if(listenStep<0)return;
  if(bench::on()||!speakerReady){stopListening();return;}
  if(!listenGap&&now-listenAt>=listenMs){
    if(listenStep==listenLast){stopListening();Serial.println("[ASCOLTA] fine: quali numeri grattavano?");return;}
    listenGap=true;AudioLock lock;creature.audio.listenTo(lab::SwarmAudio::silence);
  }else if(listenGap&&now-listenAt>=listenMs+listenGapMs){++listenStep;playPart(now);}
}

static void listStates();
static void radioReport(){
  uint8_t actual=0;wifi_second_chan_t second;
  if(unisono::radioOk)esp_wifi_get_channel(&actual,&second);
  unisono::stampaStato();
  Serial.printf("[RADIO] attiva=%d aereo=%d canale=%u id=%u vicini=%d sessione=%u altri_in_sessione=%d ricevuti=%lu scartati=%lu proporre: energia=%.0f soglia=>%d pausa_ms=%lu\n",
    int(unisono::radioOk),int(panel.settings.airplane),actual,unisono::mioId,unisono::vicini(),
    unisono::attivo()?unisono::sessione:0,unisono::viciniInSessione(),
    (unsigned long)unisono::ricevuti,(unsigned long)unisono::scartati,creature.energy,creature.input.sogliaEnergiaUnisono,
    (unsigned long)creature.core.incontroRestante(millis(),creature.input.cooldownIncontroMs));
}
static void printHelp(){
  Serial.println("[CMD] sd | sd on/off | suona sveglio | k livello SD");
  Serial.println("[CMD] debug = rapporto 10 s | radio = stato ESP-NOW | radio on = attiva senza inviti");
  Serial.println("[CMD] --- comandi (Monitor seriale, 115200 baud, scrivi e premi Invio) ---");
  Serial.println("[CMD] STATI: stato sveglio | stato gioco fisico | stato storm | stato unisono | stato dorme ...");
  Serial.println("[CMD]        'stato' da solo elenca tutti gli stati");
  Serial.println("[CMD] ? aiuto | i info | p statistiche on/off | prova unisono | esci | rientra");
  Serial.println("[CMD] AUDIO: v volume 0/40/75/100 | + / - volume +-10 | 1 2 3 bip di prova | m guadagno atmosfera");
  Serial.println("[CMD] VIDEO: d diagnostica | f fotogramma confronto | l live | b cronometra il disegno");
  Serial.println("[CMD] SENSI: s IMU on/off | c calibra | o copertura | r scossa ritmica");
  Serial.println("[CMD] respiro | vetro = prova i suoni del paesaggio (di solito uno a caso ogni 1-3 minuti)");
  Serial.println("[CMD] paesaggio = quando suona il prossimo e perche' aspetta | paesaggio 10 = fra 10 s");
  Serial.println("[CMD] fusa | fusa respiro | fusa granelli | aggiungi sonno = versione lenta, stormo = dito finto (8 s)");
  Serial.println("[CMD] ascolta = sette prove di 4 s per capire che cosa gratta | ascolta 2 = solo la seconda | ascolta stop");
  Serial.println("[CMD] massimo 80 = prova un volume massimo piu' basso (da 30 a 100), fino al riavvio");
  Serial.println("[CMD] vittorie = quante sono | vittorie 14 = imposta (da 0 a 60), i bisogni non cambiano");
  Serial.println("[CMD] misura = durata di ogni fotogramma in 17 scene, due minuti, la partita non cambia");
  Serial.println("[CMD] GIOCO: g gioco | u invito Unisono | t variante Storm | e energia 75/85 | n nutrimento 0");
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
  Serial.println("Comandi a riga (Serial Monitor, 115200, invio): stato sveglio | stato unisono | stato storm | stato dorme ... | stato");
}

struct StateName { const char *name; creature_lab::State state; int storm; };
static constexpr StateName stateNames[]={
  {"sveglio",creature_lab::State::Sveglio,-1},{"sveglia",creature_lab::State::Sveglio,-1},
  {"gioco fisico",creature_lab::State::GiocoFisico,-1},{"gioco",creature_lab::State::GiocoFisico,-1},
  {"storm",creature_lab::State::Storm,-1},{"storno",creature_lab::State::Storm,-1},
  {"storm espansivo",creature_lab::State::Storm,0},{"storno espansivo",creature_lab::State::Storm,0},
  {"storm intrusivo",creature_lab::State::Storm,1},{"storno intrusivo",creature_lab::State::Storm,1},
  {"dorme",creature_lab::State::Dorme,-1},{"dormi",creature_lab::State::Dorme,-1},
  {"sonno",creature_lab::State::Dorme,-1},{"annoiato",creature_lab::State::Annoiato,-1},
  {"spaventato",creature_lab::State::Spaventato,-1},{"paura",creature_lab::State::Spaventato,-1},
  {"malato",creature_lab::State::Malato,-1},{"morto",creature_lab::State::Morto,-1},
  {"unisono",creature_lab::State::Unisono,-1},
  {"uovo",creature_lab::State::Nascita,-1},{"nascita",creature_lab::State::Nascita,-1},
};

static void listStates(){
  Serial.println("Stati: sveglio | gioco fisico | storm [espansivo|intrusivo] | dorme | annoiato |");
  Serial.println("       spaventato | malato | morto | unisono | uovo.  Esempio: stato unisono");
}

// "stato unisono", "stato storno", "stato gioco fisico"... dal Serial Monitor di Arduino IDE.
static void forceState(const char *name){
  for(const auto &entry:stateNames){
    if(strcmp(name,entry.name)!=0)continue;
    if(entry.storm>=0)creature.input.storm=entry.storm?creature_lab::StormMode::Intrusivo:creature_lab::StormMode::Espansivo;
    view=lab::View::live;viewDirty=true;
    creature.forceState(entry.state);
    Serial.printf("[CMD] stato -> %s (%s)\n",entry.name,stateName(entry.state));
    return;
  }
  Serial.printf("[CMD] stato sconosciuto: '%s'\n",name);listStates();
}

static void runKey(int key);

#include "sd_install.h"
#include "clean_sd.h"
static void runLine(char *line){
  if(!strcmp(line,"harduino-sync-v1")){BusLock bus;installer::session();return;}
  // Minuscole, spazi multipli ridotti a uno, niente spazi ai bordi.
  char clean[40];unsigned n=0;
  for(char *c=line;*c&&n+1<sizeof(clean);++c){
    const char ch=char(tolower(static_cast<unsigned char>(*c)));
    if(ch==' '||ch=='\t'){if(n&&clean[n-1]!=' ')clean[n++]=' ';}
    else clean[n++]=ch;
  }
  while(n&&clean[n-1]==' ')--n;
  clean[n]=0;
  if(!n)return;
  if(!strcmp(clean,"wav verifica")||!strcmp(clean,"wav pulisci")){
    BusLock bus;cleanAudio(!strcmp(clean,"wav pulisci"));return;
  }
  if(!strcmp(clean,"memoria")){
    Serial.printf("[VITA] SD=%d attiva=%d copia=%u errore=%d cibo=%u vittorie=%u\n",
       card.mounted,panel.saveEnabled,journal.last.seq,panel.saveError,journal.last.food,journal.last.wins);
    return;
  }
  if(!strcmp(clean,"sd")||!strcmp(clean,"sd elenco")){card.info();return;}
  if(!strcmp(clean,"sd on")||!strcmp(clean,"sd off")){
    card.enabled=!strcmp(clean,"sd on");card.manual=-1;card.info();return;
  }
  if(!strncmp(clean,"suona ",6)){
    for(int i=0;i<SoundCard::groups;++i)if(!strcmp(clean+6,SoundCard::names[i])&&card.files[i]){
      card.enabled=true;card.manual=i;card.group=-2;
      Serial.printf("[SD] selezionato %s fino al cambio stato o sd on\n",clean+6);return;
    }
    Serial.println("[SD] categoria assente, invia sd");return;
  }
  if(!strcmp(clean,"radio on")){
    if(applyAirplane(false)){
      panel.settings.airplane=false;
      if(preferencesReady&&settings.putUInt("control",panel.settings.packed()))savedSettings=panel.settings.packed();
    }else Serial.println("[RADIO] avvio ESP-NOW fallito");
    radioReport();return;
  }
  if(strcmp(clean,"radio")==0){radioReport();return;}
  if(strcmp(clean,"debug")==0){
    stats=FrameStats{};statsSince=reportStart=millis();statsOn=timedReport=true;
    baseGaps=audioUnderruns.load();baseBlocks=audioBlocks.load();
    baseLimit=limitSamples.load();baseRejected=audioRejected.load();peakPCM.store(0);
    Serial.printf("[DEBUG INIZIO] %s %s stato=%s volume=%d 320x240 PCM=22050\n",__DATE__,__TIME__,stateName(creature.core.state()),panel.settings.volume);
    radioReport();return;
  }
  if(!strcmp(clean,"k")){
    AudioLock lock;card.level=card.level<.5f?.65f:card.level<.75f?.8f:card.level<.95f?1.f:.4f;
    Serial.printf("[SD] livello %.2f\n",card.level);return;
  }
  if(n==1){runKey(clean[0]);return;}
  if(strcmp(clean,"prova unisono")==0){requestUnisono();return;}
  if(strcmp(clean,"esci")==0){leaveUnisono();return;}
  if(strcmp(clean,"rientra")==0){
    if(!unisono::rientra())Serial.println("Unisono: nessuna sessione lasciata in cui rientrare.");
    return;
  }
  if(!strcmp(clean,"respiro")||!strcmp(clean,"vetro")){
    bool started;
    {AudioLock lock;started=creature.playAmbient(*clean=='r'?lab::SwarmAudio::respiro:lab::SwarmAudio::vetro);}
    if(!started)Serial.printf("[AUDIO] suono non avviato: stato %s o altro suono in corso\n",stateName(creature.core.state()));
    return;
  }
  if(!strncmp(clean,"fusa",4)&&(!clean[4]||clean[4]==' ')){
    const int kind=strstr(clean,"respiro")?lab::SwarmAudio::purrBreathing:strstr(clean,"granelli")?lab::SwarmAudio::purrGrains:-1;
    bool shown;
    {AudioLock lock;shown=creature.showPurr(8000,kind,strstr(clean,"sonno")?1:-1);
      if(shown&&strstr(clean,"stormo"))creature.ghostUntil=creature.now+8000;}
    if(shown)Serial.println("[CMD] fusa per 8 s, i bisogni non cambiano");
    else Serial.printf("[CMD] fusa non mostrate: stato %s\n",stateName(creature.core.state()));
    return;
  }
  if(!strncmp(clean,"paesaggio",9)&&(!clean[9]||clean[9]==' ')){
    // Con un numero avvicina solo il prossimo suono: parte dal timer, come sempre.
    if(clean[9]){AudioLock lock;creature.planAmbient();creature.ambientAt=creature.now+1000*constrain(atoi(clean+10),0,300);}
    Serial.printf("[AUDIO] paesaggio: prossimo fra %ld s, attesa=%s, suonati=%u, interrotti=%u, volume=%d\n",
      long(int32_t(creature.ambientAt-creature.now)/1000),ambientReason(),creature.audio.ambients,creature.ambientCuts,panel.settings.volume);
    return;
  }
  if(!strncmp(clean,"ascolta",7)&&(!clean[7]||clean[7]==' ')){startListening(clean[7]?clean+8:"");return;}
  if(!strncmp(clean,"massimo",7)&&(!clean[7]||clean[7]==' ')){
    const int n=atoi(clean+7);
    if(n>=30&&n<=100){
      speakerMax=n;
      if(speakerReady){AudioLock lock;M5.Speaker.setVolume(speakerVolume(panel.settings.volume));}
    }else if(clean[7])Serial.println("[CMD] massimo: da 30 a 100");
    Serial.printf("[CMD] massimo=%d (fino al riavvio), volume tendina=%d\n",speakerMax,panel.settings.volume);
    return;
  }
  if(!strncmp(clean,"vittorie",8)&&(!clean[8]||clean[8]==' ')){
    if(clean[8]){
      const int wins=lab::Creature::parseWins(clean+9);
      if(wins<0){
        Serial.printf("[CMD] '%s' non va bene: scrivi un numero intero da 0 a %d, per esempio vittorie 14\n",clean+9,lab::Creature::mostWins);
        return;
      }
      if(bench::on()||!creature.hasHatched()){
        Serial.println(bench::on()?"[CMD] vittorie: aspetta la fine della misura":"[CMD] vittorie: prima la creatura deve nascere");
        return;
      }
      AudioLock lock;creature.restoreWins(wins); // la microSD salva da sola entro un paio di secondi
    }
    Serial.printf("[CMD] vittorie=%d, pallini colorati=%d, visibili ora=%d su %d\n",creature.rewardDots/5,
      creature.coloredDots(),creature.visibleColored(),3*int(creature.food));
    return;
  }
  if(!strcmp(clean,"misura")){
    if(bench::on()||view!=lab::View::live||panel.shown>0||unisono::attivo()||journal.phase)Serial.println("[MISURA] non adesso: vista live, tendina chiusa, fuori da Unisono");
    else{BusLock bus;AudioLock lock;bench::begin(creature,creature.now);}
    return;
  }
  if(strcmp(clean,"stato")==0||strcmp(clean,"stati")==0){listStates();return;}
  if(strcmp(clean,"aiuto")==0||strcmp(clean,"help")==0){printHelp();listStates();return;}
  if(strncmp(clean,"stato ",6)==0){forceState(clean+6);return;}
  Serial.printf("[CMD] comando sconosciuto: '%s' (scrivi ? per l'aiuto)\n",clean);listStates();
}

// Legge righe intere: Invio, oppure una breve pausa se il Serial Monitor e' su "No line ending".
static void readDebug(){
  static char line[40];
  static unsigned used=0;
  static uint32_t lastByte=0;
  const uint32_t now=millis();
  while(Serial.available()){
    const int c=Serial.read();lastByte=now;
    if(c=='\r'||c=='\n'){line[used]=0;if(used)runLine(line);used=0;continue;}
    if(used+1<sizeof(line))line[used++]=char(c);
  }
  if(used&&now-lastByte>80){line[used]=0;runLine(line);used=0;}
}

static void runKey(int key){
  switch(key){
    case '1': case '2': case '3': {
      const int hz=key=='1'?550:key=='2'?1000:1600;
      {AudioLock lock;creature.audio.audition(hz);}
      Serial.printf("[CMD] Prova cristallo %d Hz, 300 ms\n",hz);
      if(!speakerReady)Serial.printf("[AUDIO] WARN non si sentira': speaker spento (volume=%d muto=%d). Usa 'v'.\n",
                                     panel.settings.volume,int(creature.rhythm.muted));
      return;
    }
    case '?': printHelp();listStates();return;
    case 'p':
      timedReport=false;statsOn=!statsOn;stats=FrameStats{};statsSince=millis();
      Serial.printf("[CMD] statistiche %s\n",statsOn?"attive (una riga [STAT] al secondo)":"spente");
      return;
    case 'v': {
      const int v=panel.settings.volume;
      setVolume(v<40?40:v<75?75:v<100?100:0);
      return;
    }
    case '+': setVolume(panel.settings.volume+10);return;
    case '-': setVolume(panel.settings.volume-10);return;
    case 'm': {
      AudioLock lock;
      auto &g=creature.audio.ambience;
      g=g<.2f?.22f:g<.3f?.35f:.13f;
      Serial.printf("[CMD] guadagno atmosfera=%.2f (0.13 = predefinito)\n",g);
      return;
    }
    case 'b': {
      uint16_t *scratch=pixels; // il fotogramma successivo lo ridisegna
      volatile float sink=0;
      auto time=[](const char* what,uint32_t us,int n){
        Serial.printf("[BENCH] %-26s %8lu us%s\n",what,(unsigned long)us,n>1?" (per 10000 chiamate)":"");};
      uint32_t t=micros();
      for(int i=0;i<10000;i++)sink=sink+creature_lab::detail::wave(i*.37f);
      time("wave()",micros()-t,10000);
      t=micros();
      for(int i=0;i<10000;i++)lab::silkPixel(scratch,20+(i%280)+.3f,20+(i%200)+.6f,.4f,{45,194,163});
      time("silkPixel()",micros()-t,10000);
      t=micros();
      lab::drawMembrane(scratch,0,12.3f,5);
      time("drawMembrane (uovo)",micros()-t,1);
      for(int st=0;st<=10;st++){
        t=micros();
        creature.renderFrame(scratch,4000,creature_lab::State(st),false,false);
        char label[32];snprintf(label,sizeof(label),"renderFrame %s",stateName(creature_lab::State(st)));
        time(label,micros()-t,1);
      }
      // Il blocco si misura sul motore vero, sotto lock (avanza l'audio di 23 ms).
      static int16_t pcm[lab::SwarmAudio::block];
      t=micros();
      {AudioLock lock;creature.audio.render(pcm,creature.core.state(),false);}
      time("audio: 1 blocco (23 ms)",micros()-t,1);
      (void)sink;
      return;
    }
    case 'd': view=lab::View::diagnostic;break;
    case 'f': view=lab::View::reference;break;
    case 'l': view=lab::View::live;break;
    case 's':
      imuEnabled=!imuEnabled;
      shakes=lab::ShakeDetector{};
      haveGravity=false;
      creature.turnRate=creature.tilt=creature.tiltY=0;
      tilt.filteredX=tilt.filteredY=0;
      Serial.printf("IMU %s\n",imuEnabled?"attiva":"disattivata");
      return;
    case 'c':
      tilt.begin();
      shakes=lab::ShakeDetector{};
      haveGravity=false;
      creature.turnRate=creature.tilt=creature.tiltY=0;
      imuEnabled=true;
      Serial.println("Appoggia il CoreS3 nella posizione neutra e tienilo fermo.");
      return;
    case 'r': if(view==lab::View::live)creature.gesture(lab::lightShake);return;
    case 'g': if(view==lab::View::live)creature.gesture(lab::play);return;
    case 'u': requestUnisono();return;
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
      Serial.printf("render_us=%lu display_us=%lu max_us=%lu speaker=%d vol=%d wins=%d\n",
        (unsigned long)renderUs,(unsigned long)transferUs,(unsigned long)worstFrameUs,int(speakerReady),panel.settings.volume,savedWins);
      Serial.printf("[AUDIO] speaker=%d mic=%d muto=%d volume=%d blocchi=%lu interruzioni=%lu atmosfera=%.2f\n",
        int(speakerReady),int(micAvailable),int(creature.rhythm.muted),panel.settings.volume,
        (unsigned long)audioBlocks.load(),(unsigned long)audioUnderruns.load(),creature.audio.ambience);
      Serial.printf("[BOOT] heap libero=%lu minimo=%lu | radio=%s id=%u\n",(unsigned long)ESP.getFreeHeap(),
        (unsigned long)ESP.getMinFreeHeap(),unisono::radioOk?"attiva":"spenta",unsigned(unisono::mioId));
      Serial.printf("Soffio: mic=%d prossimita=%d raw=%.3f filtrato=%.3f IR=%u esito=%d tocchi=%d scala=%.2f\n",
                    micAvailable,proximityAvailable,creature.blow.raw,creature.blow.filtered,
                    unsigned(proximityReading),int(creature.blow.status),creature.core.cracks(),creature.shownScale);
      Serial.printf("[IMU] inclinazione=%.2f/%.2f schermo_in_su=%.2f mucchio: fermo=%d caduta=%.2f\n",creature.tilt,creature.tiltY,
        creature.facing,creature.pile.still,creature.pile.fall);
      Serial.printf("Stato=%d (%s) generazione=%lu\n",int(creature.core.state()),stateName(creature.core.state()),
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

static const char* resetReason(){
  switch(esp_reset_reason()){
    case ESP_RST_POWERON: return "accensione";
    case ESP_RST_SW: return "riavvio software";
    case ESP_RST_PANIC: return "CRASH (panic/eccezione): guarda il Backtrace prima del riavvio";
    case ESP_RST_INT_WDT: return "CRASH watchdog interrupt";
    case ESP_RST_TASK_WDT: return "CRASH watchdog task (loop bloccato)";
    case ESP_RST_WDT: return "CRASH watchdog";
    case ESP_RST_BROWNOUT: return "BROWNOUT (alimentazione insufficiente)";
    case ESP_RST_USB: return "reset da USB (caricamento/monitor)";
    default: return "altro";
  }
}

void setup(){
  auto cfg=M5.config();
  M5.begin(cfg);
  {
    // 44100 Hz è il doppio esatto dei nostri 22050. A 48000 il ricampionamento di
    // M5Unified aggiungeva toni estranei: -43 dB per una nota a 3 kHz, ora -79.
    auto speaker=M5.Speaker.config();speaker.sample_rate=44100;M5.Speaker.config(speaker);
  }
#if ARDUINO_USB_MODE && ARDUINO_USB_CDC_ON_BOOT
  // Senza un Monitor seriale che legge, ogni print bloccava il loop fino al
  // timeout (fermi di 2 s). Buffer ampio e timeout 0: il testo si perde, il gioco no.
  Serial.setTxBufferSize(4096);
  Serial.setRxBufferSize(2304);
#endif
  Serial.begin(115200);
#if ARDUINO_USB_MODE && ARDUINO_USB_CDC_ON_BOOT
  Serial.setTxTimeoutMs(0);
#endif
  Serial.println();
  Serial.printf("[BOOT] CreatureLab (Unisono radio) compilato %s %s | reset: %s\n",__DATE__,__TIME__,resetReason());
  Serial.printf("[BOOT] heap libero=%lu psram=%lu\n",(unsigned long)ESP.getFreeHeap(),(unsigned long)ESP.getFreePsram());
  audioMutex=xSemaphoreCreateMutex();
  if(!audioMutex){Serial.println("[BOOT] Memoria insufficiente per audio");return;}
  proximityAvailable=beginProximity();
  preferencesReady=settings.begin("harduino",false);
  if(preferencesReady){
    panel.settings.volume=settings.getUChar("volume",75);
    panel.settings.load(settings.getUInt("control",panel.settings.packed()));
  }
  // Aereo è una pausa per la sessione corrente. Conserva gli altri controlli.
  panel.settings.airplane=false;
  if(!applyAirplane(false))Serial.println("Unisono: radio non pronta. Riprova con radio on.");
  else Serial.printf("Unisono v2 pronto, id %u, canale 1. Comando: prova unisono\n",unisono::mioId);
  savedSettings=panel.settings.packed();
  M5.Display.setBrightness(panel.settings.backlight());
  if(M5.Mic.isRunning())M5.Mic.end();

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
  creature.chance=esp_random()|1;
  creature.reset(lastFrame);
  Serial.printf("[BOOT] impostazioni salvate: volume=%d luminosita=%d aereo=%d giorno=%d | heap=%lu\n",
    panel.settings.volume,panel.settings.brightness,int(panel.settings.airplane),int(panel.settings.light),
    (unsigned long)ESP.getFreeHeap());
  if(panel.settings.volume==0)
    Serial.println("[AUDIO] WARN volume salvato = 0: lo speaker resta SPENTO. Invia 'v' o alza VOLUME nella tendina.");
  card.begin();
  journal.begin(creature,panel,card.mounted,!preferencesReady||settings.getBool("saveSD",true),millis());
  lastFrame=lastImu=millis();
  if(xTaskCreatePinnedToCore(audioTask,"audio",4096,nullptr,3,&audioHandle,0)!=pdPASS)
    Serial.println("[AUDIO] ERRORE: task audio non creato");
  beginVideo();
  statsSince=millis();
  printHelp();
}

// Impronta su tessere 32x8. Per ogni fascia inviamo il rettangolo che contiene
// tutti i pixel cambiati, comprese le scie da cancellare. loop() copia i rettangoli
// in PSRAM e riparte a disegnare: il task video li invia nel frattempo. Il ritaglio
// di M5GFX conserva il passo sorgente di 320 pixel e lo scambio RGB565.
struct Patch {int16_t x,y,w,h;};
static constexpr int patchRows=lab::height/8;
static Patch patches[patchRows];
static int patchCount=0;
static uint16_t *screenCopy=nullptr;
static TaskHandle_t videoHandle=nullptr;
static uint32_t lastPixels=0,waitUs=0;
static std::atomic<uint32_t> sendUs{0};
static std::atomic<int> readyPatches{0}; // fasce già copiate: l'invio non le supera mai

static void sendPatches(const uint16_t *source,bool parallel){
  const uint32_t begin=micros();
  M5.Display.startWrite();
  for(int i=0;i<patchCount;++i){
    while(parallel&&readyPatches.load(std::memory_order_acquire)<=i)delayMicroseconds(20);
    const auto &p=patches[i];
    M5.Display.setClipRect(p.x,p.y,p.w,p.h);
    M5.Display.pushImage(0,p.y,lab::width,p.h,source+p.y*lab::width);
  }
  M5.Display.clearClipRect();M5.Display.endWrite();
  sendUs=micros()-begin;
  bench::presented();
}
static void videoTask(void*){
  for(;;){
    ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
    sendPatches(screenCopy,true);
    xSemaphoreGive(busFree);
  }
}
static void beginVideo(){
  busFree=xSemaphoreCreateBinary();
  if(!busFree)return;
  xSemaphoreGive(busFree);
  screenCopy=(uint16_t*)ps_malloc(sizeof(pixels));
  // Core 0, sotto la priorità dell'audio: il suono non aspetta mai il video.
  if(screenCopy&&xTaskCreatePinnedToCore(videoTask,"video",3072,nullptr,1,&videoHandle,0)!=pdPASS)videoHandle=nullptr;
  if(!videoHandle)Serial.println("[VIDEO] invio parallelo non disponibile, invio diretto");
}
static void transferFrame(){
  constexpr int w=32,h=8,cols=lab::width/w,rows=patchRows;
  static_assert(lab::width%w==0 && lab::height%h==0);
  static uint32_t marks[rows][cols]{};
  static bool first=true;
  uint8_t left[rows],right[rows];
  lastPixels=0;
  // Storm e Unisono cambiano tutto lo schermo: cercare le differenze sarebbe tempo perso.
  const auto state=creature.core.state();
  const bool whole=view==lab::View::live&&(state==creature_lab::State::Storm||state==creature_lab::State::Unisono);
  if(whole)for(int y=0;y<rows;y++){left[y]=0;right[y]=cols;}
  else for(int y=0;y<rows;y++){
    left[y]=cols;right[y]=0;
    for(int x=0;x<cols;x++){
      // Ogni passo è invertibile: un solo gruppo di pixel diverso cambia sempre l'impronta.
      uint32_t hash=0;
      for(int r=0;r<h;r++){
        const auto *line=reinterpret_cast<const uint32_t*>(pixels+(y*h+r)*lab::width+x*w);
        for(int i=0;i<w/2;++i){hash=(hash^line[i])*0x9E3779B1u;hash^=hash>>15;}
      }
      if(first||marks[y][x]!=hash){
        if(left[y]==cols)left[y]=x;
        right[y]=x+1;marks[y][x]=hash;
      }
    }
  }
  first=whole;
  // Il task video legge patches e screenCopy: si toccano solo a invio concluso.
  const uint32_t asked=micros();
  if(busFree)xSemaphoreTake(busFree,portMAX_DELAY);
  waitUs=micros()-asked;
  patchCount=0;
  for(int y=0;y<rows;){
    if(!right[y]){++y;continue;}
    const int from=y++;
    // Fasce di 32 righe al massimo, per far partire l'invio mentre si copia il resto.
    while(y<rows&&y-from<4&&left[y]==left[from]&&right[y]==right[from])++y;
    const Patch p={int16_t(left[from]*w),int16_t(from*h),int16_t(w*(right[from]-left[from])),int16_t(h*(y-from))};
    patches[patchCount++]=p;
    lastPixels+=p.w*p.h;
  }
  if(patchCount&&videoHandle){
    readyPatches.store(0,std::memory_order_relaxed);
    xTaskNotifyGive(videoHandle);
    for(int i=0;i<patchCount;++i){
      const auto &p=patches[i];
      for(int r=p.y;r<p.y+p.h;++r){
        const int at=r*lab::width+p.x;
        memcpy(screenCopy+at,pixels+at,p.w*sizeof(uint16_t));
      }
      readyPatches.store(i+1,std::memory_order_release);
    }
    return;
  }
  if(patchCount)sendPatches(pixels,false);
  if(busFree)xSemaphoreGive(busFree);
}

void loop(){
  if(!audioMutex){delay(100);return;}
  M5.update();
  readDebug();
  unisono::aggiorna();   // a ogni giro, anche fra un fotogramma e l'altro
  const uint32_t now=millis();
  routeAudio(now);
  serviceListening(now);
  sampleBlow(now,speakerPlayed&&now-speakerAt<110);
  if(view==lab::View::live){
    if(handPresent!=creature.blow.near){handPresent=creature.blow.near;handChanged=now;}
    if(imuEnabled&&now-lastImu>=10){
      const float dt=lab::Creature::clamp((now-lastImu)*.001f,0,.1f);
      lastImu=now;
      float x,y,z;
      float gx,gy,gz;
      creature.turnRate=M5.Imu.getGyro(&gx,&gy,&gz)&&fabsf(gz)>3.f
        ?lab::Creature::clamp(gz/100.f,-1.f,1.f):0.f;
      if(M5.Imu.getAccel(&x,&y,&z)){
        tilt.update(x,y,z,dt);
        // Nel sonno si segue la discesa del pannello, opposta alla X accelerometrica.
        creature.tilt=-tilt.filteredX;
        creature.tiltY=tilt.filteredY;
        creature.facing=tilt.samples==tilt.sampleCount?tilt.facing:0;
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
    if(bench::on())bench::drive(creature,journal,now);
    const bool dead=creature.core.state()==creature_lab::State::Morto;
    const auto before=panel.settings;
    static int lastX=0,lastY=0;
    if(bench::on())pressed=false; // il dito vero aspetta la fine della misura
    else if(t.isPressed()){
      lastX=t.x;lastY=t.y;
      if(!pressed){
        pressed=true;touchStart=now;
        const bool consumed=panel.down(t.x,t.y,now);
        rebirthTouch=dead||consumed;
        if(!rebirthTouch)creature.beginTouch(t.x,t.y);
      }else if(panel.captures())panel.move(t.x,t.y,now);
      if(!dead&&!rebirthTouch)creature.moveTouch(t.x,t.y);
    }else if(pressed){
      if(panel.captures())panel.up(lastX,lastY,now);
      else if(!dead&&!rebirthTouch)creature.endTouch(now-touchStart);
      pressed=false;
    }
    if(t.isPressed())handChanged=now;
    creature.input.coperto=manualCover||(!panel.open&&!panel.captures()&&handPresent&&!t.isPressed()&&now-handChanged>=900);
    if(!bench::on())creature.input.premuto=t.isPressed()&&!rebirthTouch;
    applyControls(before);
  }

  syncAudio(now);
  card.service(int(creature.core.state()),audioWanted&&speakerReady);
  if(statsOn&&now-statsSince>=1000){
    const uint32_t n=stats.frames?stats.frames:1;
    Serial.printf("[STAT] fps=%.1f stato=%s upd=%lu/%luus disegno=%lu/%luus lcd=%lu/%luus invio=%luus "
                  "audio_blocchi=%lu interruzioni=%lu vol=%d speaker=%d heap=%lu pannello=%d live=%d lcd_ultimo_pct=%u stack_libero loop=%u audio=%u video=%u\n",
      stats.frames*1000.f/(now-statsSince),stateName(creature.core.state()),
      (unsigned long)(stats.updSum/n),(unsigned long)stats.updMax,
      (unsigned long)(stats.drawSum/n),(unsigned long)stats.drawMax,
      (unsigned long)(stats.lcdSum/n),(unsigned long)stats.lcdMax,(unsigned long)sendUs.load(),
      (unsigned long)audioBlocks.load(),(unsigned long)audioUnderruns.load(),panel.settings.volume,int(speakerReady),
      (unsigned long)ESP.getFreeHeap(),int(panel.shown>=1),int(view==lab::View::live),unsigned(lastPixels*100/lab::pixelCount),unsigned(uxTaskGetStackHighWaterMark(nullptr)),
      unsigned(audioHandle?uxTaskGetStackHighWaterMark(audioHandle):0),unsigned(videoHandle?uxTaskGetStackHighWaterMark(videoHandle):0));
    stats=FrameStats{};statsSince=now;
    if(timedReport&&now-reportStart>=10000){
      statsOn=timedReport=false;
      radioReport();card.info();
      Serial.printf("[DEBUG FINE] ms=%lu blocchi=%lu interruzioni=%lu rifiuti=%lu picco_pcm=%lu/32767 campioni_limite=%lu heap_min=%lu\n",
        (unsigned long)(now-reportStart),(unsigned long)(audioBlocks.load()-baseBlocks),
        (unsigned long)(audioUnderruns.load()-baseGaps),(unsigned long)(audioRejected.load()-baseRejected),
        (unsigned long)peakPCM.load(),(unsigned long)(limitSamples.load()-baseLimit),(unsigned long)ESP.getMinFreeHeap());
    }
  }
  static uint32_t lastStackCheck=0;
  if(now-lastStackCheck>=2000){
    lastStackCheck=now;
    const unsigned freeLoop=uxTaskGetStackHighWaterMark(nullptr);
    if(freeLoop<1024)Serial.printf("[BOOT] WARN stack di loop() quasi finito: %u byte liberi (rischio crash)\n",freeLoop);
  }
  if(!displayReady||now-lastFrame<(panel.moving()||panel.open?16u:33u))return;
  // Cadenza regolare: il ritardo di un'immagine non sposta tutte le altre.
  lastFrame=now-lastFrame<66&&!panel.moving()&&!panel.open?lastFrame+33:now;
  const uint32_t beginUpdate=micros();
  bench::frame(beginUpdate);
  uint32_t logicUs=0;
  if(view==lab::View::live){
    static creature_lab::State loggedState=creature_lab::State::Nessuno;
    if(panel.resetRequested)unisono::esci();
    {AudioLock lock;panel.apply(creature);stepWithRadio(now);}
    if(panel.saveEnabled!=journal.enabled){
      journal.enabled=panel.saveEnabled;
      if(preferencesReady)settings.putBool("saveSD",panel.saveEnabled);
      journal.savedAt=now-30000;
    }
    logicUs=micros()-beginUpdate;
    if(!bench::on())journal.tick(creature,panel);
    else if(journal.phase)journal.advance(panel,now);
    bench::phase.logic=logicUs;bench::phase.save=micros()-beginUpdate-logicUs;
    panel.tick(now,creature);
    const auto state=creature.core.state();
    if(state!=loggedState){
      Serial.printf("[FSM] %s -> %s | cibo=%.0f umore=%.0f energia=%.0f social=%.0f t=%lus\n",
        stateName(loggedState),stateName(state),creature.food,creature.mood,creature.energy,creature.social,
        (unsigned long)(now/1000));
      loggedState=state;
    }
  }
  else if(!viewDirty)return;
  const uint32_t updateUs=micros()-beginUpdate;
  if(savedWins!=creature.rewardDots/5){
    savedWins=creature.rewardDots/5;

  }
  if(view==lab::View::live)sampleDeviceStatus(now);
  if(unchangedPanel())return;
  const uint32_t beginFrame=micros();
  if(view!=lab::View::live||panel.shown<1)lab::renderView(pixels,creature,view);
  if(view==lab::View::live)panel.draw(pixels,creature);
  renderUs=micros()-beginFrame;
  const uint32_t beforeTransfer=micros();
  transferFrame();
  transferUs=micros()-beforeTransfer;
  bench::phase.draw=renderUs;bench::phase.physics=creature.physicsUs;bench::phase.wait=waitUs;bench::phase.copy=transferUs-waitUs;
  if(renderUs+transferUs>worstFrameUs)worstFrameUs=renderUs+transferUs;
  stats.add(updateUs,renderUs,transferUs);
  const uint32_t frameMs=(updateUs+renderUs+transferUs)/1000;
  if(frameMs>=slowFrameMs&&now-lastSlowWarn>=1000&&now>5000){
    lastSlowWarn=now;
    Serial.printf("[VIDEO] WARN fotogramma lento %lu ms (upd %lu di cui logica %lu, disegno %lu, lcd %lu us) stato=%s\n",
      (unsigned long)frameMs,(unsigned long)updateUs,(unsigned long)logicUs,(unsigned long)renderUs,
      (unsigned long)transferUs,stateName(creature.core.state()));
  }
  if(view!=lab::View::live){
    Serial.printf("RGB565 FNV-1a: %08lx\n",static_cast<unsigned long>(lab::frameHash(pixels)));
  }
  viewDirty=false;
}
