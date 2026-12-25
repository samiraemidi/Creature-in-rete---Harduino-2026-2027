# Creature Lab — CoreS3 / sandbox 0.1

## Apri subito la preview
Apri `CreatureLab.html` in Chrome, Safari o Firefox moderno. Il file è autonomo: contiene il modulo WebAssembly già compilato. Non richiede connessione, server o Arduino. Prova forme, slider, pulsanti e trascinamento. La macchina a stati e la grammatica visiva sono in `CreatureLab/creature_lab_core.h`. I cursori permettono di impostare i bisogni; il gioco aumenta il nutrimento e il sonno ripristina energia.

## Modifica codice e preview live (macOS, procedura da verificare sul tuo Mac)
1. Installa Visual Studio Code, Python 3 e, se non presente, Homebrew (https://brew.sh/). Apri questa cartella in VS Code o Codex.
2. Nel terminale installa `brew install llvm lld`.
3. Se necessario, rendi LLVM e LLD visibili: `export PATH="$(brew --prefix llvm)/bin:$(brew --prefix lld)/bin:$PATH"`.
4. Dalla radice del progetto esegui `python3 preview/build.py --watch`.
5. Apri http://127.0.0.1:8765/CreatureLab.html. Salva `CreatureLab/creature_lab_core.h` o `CreatureLab/creature.h` per ricompilare automaticamente. La pagina si ricarica al completamento della build, perdendo lo stato temporaneo. In caso di errore di compilazione conserva l'ultima preview, con errore nel terminale. Ctrl+C per arrestare. Puoi usare `python3 preview/build.py` per una build singola.

Lo sketch e la preview usano la stessa macchina a stati, le stesse forme e lo stesso raster RGB565. La posa neutra della sfera è centrata a (160,120). La pagina HTML converte i pixel RGB565 in sRGB per il canvas. Il target 30 FPS va misurato sul CoreS3. Il ricaricamento del watcher riparte dallo stato iniziale.

## HARDUINO · Sciame

Il renderer C++ condiviso disegna puntini procedurali su nero. Il pallino bianco del diagramma apre la prova della bolla filamentosa. I flussi bianchi con scie pixelate di Sveglio, le derive e gli echi degli altri stati condividono lo stesso framebuffer. Il diagramma cliccabile permette di provare gli stati e **Torna al live** riprende la simulazione.

### Gioco, Unisono e soglie

1. Tocca tre volte l’uovo al centro. Scuoterlo non lo fa nascere. I pallini bianchi si disperdono per due secondi, si fermano, ricoprono i granuli sul bordo inferiore e riprendono il volo di Sveglio. Tocca il punto colorato più grande nello sciame Sveglio per entrare in **Gioco**. Il punto si sposta al centro e i bianchi si raccolgono attorno a lui.
2. Segui il cuore con un tap sul display o una scossa leggera. Il primo ritmo è regolare (1080 ms), il secondo più rapido (980 ms). Seguono accelerazioni, rallentamenti e sincopi. Dal quinto livello si alternano cinque motivi avanzati. La difficoltà avanza solo con le vittorie. Ogni battito centrato aumenta il raggio del cuore e dello sciame. Il primo gesto a tempo avvia la serie. Da quel momento un gesto fuori tempo o un battito mancato azzera la serie e lo sciame trema in rosso. Dopo 10 s di inattività torna Sveglio. Al quinto centro consecutivo lo sciame esplode soprattutto nel colore del turno, conservando tracce dei colori già acquisiti e del bianco. Fra 3 e 4,2 s si apre in una nube, dal secondo 13 al 16 ritrova il nuoto e i colori personali. Toccare lo schermo durante Storm spaventa lo sciame. Poi riprende Sveglio. Il Fuori programma si prova solo con il comando `r` o dalla preview: fuori dal gioco le scosse leggere non contano.
3. Nella preview, per Unisono usa l’invito simulato: è accettato da qualsiasi stato. Durante Unisono un tocco breve silenzia o ripristina il suono, il dito fermo per 2 s fa uscire solo questa creatura. Per la prova del Germoglio seleziona **Partner maturo simulato**, matura fino a Nirvana e completa un incontro. Il Germoglio resta registrato nella sessione e l’incontro si conclude senza impronta visiva; la persistenza dopo riavvio e lo scambio fra dispositivi richiedono il collegamento alla piattaforma.

| Parametro | Valore iniziale |
|---|---:|
| Tre tap fuori tempo consecutivi | Tremore rosso di 250 ms, poi Spaventato |
| Energia in attività / sonno | −1 ogni 60 s / +1 ogni 10 s. Risveglio a 100 |
| Ingresso in Storm | Umore +10, energia fino a −20 e nutrimento fino a −10. Il costo non porta l’energia sotto 35 né il nutrimento sotto 25 |
| Finestra del battito | ±320 ms, in anticipo o in ritardo |
| Ingresso nel gioco | Energia > 30 |
| Storm | Al quinto battito; durata 16 s |
| Unisono, accettare | Da qualsiasi stato, senza soglie; massimo 60 s, poi 10 s di riposo |
| Unisono, proporre | Energia > 80 (il richiamo dallo Storm ne è esente) e pausa di 4 min, regolabile da 3 a 5 min |

### Scelte tra tavole e sandbox precedente

| Punto | Variante adottata |
|---|---|
| Ingresso in Storm | Il core prima usava solo energia > 80. La tavola FSM mostra anche una freccia con nutrimento > 80. La prova attuale usa cinque battiti corretti consecutivi, senza ulteriori soglie al completamento. Energia > 30 avvia il gioco; il nutrimento resta nel ramo fame/malattia. |
| Nascita e durata Storm | Tre tocchi sulla membrana avviano la schiusa e il pasto prima di Sveglio. La durata iniziale di Storm è 16 s. |
| Invito, uscita e pausa | L'ingresso segue il protocollo comune v2 del corso, che supera le soglie della FSM 680:12. Energia della presentazione e pausa di 4 min restano solo per proporre. Al termine riprende lo stato precedente. |
| Malattia | Solo nutrimento ≤10. Guarigione con un pasto che riporta il valore a 11 o più. Dopo un’ora continua di malattia lo sciame muore. |
| Umore | −1 ogni 20 s fuori da sonno, gioco e Storm. Volo e scie si attenuano da 50. Sotto 20 entra in Annoiato, a zero si ferma. Il pallino del gioco resta attivo. |
| Socialità | +8 in Unisono, −1 ogni quattro giorni di esecuzione. |
| Quiete dopo Storm | Alla scadenza lo sciame torna direttamente Sveglio. |
| Fuori programma | Uso la tavola dedicata 475:2, tre scosse distanziate con ripetizione degli stessi intervalli. Una bozza in Ricerca Concept indica due secondi e un dispositivo vicino. Questa prova usa la finestra di ascolto configurabile e un solo CoreS3. |

[Tavola dei puntini](https://www.figma.com/design/uMThNVGuAmkCXapViaYS0x/ID26_Progetto-Tamagotchi?node-id=678-2) · [Ricerca Concept](https://www.figma.com/design/uMThNVGuAmkCXapViaYS0x/ID26_Progetto-Tamagotchi?node-id=302-227) · [Fuori programma](https://www.figma.com/design/uMThNVGuAmkCXapViaYS0x/ID26_Progetto-Tamagotchi?node-id=475-2) · [FSM](https://www.figma.com/design/uMThNVGuAmkCXapViaYS0x/ID26_Progetto-Tamagotchi?node-id=680-12) · [Unisono](https://www.figma.com/design/uMThNVGuAmkCXapViaYS0x/ID26_Progetto-Tamagotchi?node-id=578-3814)

## Soffio e taratura CoreS3

Alla nascita ci sono 20 punti di nutrimento e 60 pallini, il 20% della quantità. A 100 non mangia. Ogni punto vale tre pallini fino a 300. In Malato l’ultimo rimane solo. Storm disegna fino a 6144 punti usando 2048 traiettorie principali e due compagne per ciascuna. Le scie seguono le traiettorie principali. Il pasto aggiunge un punto al secondo, con morsi più rapidi e una luce estesa oltre il dito. Ogni pallino nuovo salta ad arco, come un anello di corona solare, e torna a mangiare.

I valori attuali del firmware sono fascia audio normalizzata 0,115–0,70, filtro 45 ms, qualificazione 80 ms, prossimità LTR-553 200/155 conteggi e riferimento RMS 5000. Il comando seriale **i** riporta letture di soffio e ritmo. La scossa ritmica usa l’accelerazione sui tre assi dopo aver sottratto la gravità stimata: ingresso a 0,24 g e rilascio sotto 0,12 g. Vale solo in Gioco. Negli altri stati conta solo la scossa molto forte: tre picchi in un secondo, distanti almeno 80 ms, ciascuno oltre 3 g di scostamento dal modulo di gravità. Le soglie sono in `ShakeDetector`, dentro `creature.h`, e il seriale scrive ogni picco con `[SCOSSA]`. Queste soglie di movimento e il suono vanno provati sul CoreS3 reale.

## Confrontare browser e CoreS3

Nel browser, il menu **Scala** alterna 320 × 240 pixel CSS e ingrandimento 4:3. Imposta lo zoom del browser al 100% per la prova nativa. **Griglia** e **Mirino** sono sovrapposizioni del browser ed escluderli rende il confronto visivo più diretto.

Sul CoreS3 con questo sketch, apri il **Monitor seriale** in Arduino IDE a **115200 baud**. Invia un comando alla volta.

| Comando | Funzione |
|---|---|
| `i` | Mostra scheda rilevata, rotazione, dimensioni, ritaglio, profondità e impostazione dell'ordine dei byte. Attesi rotazione 0, 320 × 240, ritaglio (0,0,320,240). |
| `d` | Mostra la vista **Diagnostica**. Controlla bordo su tutti e quattro i lati, cerchio al centro, angoli rosso/verde/blu/giallo e campioni in basso. |
| `f` | Mostra **Fotogramma di confronto**. Usa i valori iniziali, inclinazione zero, tempo fisso di 2 s e sequenza procedurale senza casualità. |
| `g` | Avvia la prova del Gioco. |
| `prova unisono` oppure `u` | Propone sul CoreS3 un Unisono, o entra in quello già in corso nella stanza. |
| `esci` / `rientra` | Uscita personale dalla sessione e rientro nella stessa sessione. |
| `o` | Attiva o rimuove la copertura simulata. In Spaventato, mantienila per 5 s. |
| `e` / `t` | Alterna energia 75/85 / variante Storm espansiva o intrusiva. Usa `g` per iniziare a giocare. |
| `n` | Porta lo sciame all’ultimo pallino. Tieni premuto per 10 secondi per guarire. |
| `l` | Torna al funzionamento live. |
| `s` | Disattiva o riattiva l'IMU, inclusa la rilevazione della scossa. Il touch resta operativo in Live. |
| `c` | Riattiva l'IMU e ricalibra il neutro. Appoggia la scheda nella posizione neutra e tienila ferma fino al messaggio di conferma. La prima calibrazione si avvia anche all'accensione. |

Seleziona la stessa vista fissa nel menu **Vista** del browser. Confronta l'hash RGB565 mostrato accanto all'anteprima con quello nel Monitor seriale. L'hash riguarda il framebuffer prima del trasferimento LCD e prima delle sovrapposizioni del browser. Su Mac nativo e WebAssembly sono risultati uguali: diagnostica `8b9b2243`, fotogramma `c4963744`. Verifica separatamente i colori sul pannello, perché illuminazione, gamma e luminosità dei due schermi influiscono sull'aspetto anche a parità di pixel.

L'analisi del codice ha individuato tre punti: rotazione 1 forzata mentre il profilo CoreS3 di M5GFX usa 0 per il pannello in orizzontale, inclinazione X grezza applicata direttamente al disegno e interpretazione dei byte RGB565 lasciata all'impostazione implicita. Il firmware ora controlla le dimensioni effettive, azzera il ritaglio e trasferisce le righe del framebuffer alle loro coordinate native, con lettura esplicita delle parole RGB565 non pre-scambiate. L'asse Y nel disegno era già fisso a 120. L'IMU poteva spostare la creatura in orizzontale; l'eventuale spostamento verticale va verificato sul pannello con `d` e `f`. In Live, la calibrazione usa 64 campioni stabili, una zona morta di 0,06 g e un filtro passa-basso con costante di 150 ms.

## Arduino IDE
Segui https://docs.m5stack.com/en/arduino/m5cores3/program per configurare il board package e le librerie M5Unified/M5GFX. Usa le versioni del docente, se fornite, e registra le versioni effettive. Apri `CreatureLab/CreatureLab.ino`, seleziona il CoreS3 e la porta USB, premi Verifica. Solo dopo una compilazione riuscita, Carica. Un tocco breve fa arretrare lo sciame. Al terzo tap in Sveglio, con intervalli fino a 800 ms, rimane in fondo. Tre carezze lo richiamano in avanti. Il comando seriale `r` simula una scossa leggera senza usare l’IMU. Uno scorrimento dà una carezza, anche in cerchio; tenere il dito fermo per due secondi da Sveglio attira i pallini intorno al contatto. In Morto, una scossa molto forte fa tornare l’uovo e ripristina i bisogni. La generazione resta in memoria fino al riavvio.

Una sessione aperta da HARDUINO dura 8 s. Per gli inviti ricevuti vale la durata annunciata dalla scheda di origine. La mano davanti al sensore di prossimità per 0,9 s attiva il sonno. Dopo il riconoscimento si può togliere la mano. Per svegliarlo prima della ricarica completa basta un tocco. La copertura si simula anche con `o` sul CoreS3 e con **Coprire** / **Sveglia lo sciame** nella preview. La soglia di prossimità per la mano va provata sul pannello reale.

## Skill
La cartella `.agents/skills/creature-lab-m5stack/` contiene la skill aggiornata. Apri questa radice come progetto in Codex e richiama `creature-lab-m5stack` oppure descrivi l'esperimento. Non è una skill installata automaticamente. La cartella è nascosta nei file manager che nascondono i dotfile.

## Collaudo
Compilazioni WebAssembly con LLVM/LLD 23.1.6 e Arduino con M5Stack ESP32 3.3.10, M5Unified 0.3.0 e M5GFX 0.3.0 riuscite. Il confronto tra pannelli dopo il caricamento rimane da effettuare. Le tre forme e la palette sono sperimentali.

## Control Center

Sul display live, in qualunque stato, trascina dai primi 14 pixel superiori verso il basso. Per chiudere trascina verso l’alto dalla maniglia inferiore. Anche un gesto breve di almeno 25 pixel completa il movimento se abbastanza veloce. Il menu intercetta il contatto per tutta la sua durata. Il tempo biologico, i sensori e l’audio continuano a funzionare.

Scorri orizzontalmente sul pannello, fuori dalle barre di luminosità e volume. I quattro punti in basso indicano la pagina.

- Nella seconda pagina tocca la barra oppure trascinala fino al valore voluto. Il valore viene applicato al rilascio, così attraversare una soglia durante il trascinamento non cambia stato. Per un singolo punto usa − o +. Scorri fuori dalle barre per cambiare pagina. Ogni riga indica il valore, il passo e quanto manca alla prossima variazione ordinaria. In Malato il conto alla rovescia di nutrimento è separato dagli urti. Un individuo si spegne a ogni contatto, il primo dopo due secondi e i successivi ogni quattro. L’ultimo rimane fino al limite di un’ora. Nutrire sospende gli urti. La soglia di guarigione è 11.
- La terza pagina permette di provare nove stati. Il tasto rosso **Nascita** apre la quarta pagina e lascia la partita attiva. Scorri verso destra per tornare indietro senza cancellare i progressi. Unisono è locale, dura 8 s e non invita altre schede. Scegliere uno stato durante una sessione radio fa uscire questa creatura. Le prove possono cambiare la partita, anche i valori necessari per entrare nello stato selezionato. La memoria attiva salva anche le modifiche tecniche.

- La quarta pagina ha un solo pulsante rosso. **Un tap su RESET cancella subito la partita** e riporta all’uovo. Lo scorrimento laterale annulla il tap. Se presente, la microSD riceve una partita nuova in entrambe le copie anche quando il salvataggio automatico è disabilitato. Attendi il messaggio `[VITA] reset verificato su entrambe le copie` prima di spegnere. Restano le impostazioni del dispositivo e i WAV.

Ogni vittoria lascia cinque pallini del colore giocato. La sequenza è arancione, giallo, verde, azzurro, rosa e viola, poi ricomincia. Il riposo segue un ordine indipendente dal colore. Se la popolazione scende, rimangono in memoria anche i premi che non trovano spazio, visibili di nuovo quando si nutre lo sciame.

### Memoria e audio su microSD

Sul CoreS3 la seconda pagina mostra Memoria microSD, attiva come impostazione iniziale. Disattivarla sospende salvataggio e ripristino senza cancellare i file. Riattivarla salva la partita in corso. Il comando seriale `memoria` indica la copia verificata più recente. Il browser non tocca la scheda.

I due file alternati `/harduino/vita0.bin` e `vita1.bin` contengono valori, timer, progressi di nascita e malattia, vittorie, colori e stadio. Il firmware salva ai cambiamenti con almeno 1,2 s fra le scritture e ogni 30 s durante la vita attiva. Le frazioni di tempo dopo l’ultimo salvataggio possono andare perse. Il tempo da spento non conta. Gioco e Storm in corso tornano a uno stato stabile al riavvio. Durante Unisono si salva lo stato sospeso.

La scheda salva i progressi. I WAV presenti restano disponibili con il comando manuale `suona <categoria>`. L’ascolto manuale sostituisce temporaneamente la voce. Il cambio di stato o `sd on` riporta al suono normale. Il firmware non crea più trame WAV all’avvio.

La colonna sinistra regola modalità aereo, modalità giorno (fondo chiaro), volume e luminosità. La luminosità minima corrisponde a 18/255 di retroilluminazione, il volume minimo silenzia lo speaker. A destra si leggono nutrimento, umore, energia e socialità. Il pigmento dei valori vitali varia continuamente verso il rosso. Volume, luminosità e modalità giorno si salvano al rilascio, in Preferences sul dispositivo e nella memoria locale del browser quando disponibile.

All’avvio la radio ESP-NOW è attiva. AEREO la sospende fino al prossimo riavvio. Il comando seriale `radio on` la riattiva e stampa il rapporto senza invitare altri dispositivi. Attivarla durante una sessione fa uscire solo questa creatura. Nella preview luminosità e modalità aereo sono simulate, il volume controlla il canale Web Audio dopo l’attivazione del suono. La diagnostica RGB565 conserva la propria palette di riferimento.

Nella barra superiore della tendina il CoreS3 mostra il campo Wi-Fi della rete associata e la percentuale letta dal suo AXP2101. Il rosso segnala una carica residua fino al 20%, il fulmine segnala la ricarica attiva. In anteprima si possono provare questi casi con “Stato dispositivo simulato”.


### Provare Unisono fra CoreS3

1. Carica lo sketch su almeno due schede vicine, in vista live e fuori dalla modalità aereo. Chi riceve può essere in qualsiasi stato, anche uovo o Morto. Solo chi propone deve essere nato, avere energia superiore a 80 e la pausa di 4 minuti conclusa.
2. Apri il Monitor seriale di una sola scheda a 115200 baud. Invia `prova unisono` oppure `u`. Le righe `# unisono` riportano ruolo e sessione, uguale su tutte le schede. Il protocollo è `CreatureLab/unisono_comune.h`, versione 2, sul canale 1 e senza router. È il file del docente, identico in ogni progetto: non si modifica qui. I dispositivi con la versione 1 sono ignorati e appaiono come `altri fw`.
3. Controlla l’ingresso entro 2 s e il ritorno allo stato precedente. Il SYNC parte subito e si ripete ogni 2 s per tutta la sessione: chi arriva a metà entra nel punto comune, se restano almeno 2 s. Se chi ha aperto esce, dopo 6 s l’orologio passa all’id più basso.
4. Per il confronto col firmware del docente usa TestSincronia v2. Prova anche l’uscita col dito fermo per 2 s, il rientro con `rientra` e la continuità dopo lo spegnimento dell’origine.

### Invitare un'altra creatura dal gioco

Dopo cinque battiti corretti, tieni un dito fermo durante Storm per 2,5 s. Lo sciame si raccoglie e cerca compagnia. Puoi sollevare il dito. Appena una creatura v2 di qualsiasi specie è nella stanza, l'Unisono si apre. L'attesa dura al massimo cinque secondi: senza nessuno vicino la raccolta si scioglie e Storm arriva al termine. Un tap breve conserva la reazione di spavento.

Il premio del gioco abilita il richiamo del mittente anche dopo il costo energetico dello Storm. La pausa di 4 minuti resta attiva per chi propone. Dopo l'incontro avviato dal gioco il mittente torna Sveglio. Il comando seriale `prova unisono` rimane disponibile per il test diretto. Nella preview scegli Storm nel diagramma, tieni premuto sul display e, quando appare l'attesa, usa **Invito a Unisono simulato** per simulare la risposta.

La voce usa la registrazione SVEGLIO 3 trasposta di un fattore 1,2. Gli otto secondi mono PCM16 a 22.050 Hz sono memorizzati in flash. Le interazioni usano frammenti, Storm li accompagna con richiami e Unisono presenta la frase intera.

## Prova di inclinazione e suono

In Arduino IDE apri Strumenti → Monitor seriale a 115200 baud. Invia `stato` per l’elenco, poi per esempio `stato sveglio`, `stato gioco fisico`, `stato storm`, `stato dorme` o `stato unisono`. Per una prova isolata di Unisono attiva prima la modalità aereo dalla tendina. Per invitare altri dispositivi usa `prova unisono` con la radio attiva.

In preview usa Gravità X e Gravità Y. Inclinazione e rotazione spostano il punto di fuga. Lo sciame in volo segue il peso con inerzia, supera di poco il punto d’arrivo e rimbalza piano sulle pareti. I pallini a terra rotolano e rimbalzano. In Storm e Unisono il suono sale verso destra e verso l’alto, scende verso sinistra e verso il basso. Una scossa alza brevemente il tono. Il movimento è locale e non cambia la durata della sessione radio.

## Carezze

Scorrere il dito, anche in cerchio, è una carezza: +1 di umore, al massimo ogni 2 s. Lo sciame risponde facendo le **fusa**: si gonfia e si stringe come un respiro, e onde ambra e rosa attraversano i pallini. Da sveglia li richiama anche in uno **stormo** che segue la traccia del dito, qualunque forma disegni, si allunga e si ricompatta. Al rilascio prosegue per inerzia e si scioglie. Nel sonno la carezza non sveglia e la ricarica passa da +1 ogni 10 s a +1 ogni 2,5 s, con fusa più lente e leggere. Un tocco breve sveglia al rilascio. Le fusa si sentono: **a granelli** con meno di 100 pallini, **di respiro** da 100 in su. Il suono si sceglie all’inizio della carezza e segue il volume della tendina. I valori del movimento sono `purrAwake` e `purrAsleep` in `creature.h`, quelli del suono sono `purrFew`, `purrLevel` e `purrSleepLevel` in `swarm_audio.h`. Dal Monitor seriale `fusa` le mostra per 8 secondi senza cambiare i bisogni; si può aggiungere `respiro`, `granelli`, `sonno` o `stormo` (un dito finto).

## Pallini stanchi

Sotto 100 di energia, tre pallini per ogni punto mancante si staccano dallo sciame, cadono da dove volano e restano a terra. Da quel momento li muove **solo la gravità**: rimbalzano, scivolano se inclini il CoreS3, si ammucchiano e si fermano. Carezza, stormo, fusa, dito e cibo non li toccano. Si rialzano solo quando l’energia risale, tre per punto, con un passaggio graduale. La regola è in `settleTired` in `creature.h`. Vale in Sveglio, Annoiato e Gioco. Spaventato, Storm, Malato, Unisono e la nascita usano invece tutto lo sciame, come prima.

## Vittorie dal Monitor seriale

`vittorie` mostra quante sono. `vittorie 14` le imposta, da 0 a 60: cinque pallini colorati per vittoria, a 60 sono tutti colorati. Cambiano anche il colore del prossimo gioco, il ritmo da imitare e il salvataggio su microSD. Nutrimento, umore, energia e socialità restano uguali. Se i pallini presenti sono meno dei colorati, gli altri arrivano mangiando. In Malato vale la regola di sempre: i colorati si perdono.

`misura` cronometra ogni immagine in 17 scene per due minuti, con una creatura provvisoria. Alla fine la partita torna com’era.

## Volume massimo dal Monitor seriale

`massimo 80` abbassa il tetto dell’altoparlante quando la tendina è a 100, da 30 a 100. Serve per cercare a orecchio il punto più forte che resta pulito. Vale fino al riavvio e non cambia il volume salvato.

## Ascolto guidato dal Monitor seriale

`ascolta` suona sette prove di 4 secondi, separate da una pausa, e scrive il numero di ognuna. `ascolta 2` ne suona una sola, `ascolta stop` ferma. Bisogni e salvataggi non cambiano.

| Numero | Che cosa suona | Se gratta |
|---|---|---|
| 1 | Silenzio, altoparlante acceso | Disturbo elettrico della scheda |
| 2 | Tono puro | Altoparlante o amplificatore |
| 3 | Registrazione originale SVEGLIO 3 | La registrazione di partenza |
| 4 | Solo voce | L’elaborazione della voce, se la 3 è pulita |
| 5 | Solo fusa | Le fusa |
| 6 | Tutto, con meno bassi | Confrontare con la 7 |
| 7 | Tutto | Se la 6 è più pulita, sono i bassi |

## Sonno e gravità

Chi dorme è un mucchio con peso, inerzia, urti e attrito. Non segue il dito e non mangia, nemmeno tenendo il dito fermo: la regola è `followsFinger` in `creature.h`. Inclinando la creatura scivola, si ammucchia contro la parete e si riversa. Con lo schermo verso l’alto un movimento fa cadere i pallini in fondo alla stanza, fino a sparire. Dopo 4 secondi di quiete, o con una carezza, riaffiorano. Il numero dei pallini e i bisogni non cambiano. Per tenerli sempre in vista metti `sleepAbyss=false` in `swarm_motion.h`; l’attesa è `sleepSurfaceS`.

## Paesaggio sonoro

Due suoni rari, **respiro interrotto** e **vetro**, sintetizzati in tempo reale. Un solo timer casuale, fra 1 e 3 minuti, ne sceglie uno. Suonano in Sveglio, Annoiato, Dorme e Malato, sotto la voce della creatura, e seguono il volume della tendina. Se c’è un altro suono aspettano, se arriva un gesto si ritirano e riprovano presto. A volume zero aspettano. Le pause sono `ambientMinMs` e `ambientMaxMs` in `creature.h`, il volume è `ambientGain` in `swarm_audio.h`. Dal Monitor seriale `respiro` e `vetro` li fanno partire subito, `paesaggio` dice quando tocca al prossimo e perché aspetta.

## Prova audio e pulizia sulla scheda

La voce principale usa SVEGLIO 3 integrato, senza riproduzione automatica dei WAV esterni. Le quattro barre hanno un effetto progressivo sul suono di fondo. Per confrontarle imposta gli altri tre valori a 80 nella seconda pagina del pannello.

| Valore | Effetto da basso ad alto |
|---|---|
| Nutrimento | Voce esile e brontolio intermittente sotto 50. Il brontolio si attenua durante il pasto e tace nel sonno. A sazietà la voce è più piena. |
| Energia | Oscillazione irregolare e tono calante a riposo, poi emissione più stabile. Il ritmo di Unisono rimane indipendente. |
| Umore | Dal timbro scuro al timbro brillante. Scende di 1 ogni 20 secondi di attività senza gioco. |
| Socialità | Dalla voce sola a una risposta ritardata di circa 158 ms alla velocità normale. |

In Storm la pressione di 2,5 s apre l’invito. Il tap breve o una scossa molto forte portano a Spaventato.

Con firmware aggiornato, dal Monitor seriale a 115200 baud invia un comando per volta. Con “wav verifica” controlli i vecchi file, con “wav pulisci” elimini solo quelli che hanno nome, dimensione e CRC32 uguali al backup originale. La verifica legge tutti i file candidati e può interrompere temporaneamente l’animazione. Il comando “sd” riepiloga i file. Restano sveglio_3.wav, ritiro_v1.wav, urto_v1.wav, i salvataggi e i file estranei o diversi. Il comando “radio” indica vicini, energia e attesa residua. “prova unisono” invia l’invito. Unisono dalla tendina rimane locale.
