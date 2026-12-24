#pragma once
// Elenco chiuso ricavato dal backup. Nessuna scansione distruttiva della scheda.
static void cleanAudio(bool erase){
  if(!card.mounted||!card.ring){Serial.println("[WAV] SD assente");return;}
  static const struct {const char* path;unsigned size,crc;} list[]={
    {"/harduino/affamato_0.wav",709172u,0x4a35576du},
    {"/harduino/annoiato_0.wav",4620716u,0x3ca34468u},
    {"/harduino/annoiato_2.wav",1246840u,0x713bddf3u},
    {"/harduino/dorme_0.wav",352844u,0xefd45ebau},
    {"/harduino/dorme_2.wav",166976u,0x582dc260u},
    {"/harduino/giocoso_0.wav",16427294u,0x8e2bc853u},
    {"/harduino/giocoso_2.wav",113482u,0xd43b6eafu},
    {"/harduino/malato_0.wav",442412u,0x7e22c896u},
    {"/harduino/malato_2.wav",134460u,0x3b54c87cu},
    {"/harduino/morto_0.wav",1244724u,0xda221ce4u},
    {"/harduino/salute_1.wav",5668834u,0xd345879cu},
    {"/harduino/salute_2.wav",1942208u,0xa4815759u},
    {"/harduino/spaventato_0.wav",576044u,0xfac838d6u},
    {"/harduino/spaventato_2.wav",685122u,0xa7facb64u},
    {"/harduino/sveglio_0.wav",509134u,0xc7f35625u},
    {"/harduino/sveglio_1.wav",4412460u,0xf5457e63u},
    {"/harduino/sveglio_2.wav",1532180u,0xa3ed9eddu},
    {"/harduino/unisono_0.wav",432044u,0x4bdabe16u},
    {"/harduino/unisono_2.wav",384244u,0xe79d6999u},
    {"/harduino/unisono_3.wav",333440u,0x4d22ef86u},
  };
  // Il buffer audio resta di esclusiva competenza del lettore.
  static uint8_t scratch[installer::block];
  int match=0,removed=0,skipped=0;
  for(const auto &item:list){
    if(!SD.exists(item.path))continue;
    if((card.track&&strcmp(item.path,card.current)==0)||
       !installer::check(item.path,item.size,item.crc,scratch)){
      Serial.printf("[WAV] conservato %s\n",item.path);++skipped;continue;
    }
    ++match;
    if(!erase){Serial.printf("[WAV] eliminabile %s\n",item.path);continue;}
    if(SD.remove(item.path)){
      ++removed;
      for(int g=0;g<SoundCard::groups;++g){
        const char* file=item.path+10;
        size_t n=strlen(SoundCard::names[g]);
        if(!strncmp(file,SoundCard::names[g],n)&&file[n]=='_')
          card.files[g]&=~(1u<<(file[n+1]-'0'));
      }
    }else Serial.printf("[WAV] errore %s\n",item.path);
  }
  Serial.printf("[WAV] verificati=%d eliminati=%d esclusi=%d\n",match,removed,skipped);
}
