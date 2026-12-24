#pragma once
#include <SD.h>
#include <SPI.h>
#include <atomic>

// SPI è condiviso col display: solo loop() tocca la SD. Il task audio
// consuma campioni già pronti in PSRAM, senza attendere il filesystem.
struct SoundCard {
  static constexpr unsigned capacity=32768, mask=capacity-1;
  static constexpr const char *names[]={"sveglio","giocoso","dorme","annoiato","spaventato",
    "malato","morto","unisono","affamato","salute"};
  static constexpr int groups=10;
  uint8_t files[groups]{},next[groups]{};
  bool mounted=false,enabled=true;
  int group=-1,manual=-1,lastState=-1;
  char current[48]{};
  File track;
  int16_t *ring=nullptr;
  std::atomic<unsigned> head{0},tail{0},starved{0};
  uint32_t left=0, played=0;
  float fraction=0,level=.80f,ratio=1;
  bool primed=false;
  void begin(){
    // CoreS3, come M5CoreS3/examples/Basic/sdcard.
    if(!ring)ring=(int16_t*)ps_malloc(capacity*sizeof(int16_t));
    if(!ring){Serial.println("[SD] PSRAM non disponibile, sintesi interna");return;}
    SPI.begin(36,35,37,4);
    // Dopo un riavvio la scheda può essere ancora occupata: un solo tentativo
    // farebbe ripartire la creatura dall'uovo, senza salvataggi.
    for(int attempt=0;attempt<2&&!mounted;++attempt){
      if(attempt){
        SD.end();
        M5.Power.Axp2101.setALDO4(0);delay(120);      // alimentazione della microSD
        M5.Power.Axp2101.setALDO4(3300);delay(150);
      }
      mounted=SD.begin(4,SPI,25000000);
    }
    if(!mounted){Serial.println("[SD] assente, sintesi interna");return;}
    if(!SD.exists("/harduino"))SD.mkdir("/harduino");
    File dir=SD.open("/harduino");
    if(!dir||!dir.isDirectory()){Serial.println("[SD] manca /harduino");return;}
    for(File f=dir.openNextFile();f;f=dir.openNextFile()){
      if(f.isDirectory())continue;
      for(int g=0;g<groups;g++){
        const char *n=f.name();
        const int len=strlen(names[g]);
        if(!strncasecmp(n,names[g],len)&&n[len]=='_'&&n[len+1]>='0'&&n[len+1]<='7'&&!strcasecmp(n+len+2,".wav"))
          files[g]|=1u<<(n[len+1]-'0');
      }
    }
    info();
  }
  void info(){
    Serial.printf("[SD] montata=%d attiva=%d livello=%.2f corrente=%s vuoti=%u\n",
      mounted,enabled,level,*current?current:"-",starved.load());
    for(int g=0;g<groups;g++)if(files[g])Serial.printf("[SD] %s %d file\n",names[g],__builtin_popcount(files[g]));
  }
  static uint32_t le(const uint8_t *b){return b[0]|(b[1]<<8)|(b[2]<<16)|(uint32_t(b[3])<<24);}
  bool openTrack(){
    if(group<0)return false;
    if(!files[group])return false;
    while(!(files[group]&(1u<<next[group])))next[group]=(next[group]+1)%8;
    const unsigned id=next[group];next[group]=(id+1)%8;
    snprintf(current,sizeof current,"/harduino/%s_%u.wav",names[group],id);
    track=SD.open(current,FILE_READ);
    uint8_t h[16];bool valid=false;
    if(track && track.read(h,12)==12 && !memcmp(h,"RIFF",4)&&!memcmp(h+8,"WAVE",4)){
      for(int k=0;k<32&&track.read(h,8)==8;++k){
        const uint32_t size=le(h+4),start=track.position();
        if(size>track.size()-start)break;
        if(!memcmp(h,"fmt ",4)&&size>=16&&track.read(h,16)==16)
          valid=le(h)==0x10001&&le(h+4)==22050&&h[14]==16&&h[15]==0;
        else if(valid&&!memcmp(h,"data",4)&&size>=4&&!(size&1)){
          left=size/2;played=0;
          Serial.printf("[SD] %s %.1f s\n",current,left/22050.f);return true;
        }
        if(!track.seek(start+size+(size&1)))break;
      }
    }
    Serial.printf("[SD] file non leggibile o formato errato %s\n",current);
    files[group]&=~(1u<<id);track.close();current[0]=0;return false;
  }
  void service(int state,bool live){
    if(!mounted)return;
    if(state!=lastState){manual=-1;lastState=state;}
    // La SD resta disponibile per l’ascolto manuale. Nessun WAV automatico.
    const int goal=enabled&&live?manual:-1;
    if(goal!=group){
      BusLock bus;
      track.close();left=0;current[0]=0;
      AudioLock lock;group=goal;head=tail=0;fraction=0;ratio=1;primed=false;
    }
    if(group<0||!files[group])return;
    const unsigned end=head.load(),queued=end-tail.load();
    if(queued>capacity/2)return;
    BusLock bus;
    if(!left && !openTrack())return;
    unsigned n=capacity-(end&mask);
    if(n>4096)n=4096;
    if(n>left)n=left;
    int16_t *dst=ring+(end&mask);
    if(track.read((uint8_t*)dst,2*n)!=2*n){
      Serial.println("[SD] lettura interrotta, sintesi interna");
      track.close();left=0;enabled=false;return;
    }
    // Rampe di circa 10 ms alle estremità di ogni WAV.
    for(unsigned i=0;i<n;++i){
      unsigned edge=played+i<left-i?played+i:left-i;
      if(edge<220)dst[i]=int(dst[i])*int(edge)/220;
    }
    head.store(end+n);played+=n;left-=n;
    if(!left)track.close();
  }
  void mix(int16_t *buf,int n,creature_lab::State state,float bend){
    unsigned pos=tail.load(),end=head.load();
    if(end-pos<2){if(primed){++starved;primed=false;}return;}
    const bool unison=state==creature_lab::State::Unisono;
    const float gain=level;
    primed=true;
    for(int i=0;i<n;++i){
      if(end-pos<2){++starved;primed=false;break;}
      const int a=ring[pos&mask],b=ring[(pos+1)&mask];
      const float v=(a+(b-a)*fraction)*gain;
      buf[i]=int16_t(v>32111?32111:v< -32111?-32111:v);
      ratio+=.003f*((unison?bend:1.f)-ratio);
      fraction+=ratio;
      unsigned step=unsigned(fraction);fraction-=step;
      pos+=step>end-pos?end-pos:step;
    }
    tail.store(pos);
  }
};
static SoundCard card;
