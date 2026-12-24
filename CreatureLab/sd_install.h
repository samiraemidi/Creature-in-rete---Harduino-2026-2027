#pragma once
// Modalità di servizio esplicita, fuori dal gioco. Il Mac attende conferma
// di ciascun blocco prima di inviare il prossimo. Nessun percorso libero.
namespace installer {
constexpr unsigned block=2048;
inline bool receive(uint8_t *dst,unsigned len){
  uint32_t last=millis();
  while(len){
    int n=Serial.available();
    if(n>0){
      unsigned got=Serial.read(dst,unsigned(n)<len?unsigned(n):len);
      if(got>len)return false;
      dst+=got;len-=got;last=millis();
    }else{
      if(millis()-last>8000)return false;
      delay(1);
    }
  }
  return true;
}
inline bool check(const char *path,unsigned bytes,unsigned expected,uint8_t *buf){
  File f=SD.open(path,FILE_READ);
  if(!f||f.size()!=bytes)return false;
  unsigned crc=0;
  while(bytes){
    unsigned n=bytes<block?bytes:block;
    if(f.read(buf,n)!=n)return false;
    crc=esp_rom_crc32_le(crc,buf,n);
    bytes-=n;
  }
  return crc==expected;
}
inline bool put(unsigned g,unsigned id,unsigned bytes,unsigned crc,uint8_t *buf){
  if(g>=SoundCard::groups||id>=8||bytes<44||bytes>32*1024*1024)return false;
  char path[64],tmp[80];
  snprintf(path,sizeof(path),"/harduino/%s_%u.wav",SoundCard::names[g],id);
  if(SD.exists(path)){
    if(!check(path,bytes,crc,buf)){Serial.println("HX CONFLICT");return false;}
    Serial.println("HX SAME");return true;
  }
  snprintf(tmp,sizeof(tmp),"%s.%08x.part",path,esp_random());
  if(SD.exists(tmp))return false;
  File f=SD.open(tmp,FILE_WRITE);
  if(!f)return false;
  unsigned left=bytes;
  while(left){
    const unsigned n=left<block?left:block;
    Serial.println("HX NEXT");
    if(!receive(buf,n)||f.write(buf,n)!=n)break;
    left-=n;
  }
  f.close();
  if(left||!check(tmp,bytes,crc,buf)||SD.exists(path)||!SD.rename(tmp,path)){
    SD.remove(tmp);return false;
  }
  Serial.println("HX OK");
  return true;
}
inline void session(){
  if(!card.mounted){Serial.println("HX NOSD");return;}
  if(!SD.exists("/harduino")&&!SD.mkdir("/harduino")){Serial.println("HX MKDIR");return;}
  // Durante la copia nessun accesso concorrente al buffer o al bus SPI.
  {
    AudioLock lock;
    audioWanted=false;M5.Speaker.stop(0);speakerPlayed=false;
    card.track.close();
  }
  Serial.setTimeout(8000);
  Serial.printf("HX READY %llu\n",SD.totalBytes()-SD.usedBytes());
  bool done=false;
  for(;;){
    char line[64];unsigned n=0;
    for(;n+1<sizeof(line);++n){
      uint8_t c=0;
      if(!receive(&c,1)){n=0;break;}
      if(c=='\n')break;
      line[n]=char(c);
    }
    line[n]=0;
    if(!strcmp(line,"finish")){done=true;break;}
    unsigned g,id,size,crc;
    if(sscanf(line,"put %u %u %u %x",&g,&id,&size,&crc)!=4||
       !put(g,id,size,crc,reinterpret_cast<uint8_t*>(card.ring)))break;
  }
  Serial.println(done?"HX DONE":"HX STOP");
  delay(300);
  ESP.restart(); // nuova scansione e orologio di gioco azzerato dopo la copia
}
}
