# Registro prove

## Sandbox 0.1 — 27 novembre 2026
- Target confermato: CoreS3.
- Intenzione: testare pipeline a codice C++ condiviso, non definire la specie.
- Tre forme provvisorie, palette verde, parametri manuali e stimoli sintetici. Shader/raster scanline RGB565 condiviso.
- Verifica: build WASM con clang 17; Node verifica buffer non vuoto, animazione, carezza, scossa, nutrimento.
- Non verificato: Arduino, ESP32, prestazioni fisiche, installazione macOS, interfacce della piattaforma docente.
- Prossimo: ottenere file del docente e definire una prima prova formale.

## Verifica dell'ambiente — 27 novembre 2026
- Mac Apple Silicon con Python 3.9.6. HTML, template, modulo WebAssembly e ID di build corrispondono.
- Modulo WebAssembly incluso eseguito: produce pixel colorati, si anima, la carezza porta l'umore da 90 a 95, la scossa successiva a 85 e nutrire porta il nutrimento da 85 a 100.
- Ricompilazione desktop da configurare: Apple Clang rifiuta il target wasm32 e Homebrew LLVM/LLD non risultano installati.
- Compilazione firmware riuscita per M5CoreS3 con package M5Stack ESP32 3.3.10, M5Unified 0.3.0 e M5GFX 0.3.0. Nessun caricamento o test sul dispositivo.

## Anteprima live — 27 novembre 2026
- Rilevati Homebrew 7.0.16, Python Homebrew 3.15.2 (Python di sistema 3.9.6), LLVM e LLD 23.1.6.
- Avviato `preview/build.py --watch` sulla porta locale 8765 con i binari Homebrew nel PATH. Chrome ha mostrato 30 FPS host e la carezza ha portato l'umore a 95.
- Aggiornata la data di modifica del template per verificare ricompilazione e ricarica senza modificare i contenuti. Nuovo ID di build servito e umore tornato automaticamente a 90 in Chrome.

## Prova palette viola — 27 novembre 2026
- In `CreatureLab/creature.h` sostituito il colore di base #2DD2AF con #7B4DFF, il viola della palette del brief.
- Il simulatore già attivo sulla porta 8765 ha generato un nuovo ID di build dopo la modifica al C++. Chrome ha mostrato la creatura viola a 30 FPS host sulla scheda già aperta, senza ricarica manuale.
- Compilazione M5CoreS3 riuscita. Prova fisica ancora da eseguire.

## Prova filamenti — 27 novembre 2026
- In `CreatureLab/creature.h`, la sagoma è composta da filamenti ondulati in viola #7B4DFF, acqua #20C9C0 e rosa #FF8FB1. L'energia governa la fase dell'animazione, l'umore la saturazione.
- Ricarica automatica osservata in Chrome a 30 FPS host. Verificati nel modulo WebAssembly i tre colori, l'animazione e le reazioni a carezza, scossa e nutrimento.
- Compilazione M5CoreS3 riuscita. Frequenza di aggiornamento e resa cromatica sul display fisico da verificare.

## Prova sciame — 27 novembre 2026
- Sostituiti i filamenti con 89 pallini viola, verde acqua e rosa. I pallini ruotano come gruppo e oscillano con fasi diverse.
- Chrome ha ricaricato automaticamente la preview e ha mostrato 30 FPS host. Nel modulo WebAssembly verificati il movimento nelle tre forme e i gesti carezza, scossa e nutrimento.
- Compilazione M5CoreS3 riuscita. Prova fisica ancora da eseguire.

## Fedeltà preview/CoreS3 — 27 novembre 2026
- Il profilo CoreS3 di M5GFX 0.3.0 usa rotazione 0 e pannello 320×240. Lo sketch forzava rotazione 1 prima di inviare un buffer 320×240. L'IMU grezza muoveva soltanto X; lo spostamento verticale richiede diagnosi sul pannello.
- Impostati orientamento orizzontale e lettura esplicita RGB565 con `setSwapBytes(true)` per `uint16_t` in M5GFX. Verifica dimensioni a runtime, ritaglio azzerato, trasferimento a (0,0). Nessuna compensazione cromatica.
- Aggiunti calibrazione IMU, zona morta, filtro e comandi seriali. Preview con scala nativa e 4:3, griglia, mirino, diagnostica e fotogramma di confronto.
- C++ nativo su Mac e WebAssembly concordano su diagnostica `6a20d7c3` e fotogramma `dd6a3c13`. Disabilitata la fusione moltiplicazione-somma nel calcolo condiviso per evitare arrotondamenti diversi tra i compilatori. Chrome ha mostrato entrambi gli hash e la scala nativa. Compilazione M5CoreS3 riuscita. Hash su ESP32 e resa del pannello restano da misurare con il nuovo firmware.

## 27 novembre 2026 · Monitor della macchina a stati nella preview

Il pannello sotto display e controlli legge lo stato reale da core_state() e le
statistiche da get() della preview WebAssembly. Mostra i nove stati, l'umore
0–100, la fame derivata (100 − nutrimento) e le ultime 12 entrate osservate.
Il rientro in uno stato della stessa generazione evidenzia il percorso recente.
Le viste fisse mostrano l'ultimo stato live, e Reset riparte con un log vuoto.

Verifica host: build WebAssembly e test con il modulo compilato e DOM simulato.
Percorsi verificati: Sveglio → Annoiato → Dorme → Sveglio, Malato → Morto,
Reset e Invito → Unisono → Sveglio. Verificati anche l'aggiornamento indipendente
dell'umore e della fame e il passaggio alla vista diagnostica.

## Alterazioni a pallini e rete — 27 novembre 2026
- Aggiunti pallini blu, rosa e rossi a crescita ciclica e collegamenti bianchi in RGB565. Il livello di attività modula i pallini, i cursori Elasticità e Deformazione ne regolano dimensioni e rete.
- Verificati nel modulo WebAssembly animazione, densità, dimensioni e reazione alla scossa. C++ nativo e WebAssembly concordano sul fotogramma `6f3e32a0`. Diagnostica `059f7223`.

## Rete come unica visualizzazione — 27 novembre 2026
- La macchina a stati continua a pilotare lo sciame. Il raster live usa solo pallini e rete, con reazioni dedicate a carezza, nutrimento, voce, scossa e copertura. In Morto la rete resta ferma anche con IMU attiva.
- Verificati in WebAssembly densità, nutrimento, copertura, scossa e immobilità in Morto. C++ e WebAssembly concordano sul fotogramma `450ec918` e sulla diagnostica `059f7223`.

## 27 novembre 2026 · Stati selezionabili e layout desktop

Il diagramma consente di provare tutti i nove stati con il renderer C++ condiviso.
L'orologio della FSM e il log si fermano durante la prova. Il pallino verde resta
sullo stato live e la selezione è viola. I parametri restano accessibili durante
la prova; le variazioni ai valori manuali vengono lette al ritorno al live.
Display e stimoli, diagramma e storico, quindi controlli e letture occupano tre
colonne su desktop. Il layout passa a due e a una colonna su schermi più stretti.

Verifica host: click e selezione da tastiera, ritorno al live, log invariato
durante la prova e Morto statico. La resa riprende le differenze visive presenti
nel renderer corrente. Hash RGB565 live e delle
viste fisse identici alla build precedente per i campioni verificati.

## Sfera pelosa e gravità — 27 novembre 2026
- Sostituita la rete con sfera ombreggiata e filamenti RGB565 procedurali. I nove stati modulano raggio, lunghezza, moto, luminosità, colore e schiacciamento. Storm mantiene due rese e la sfera in Morto resta immobile.
- Aggiunti gravità X/Y in preview e neutro/calibrazione su entrambi gli assi dell'IMU. Il verso della flessione sul display e le prestazioni vanno verificati fisicamente.
- Il test WebAssembly ha distinto i nove stati e le due rese Storm, misurato il cedimento nei due assi e verificato immobilità in Morto e transizione con scossa. Hash condivisi C++ nativo/WASM: riferimento `2f7b607b`, diagnostica `059f7223`.

## Filamenti stratificati e inerzia — 27 novembre 2026
- Confrontati fotogrammi estratti dal GIF di riferimento. In Sveglio, circa 2.850 filamenti azzurro-ciano da un pixel costruiscono il volume RGB565, con due strati incrociati, tre vortici locali e punte attenuate. Stessa struttura per i nove stati.
- Richiamo verticale verso il piano equatoriale locale y = 0, centro neutro (160,120), punte con inerzia e smorzamento. Prove dal WASM incorporato nell'HTML: a riposo centro visivamente pieno, durante traslazione punte in ritardo, all'arresto breve ritorno elastico. C++ verifica il cambio di segno e lo smorzamento del ritardo.
- Chrome ha mostrato 30 FPS host con i cursori disponibili. Hash di confronto condiviso `8b281474`, diagnostica `059f7223`. Prestazioni e resa sul CoreS3 da verificare dopo il caricamento.

## Bolla di sapone — 27 novembre 2026
- Confrontati i fotogrammi 0, 15, 30 e 45 del GIF di riferimento. Riprodotti bordo iridescente, interno nero, luce morbida in alto a sinistra, glint ciano mobile e velature a destra e in basso.
- Sul WASM incorporato nell'HTML, in quattro istanti a riposo il bordo visibile misura 124–128 × 109–112 px e il centro è entro mezzo pixel da (160,120). Confronto visivo su quadrati 240×240. Verificati spostamento, stabilizzazione e nove rese di stato. Hash di confronto `9e6c9357`.

## Soffio, nascita e scossa — 27 novembre 2026
- Aumentato il contributo blu e ciano sul bordo RGB565. Aggiunti stati AttesaSoffio e Gonfiaggio, filtro a 65 ms, qualificazione a 140 ms, crescita e nutrimento in funzione del tempo, scossa transitoria e smorzata. Preview a 60 FPS host, verificata in Chrome.
- Collegati microfono tramite M5Unified e prossimità LTR-553 via bus interno. Verifica fisica delle soglie ancora da effettuare; valori iniziali nel README e letture con comando seriale i.
- In Chrome, primo soffio fino al 44% e rilascio, poi ripresa a Sveglio con nutrimento 93,2. Nel modulo incorporato verificati distanza, livello debole, picco, blocco a livello alto, crescita, limite e scossa; a 25/60 Hz differenza inferiore a 0,02 punti di nutrimento dopo 3,2 s. Hash RGB565 nativo/WASM `72d84ffb`.

## 27 novembre 2026 · Taratura del soffio dopo prova fisica

Il CoreS3 ha restituito IR 440 a distanza ravvicinata e gonfiaggio 4%.
La fascia audio passa a 0,115–0,70, il filtro a 45 ms e la qualifica a 80 ms.
Un calo sotto soglia fino a 120 ms conserva la qualifica, senza far avanzare
il gonfiaggio. Distanza e volume eccessivo azzerano la qualifica. Il tempo
di gonfiaggio resta 2,2 s di soffio accettato. Soglie IR e crescita invariate.
La taratura aggiornata va verificata con un nuovo caricamento sul CoreS3.

## HARDUINO · sciame, gioco e Unisono — 27 novembre 2026
- Ripristinato il renderer a punti secondo Grammatica dello sciame #1. Verificati i riferimenti Ricerca Concept, Presentazione dell'archetipo, FSM e Unisono. Decisioni fra tavole e versione precedente in README.
- Modulo WASM dell'HTML verificato su nascita da soffio, eco giusto e fuori tempo, pausa interrotta, stadi, Storm, Unisono interno ed esterno, rifiuto durante cooldown, Fuori programma e Germoglio simulato. Browser controllato per disponibilità di stato cliccabile, Torna al live, pannello ritmo e storico.
- CoreS3: sorgenti compilate. Da provare latenza e separazione IMU, contemporaneità microfono/altoparlante, riconoscimento soffio e copertura, feedback sonoro e pieno schermo. Inviti e maturità remota sono simulati; nessuna sincronizzazione di rete.
- Verifica finale C++11/WASM: hash diagnostica `8b9b2243`, confronto `7d02ae67`; Unisono 100% del framebuffer a metà, 7,5% all'ingresso e 19,8% verso l'uscita nei fotogrammi campionati.

## Storm al sesto battito — 27 novembre 2026
- Due motivi di tre battiti, tolleranza ±240 ms, pausa di transizione 1,1 s. Ogni risposta valida aumenta dimensione e cambia colore; al sesto battito lo sciame esplode in 172 punti dei sei colori.
- Con il WASM incorporato nell'HTML verificati errore e ripresa, accettazione a +190/−170 ms, cinque colori successivi e salto immediato a Storm al sesto, animazione dell'esplosione e scossa forte distinta. Soglia ritmica da 0,24 g, scossa forte 2 g; taratura IMU fisica da verificare.

## 30 novembre · Sciame bianco e cuore arancione
Sveglio usa 154 teste in correnti curve e 19 campioni passati per ogni scia. Annoiato frena e lascia cadere tre quarti dei punti con rimbalzo e spegnimento. Le traiettorie sono nello stesso C++ per scheda e preview. Gioco attende un contatto entro 18 pixel dal bersaglio. Un cuore da 820 ms accetta un gesto per battito entro ±240 ms, conserva i centri precedenti e apre Storm al sesto. Il ritorno predefinito è Sveglio dopo 10 s, anche con energia alta.
Prova WebAssembly con nascita, movimento autonomo, caduta, tocco mancato e centrato, gesto fuori tempo, doppio gesto, sei centri, Storm bicolore e ritorno a 10 s riuscita. Fotogramma di confronto RGB565 c4963744. Restano da misurare fluidità e risposta dell’accelerometro sul CoreS3.

## 30 novembre · Stati dello sciame luminoso
Il render condiviso disegna le scie anche in nascita, sonno, paura, malattia e Unisono. Il respiro dura 5 s. In Malato ogni punto cambia traiettoria, arrossisce e cade in un momento diverso. Entro 9,5 s sono tutti sul fondo; a 12 s si fermano e sfumano al grigio in 0,85 s. Nutrimento sopra 50 permette il recupero prima di Morto. Unisono usa otto colori e le traiettorie a rimbalzo di Storm.
Verificato nel WebAssembly incorporato: espansione del respiro, tremore, dispersione nei quattro quadranti, colori di Unisono, punti rossi sul fondo, recupero, morte a 12 s e fotogramma grigio immobile. Superata anche la prova del gioco a sei battiti. Il riferimento Sveglio conserva l'hash c4963744.

## Gioco · cuore e passaggi fra stati
Il cuore arancione ha raggio iniziale di 3 pixel, bordo a copertura frazionaria e pulsazione continua. I battiti accettati fanno crescere gradualmente il nucleo, il raggio dei flussi e lo scarto fra le traiettorie. Il renderer conserva le ultime posizioni dei punti per raccordare gli stati. Il diagramma offre una partita separata con lo stesso motore C++; Torna al live riprende la creatura originale.
Prova in Chrome con il pulsante: sei pressioni sulle pulsazioni hanno mostrato i contatori da 1/6 a 6/6, poi Storm. Torna al live ha ripristinato la generazione originale.

## Uovo maculato e balletto arancione
Il punto iniziale del diagramma apre una prova indipendente con lo stesso motore del CoreS3. Solo tre contatti sull’uovo avviano la sequenza di schiusa; il soffio resta disponibile come nutrimento dopo la nascita. Gli otto secondi dopo il terzo tocco comprendono dispersione, raccolta, osservazione immobile di un secondo, pasto e passaggio dal grigio al bianco.
Nel gioco i sei gruppi si tingono progressivamente a ogni gesto accettato. Lo Storm dura dieci secondi: tre di dispersione e sette di coreografia con quattro flussi intrecciati. Il ritorno a Sveglio sfuma dall’arancione al bianco.
Prove eseguite nel WebAssembly e in Chrome: soffio e tocco esterno non rompono l’uovo, tre tocchi sul guscio portano a Sveglio; il gioco attende senza avanzare, sei pressioni sulle pulsazioni aprono Storm. Verificati colore arancione, termine a 10 s e ritorno al bianco. Sketch compilato per CoreS3, senza caricamento sulla scheda.

## Schiusa · membrana viola e granuli
I tre tocchi deformano fasci curvi e riflessi puntiformi. Al terzo la membrana si dissolve, i granuli cadono sul bordo inferiore e i 154 punti bianchi si disperdono. Al secondo 2 frenano fino a fermarsi, al secondo 3 partono verso i depositi. I granuli sono disegnati dietro ai punti e scompaiono sotto lo sciame. Il decollo usa lo stesso orologio, la stessa inclinazione e le stesse orbite di Sveglio, anche per la storia delle scie. La FSM entra in Sveglio a 8 secondi. Controllati sei fotogrammi della sequenza WebAssembly e il raccordo temporale a cavallo del cambio di stato.

## Ritmo consecutivo, pasto e coreografie
Il metronomo propone un battito ogni 1080 ms (tolleranza iniziale ±240 ms). Il termine di ogni finestra viene controllato anche senza un gesto: omissioni e gesti fuori tempo azzerano la serie e innescano contrazione, lampo rosso e scossa condivisa del nucleo e delle particelle. Al sesto centro consecutivo parte Storm. Un tocco durante Storm attiva Spaventato anche nella prova interattiva del diagramma.
Nel pasto ogni particella avanza e arretra intorno al proprio granulo. In Annoiato la distanza di caduta nella prima metà di secondo passa da 25 a 6 px. In Storm, dopo i 3 s di esplosione, le figure si alternano ai secondi 5, 7 e 9. Unisono aumenta da 160 a 480 particelle e cambia figura ogni 1,5 s. Le traiettorie si interpolano durante il cambio.

## Sei tocchi e ascolto del primo battito
La soglia condivisa di schiusa è sei. Ogni tocco aumenta la deformazione delle correnti interne e produce una breve increspatura. Durante il gioco il metronomo continua a proporre battiti senza penalità finché viene riconosciuta la prima scossa a tempo. Da quel centro partono il conteggio e il timeout della partita. Nel WebAssembly verificati cinque tocchi con attese prolungate, schiusa al sesto, oltre due minuti di ascolto senza errori, gesto iniziale fuori tempo ignorato, primo centro e successivo azzeramento per errore o omissione.

## Paura, sonno e popolazione
Dopo il primo errore o battito mancato la serie si disarma, poi riparte al primo nuovo centro. Da Sveglio cinque contatti nello stesso periodo di veglia portano alla paura; una carezza calma, 60 s di paura non trattata portano alla malattia. Si dorme coprendo e ci si sveglia scoprendo. Sul dispositivo viene usata una rilevazione di prossimità continua di almeno 900 ms. Nel prototipo la veglia attiva consuma 0,075 energia/s e il sonno recupera 0,85/s. Ogni centro vale 2 punti di nutrimento; lo Storm conquistato aggiunge 5 pallini arancioni per la generazione. Unisono combina figure e dispersione individuale su bianco.
Prove sul motore condiviso: 4 tocchi e quinto contatto, carezza a 59 s, passaggio a Malato a 60 s e a Morto dopo il decorso, copertura e rimozione, ricarica dell’energia, silenzio dopo la prima omissione, vittoria e permanenza dei pallini arancioni, sfondo bianco e punti colorati. Restano da calibrare la copertura e la leggibilità dei pixel sul display fisico.

## 1 dicembre · Energia, malattia e ritorno dallo Storm
Energia iniziale 100. In attività si spende un punto ogni 15 s, con un pallino a riposo per ogni punto mancante. Sotto 30 si dorme. In sonno i pallini sono bianchi, le bollicine grigie; si recupera 1 punto ogni 15 s. Un risveglio richiesto sotto soglia consente di restare svegli fino al prossimo consumo. Dopo 20 s di paura non calmata comincia la malattia. L’umore scende di 10 ogni 10 s di paura; durante la malattia il decremento coinvolge anche energia e nutrimento. Il primo punto inizia a cambiare all’ingresso in Malato, poi ne parte un altro ogni 10 s. Un bisogno vitale a zero causa la morte.
Nello Storm le particelle ritrovano singolarmente le orbite di Sveglio prima del cambio di stato, condividendo tempo, scie, centro, inclinazione e posizioni di riposo. In Unisono la popolazione sale a 2400 punti più quelli guadagnati: due quinti in figura e tre quinti in volo libero. Verificate nella preview compilata soglie, risveglio anticipato, tre cause di morte e continuità fra fotogrammi. La frequenza di aggiornamento dell’Unisono resta da misurare sul dispositivo.

## 3 dicembre · Recupero dalla paura
Dieci carezze distinte richiamano dieci gruppi. Ogni gruppo conserva la velocità di fuga e si riallinea con tempi individuali. Il decimo gesto riporta a Sveglio mentre gli ultimi individui completano la virata. Il tempo massimo di 20 s senza carezze riparte a ogni gesto; il metabolismo della paura continua. Il pannello tecnico mostra contatori, scadenze e soglie anche nella prova isolata del diagramma.

## 3 dicembre · Gesti, cure e prova di Unisono

La preview e il touchscreen usano lo stesso riconoscimento al rilascio. Dopo quattro tocchi, una carezza di almeno 270 ms con uno spostamento superiore a 40 pixel lascia il contatore a quattro. Il quinto tocco breve spaventa. In Malato ogni carezza stabilizza un individuo. Per la prova si richiedono almeno tre cure, aumentando il totale se sono stati colpiti più individui. Una volta guarito, lo sciame può giocare per recuperare il nutrimento.

Verificati nel motore WebAssembly i gesti, il recupero, un battito che porta il nutrimento da 12 a 14, il cambio del silenziamento e il rifiuto dell’invito durante il cooldown. In pagina sono stati verificati l’ingresso in Unisono dal diagramma e il ritorno alla sessione live. Sketch compilato per CoreS3. Il comfort della carezza e il suono dell’altoparlante richiedono una prova fisica.

## 3 dicembre · Forma iniziale a filamenti

Il corpo iniziale è una membrana cava con fasci ciano, verde acqua e oro tenue che si aprono ai lati. I tocchi agitano le correnti e al sesto la membrana si dissolve. Verificati il fotogramma WebAssembly a 320 × 240, il conteggio dei sei tocchi e il ritorno a Sveglio dopo la schiusa.

### Radici ancorate
Prima della schiusa il tocco deforma la membrana tra i due punti di attacco. Il confronto fra fotogrammi allo stesso istante, con e senza tocco, mostra la stessa immagine nelle due zone laterali. Al sesto tocco i filamenti cedono in successione. I frammenti partono sia dall’uovo sia dalle radici e raggiungono sul bordo inferiore le posizioni verso cui nuota lo sciame. Verificati il conteggio dei tocchi e il ritorno a Sveglio nel WebAssembly.

### Quattro bisogni e popolazione
Dopo la schiusa ogni 10 s il nutrimento cala di 1 anche durante il sonno e la malattia. Un individuo corrisponde a un punto, fino a 100. In Unisono le copie coreografiche sono temporanee. Un battito corretto dà 2 punti di nutrimento e lo Storm altri 5 entro il limite. Sotto 20 si entra in Malato, al termine dell’eventuale Unisono. Dopo la cura la finestra per nutrirsi è di 30 s. La carezza dà 5 di umore e 1 di socialità, la voce simulata dà 3 di socialità, un incontro 8. In Sveglio e Annoiato l’umore scende di 1 ogni 20 s e la socialità di 1 ogni 30 s. Lo Storm riuscito dà 6 di umore. Questi incrementi sociali e affettivi sono valori di prova. Energia e stress continuano a seguire i tempi dei rispettivi stati. Il pannello mostra la variazione effettiva di ogni bisogno e l’origine, compresi i cambi manuali.

## 4 dicembre · Suono dello sciame
La preview e lo sketch generano lo stesso flusso mono a 16 kHz. Un drone tenue con respiro e rumore filtrato accompagna gli stati. Carezze e tocchi hanno inviluppi distinti. I sei tocchi dell’uovo aumentano di altezza fino alla frattura. Nel gioco i richiami seguono il clock del cuore; gli accenti confermano i centri e gli errori riconosciuti. Lo Storm apre il registro, il sonno scende, la morte sfuma nel silenzio. Il controllo Suono attiva l’ascolto nella pagina. Verificati i campioni WebAssembly per drone, schiusa, carezza, ritmo, vittoria e silenziamento. Restano da ascoltare il piccolo altoparlante e l’eventuale rientro del drone nel microfono sul CoreS3.

## 4 dicembre · Schiusa, rinascita e gioco a colori

La schiusa richiede tre tocchi sul corpo oppure una scossa. In Morto una scossa fa comparire un nuovo uovo. In Sveglio il pallino più grande apre il gioco con un tocco. Cinque battiti consecutivi, con tap o scossa leggera anche alternati, portano allo Storm. Il colore del turno si conserva in cinque individui della stessa misura degli altri. Il bersaglio successivo segue arancione, giallo, verde, azzurro, rosa e viola, poi riparte dall’arancione. Il cursore della preview controlla il volume 0–100; Storm e Unisono aggiungono grani e glissandi al suono condiviso.

## Correnti, memoria e controlli sul CoreS3
Tre carezze richiamano tre gruppi. Il tap breve usa un solo impulso di fuga. I battiti del gioco modulano il raggio di tutti i punti e del cuore; 10 s senza partecipazione terminano la partita. Consumo di energia ogni 22 s, ricarica durante il sonno ogni 15 s. Le vittorie restano in memoria anche dopo la rinascita, salvate localmente nella preview live e in Preferences sul dispositivo. I colori sono temporaneamente unificati durante la parte arancione dello Storm. La popolazione minima garantisce spazio ai premi.
Storm di 16 s e Unisono di 8 s usano un percorso di rendering dedicato, su nero. Si calcola una posizione per individuo e si recuperano le tre precedenti da una memoria circolare. Il confronto visivo e il tempo di rendering desktop non misurano il display fisico. Il comando seriale i a 115200 baud mostra microsecondi di rendering, trasferimento e massimo osservato, più stato dello speaker, volume e vittorie.
Lo slider touch si trova in alto a destra, si regola da 0 a 100 ed è isolato dai gesti di gioco. RX e TX condividono I2S1 secondo M5Unified: si alternano in base a volume, silenziamento e sonno con copertura. La patch audio contiene tre inviluppi RMS sintetizzati dai riferimenti, senza distribuire le registrazioni. Pad grave, parziali metallici e accenti filtrati privilegiano la leggibilità sul piccolo speaker. Verificare su scheda livello, assenza di interruzioni e feedback nel microfono.

## 4 dicembre · Audio, gesti e bilancio dello Storm

Il motore mono a 16 kHz usa una tabella interpolata a sette armoniche, intervalli a lenta deriva, risonanze metalliche e grani durante Storm e Unisono. Il limiter precede il controllo del volume. Sul CoreS3 la barra touch e i pulsanti −/+ regolano l’uscita. I gesti sui controlli audio vengono consumati prima del gioco.

In Sveglio due tap entro 300 ms spaventano. In Gioco tre tap deliberati fuori tempo attivano un tremore rosso di 250 ms e poi Spaventato. Un centro interrompe la sequenza di errori. Le omissioni e le scosse leggere fuori tempo possono interrompere una serie di centri, ma non aumentano il conto dei tre tap. Lo Storm paga 20 energia e assegna 20 umore e 20 nutrimento solo all’ingresso, oltre ai premi dei singoli centri. Il capogioco domina il colore e le particelle conservano traccia dei turni precedenti.

Energia −1 ogni 60 s di attività e +1 ogni 10 s di sonno. Coprire per 0,9 s avvia il sonno. Il sonno continua dopo la rimozione della mano, sospende il nutrimento e termina a ricarica completa o al tocco. Energia ≤10 provoca malattia; restano i cali specifici di paura e malattia.

Il display usa 320 × 240 RGB565. In live le scie riusano posizioni e colori campionati. Il trasferimento LCD salta le bande da otto righe nere in due frame consecutivi. Il comando seriale `i` misura separatamente disegno e invio. Sul Mac il tempo mediano del solo disegno WASM è passato da 0,158 a circa 0,048 ms in Sveglio e da 0,184 a circa 0,028 ms in Gioco. La latenza touch, il livello acustico e la cadenza effettiva sotto carico richiedono il collaudo del dispositivo.

## 6 dicembre · Una vita, un percorso di colore

Ogni nuova nascita ricomincia dal bianco. I cinque individui di ogni vittoria rimangono per la vita corrente. Il primo invito arancione è distinto dagli individui premiati. Anche il riavvio del prototipo apre una vita nuova. I filamenti della membrana mantengono i loro riflessi e trasportano punti bianchi. Le radici oscillano leggermente fra gli ancoraggi.

In Sveglio la zona di presa del capogioco arriva a 26 px e comprende l’ultima posizione disegnata. Un dito fermo lontano dal capogioco provoca fuga e poi richiamo progressivo in circa 2 s. Vicinanza, luminosità, dimensione e piccoli movimenti di becchettamento rendono leggibile il contatto. Una carezza circolare conta al rilascio dopo almeno 270 ms, percorso cumulativo di 48 px ed escursione minima di 10 px. In Spaventato il tap viene distinto dalla carezza al rilascio; al terzo tap si ammala. Le tre carezze spengono l’agitazione di gruppi diversi sulla stessa corrente di Sveglio.

Ogni scossa in Gioco viene interpretata come risposta ritmica. Il battito guida è ridotto, la crescita al centro corretto è evidente e l’accento sale di registro, anche al quinto centro. In Unisono le particelle seguono correnti curve. L’impronta finale è sospesa. È stato tolto solo il triplo anello giallo del Fuori programma, mantenendo la ripetizione del motivo.

Nel sonno il capogioco respira a 0,2 Hz. Il letto di pallini si sposta con inerzia in base all’inclinazione. La soglia di prova per lo spavento è 220 ms oltre una deviazione normalizzata di 0,82 sui due assi oppure un cambiamento di orientamento di circa 66° rispetto al neutro. Soglie da tarare in mano.

Prove sul motore condiviso e sui fotogrammi WASM: due vittorie e azzeramento alla rinascita, cinque scosse con accento positivo, errori iniziali, zona di presa, dito fermo, tre carezze circolari, tre tap in paura, rotolamento e risveglio, Storm e Unisono per l’intera durata. Il collaudo percettivo dei nuovi gesti sul CoreS3 resta da fare.

## Control Center · CoreS3 e anteprima

Il nuovo pannello indipendente dalla FSM viene composto nello stesso framebuffer RGB565 a 320 × 240 da entrambe le versioni. Il trascinamento e l’assestamento sono temporizzati. Si apre dopo 75 px oppure 25 px oltre 0,48 px/ms. Un movimento prevalentemente orizzontale viene scartato. Il tema chiaro distingue luminosità del tratto e pigmento, mantenendo rosso e colori di gioco. Le barre leggono direttamente food, mood, energy e social. Il disegno coperto viene omesso, i fotogrammi identici a pannello aperto vengono saltati e il driver trasferisce gruppi di otto righe solo quando cambiano. In movimento il pannello richiede un aggiornamento ogni 16 ms. La frequenza sostenuta va misurata sul display fisico.

Test software su cattura del gesto, ritorno da uno swipe corto, chiusura veloce, slider, toggle, palette, zero critico e corrispondenza dei valori numerici. Sul dispositivo verificare touch al bordo, luminosità minima in luce ambiente, silenzio a zero, riavvio a impostazioni modificate e riconnessione su una configurazione con radio attiva.

## Stato del dispositivo nella tendina

Al posto dei titoli la fascia superiore mostra il segnale della rete Wi-Fi associata e la batteria del CoreS3, campionati all’apertura e ogni secondo durante la consultazione. Nessuna scansione o connessione viene avviata. Presenza della batteria, percentuale e direzione della corrente arrivano dal PMIC AXP2101. Soglia visiva di batteria scarica ≤20%. Il controllo Giorno ha un sole e conserva la preferenza di tema già salvata. Nel browser le letture sono indisponibili fino alla scelta di un esempio esplicitamente simulato. Il confronto con la batteria fisica e il collegamento del cavo restano da provare sulla scheda.

## 18 dicembre 2026 · Paura, urti e cura

Decisione di progetto. Spaventato trema in profondità. Tre carezze lo richiamano, i tap aggiuntivi non anticipano la malattia. A 60 s complessivi entra in Malato. Il calo di umore in paura si arresta a 1. In malattia il banco resta unito, alterna urti frontali e laterali ogni 4 s e perde progressivamente individui nell’arco di un’ora. Il dito fermo interrompe le rincorse. Un pasto intero (2 s + 10 s) lo risveglia. Ogni ulteriore intervallo di 10 s aggiunge un individuo, massimo 100. Il tetto si applica alla popolazione, non alle particelle sceniche di Storm e Unisono.
Test WebAssembly locale con tempi simulati e controllo RGB565. Da verificare sul dispositivo la leggibilità degli urti e la tolleranza del dito fermo. Ambiente M5Stack 3.3.10, M5Unified e M5GFX 0.3.1.

## 18 dicembre 2026 · Diagnostica e microSD

Scheda di riferimento, firmware preesistente, seriale 115200. 21 brani in /harduino, livello 0,80, volume iniziale 19. Sveglio 22,1–25 fps, disegno medio 4,1–4,7 ms, LCD 32–37 ms, zero interruzioni segnalate. In una seconda acquisizione il volume era 0 e lo speaker spento. In Unisono compaiono avvisi di 70–71 ms a fotogramma. Nessuna riscrittura del firmware. Salvati app0 e tabella delle partizioni, checksum dell’applicazione verificato. Il backup della partizione non è codice sorgente.

Integrazione locale: dal debug dell’11 dicembre task audio a due blocchi per invio, intonazione, riverbero, ottimizzazioni e diagnostica. Ricostruito lettore WAV della SD senza scrittura. Conservati FSM recente, inclinazione del tono e protocollo radio. Aggiunti debug e radio, vedi DEBUG.md. Test Mac con filesystem simulato, 21 WAV convertiti, 11 stati e fallback. Trasferimento per rettangoli provato con display simulato su 1050 fotogrammi, confronto esatto RGB565. In Sveglio 23555 contro 60347 pixel medi nel primo tratto, in Unisono 65861 contro 71662. Da misurare sul secondo CoreS3 FPS, audio fisico, SD, memoria e incontro tra due unità. M5Stack 3.3.10, M5Unified e M5GFX 0.3.1.

## Popolazione, prospettiva e voce

- Il nutrimento misura la popolazione biologica (80–100 alla nascita e durante il primo pasto). Il consumo è 1/minuto fuori dal sonno e dai pasti. Tenere il dito fermo aggiunge 1/s fino a 100, anche da Annoiato e Malato. Gli urti non sottraggono individui. Malato a ≤20, cura con pasto sopra 20. Restano la morte dopo un’ora e la rinascita con scossa.
- Scelta di bilanciamento: una sola ricompensa al quinto centro (+10 umore, −10 nutrimento, −20 energia). Si lascia terminare Storm e Unisono prima di applicare la soglia di malattia. Umore −1/5 s fuori da gioco, Storm e sonno. A 50 rallenta, sotto 20 niente scie, a zero niente volo autonomo. Socialità +8 in Unisono, −1 ogni 345600 secondi in esecuzione. Nessun recupero del tempo da spento.
- Una variazione delle correnti per ogni Storm. Il giroscopio Z completa l’inclinazione X/Y. Velocità di rotazione simula il giroscopio nella preview, zero significa dispositivo fermo.
- PREFE-SVEGLIO 3.wav identico byte per byte a SVEGLIO 3.wav. Il campione PCM già trasposto è il primo piano comune. I brani SD restano come strato secondario. I morsi e le nascite hanno voci separate.
- Prove nel modulo WebAssembly con tempo simulato. Da verificare sul CoreS3 la direzione e la sensibilità della rotazione, la leggibilità dei due suoni del pasto, il margine di memoria e la continuità audio con microSD e radio attive.

## Tendina a tre pagine e salvataggi su microSD

- La pagina iniziale conserva i controlli. La seconda modifica bisogni e mostra i contatori. La terza seleziona dieci stati e chiude il pannello. Unisono in prova non invia richieste.
- Rimosso il richiamo melodico ciclico. Spaventato usa un respiro instabile che arretra, Malato una trama rovesciata modulata e una voce di impatto con componente rumorosa e discesa in frequenza. I WAV della microSD sono supplementari e generati al primo avvio.
- Il limite di un’ora resta. La perdita per urto si interrompe a un individuo. Il pasto blocca le rincorse e lascia avanzare il tempo di malattia.
- Test WebAssembly: quattro valori, dieci selezioni, impatti, ultimo individuo, cura e rinascita. Test del salvataggio con filesystem simulato: ripristino di vittorie e malattia, lettura della copia precedente dopo corruzione della più recente, sospensione delle scritture. Verificare su hardware i tempi della SD, il riavvio, la resa sullo speaker e la risposta al tocco.

## Densità, prossimità e ascolto

Confronto prima delle modifiche con Creature-in-rete---Harduino-2026-2027 2.zip. Identici unisono_radio.h, CreatureLab.ino, creature_lab_core.h e creature.h. Nessun cambiamento al protocollo. Le prove fra due schede restano da fare.
Dorme usa un russare modulato, senza riproduzione alternata dei vecchi WAV. Le risposte alle tre carezze riprendono il campione principale. Prova con input simulati e controllo memoria del renderer nei dieci stati. La distanza normalizzata passa per 1, 0.667, 0.334 e 0. Il conteggio grafico è distinto dai punti di nutrimento. La pulizia della SD richiede un comando esplicito, non viene eseguita all’avvio.

## Radio all’avvio, barre e dinamica del suono

Il rapporto con aereo=1 e attiva=0 spiega perché la prova non trasmetteva. Avvio con ESP-NOW attivo, AEREO temporaneo e comando radio on. Nessuna modifica al formato dei pacchetti. La seconda pagina mostra il valore sotto il dito e lo applica solo al rilascio. Prove WebAssembly con tocco, trascinamento, annullamento, tasti, soglia di malattia e cambio pagina.

Dorme usa due vocali morbide in cinque secondi. Storm accompagna il movimento con un’eco di circa 175 ms. Unisono aggiunge quinta e ottava pulsanti a 90 bpm. Test del segnale digitale su inclinazione e scossa, da verificare su altoparlante e con due radio reali.

## Quattro bisogni nella voce

Umore −1 ogni 20 s. Conservate le pause durante sonno, gioco e Storm. La validazione dei salvataggi ammette ora il contatore fino a 19999 ms, inclusi i vecchi valori. Le variazioni del suono vengono smussate su circa 230 ms. Esclusi i WAV automatici e l’armonica extra legata alla vittoria. Restano la voce integrata, le risposte ai gesti e le caratterizzazioni degli stati. Nessuna modifica alle condizioni di malattia o di invito radio.

Verificati nel motore della preview il primo scatto a 20000 ms, le quattro barre, i suoni a livelli diversi e i limiti digitali. Confronti WAV con tre bisogni a 80 e uno variabile. Da ascoltare sul CoreS3.

## Memoria cromatica, ritmi e quarta pagina

I primi premi coincidevano con i primi individui a riposo e il sonno li disegnava bianchi. Il riposo segue ora una permutazione stabile per generazione. Le vittorie salvate determinano sia i cinque premi per turno sia il ritmo. Il suono e il cuore seguono la stessa sequenza di quattro intervalli. Il gesto anticipato mantiene il battito programmato. Restano cinque centri consecutivi e la finestra iniziale di ±240 ms.

Le transizioni conservano fino a 300 posizioni, prima 160, e iniziano dal primo fotogramma visibile. In uscita da Storm ciascun individuo curva e riprende il volo con un ritardo proprio. RESET riscrive entrambe le copie della partita, senza modificare il tasto fisico.

Verifiche in simulazione con dodici partite, input anticipati, omissioni, scorrimento sul pulsante e recupero dei salvataggi su SD simulata. Da verificare sul dispositivo la fluidità sotto carico e la scrittura sulla scheda reale.

## Gravità, voce e fine partita

I pallini stanchi e addormentati seguono gli stessi limiti e la stessa inerzia. Prima la spinta laterale variava per individuo e i limiti di profondità impedivano di raggiungere il bordo anteriore. Il punto di fuga del pavimento segue la griglia. Al bordo anteriore le teste si distribuiscono tra le righe 235 e 238, con più file negli angoli.

I tap di allarme aumentano di tensione fino al terzo. Carezze e nutrimento usano un richiamo più morbido. La sintesi è condivisa con la preview. In Morto rimangono la griglia e la scritta GAME OVER fluttuante. La scossa permette ancora la rinascita.

Verificati nel simulatore gli estremi del pavimento, la risposta ai tre tap e alle tre carezze, la morte e la rinascita. Da provare sull’altoparlante e con i sensori del CoreS3.

## Voce dei tap e ingresso in Storm

Il motore condiviso sintetizza il fiato e tre risonanze vocali a 22.050 Hz. I tap sull’uovo, l’invito al gioco, i centri e gli errori hanno inflessioni distinte. I centri diventano più lunghi e acuti. Il quinto centro apre Storm con un urlo di 920 ms. I battiti proposti mantengono il riferimento ritmico. Restano invariati il silenzio volontario in Unisono, i controlli del menu e la logica della partita.

Per verificare le risposte dalla radice del progetto eseguire `c++ -std=c++17 tests/tap_audio.cpp -o /tmp/harduino-tap && /tmp/harduino-tap`. Test su computer superato per uovo, errore, cinque centri, Storm e spavento. La registrazione di una partita nella preview ha raggiunto 16828/32767 senza saturazione. Da verificare la resa sull’altoparlante e la continuità audio con il carico dello Storm sul CoreS3.

## Voce cristallina e avviso di nuova nascita

La voce dei tap ora usa una fondamentale più acuta, una seconda voce leggermente scordata e armoniche più limpide. Rimossi il soffio sintetico e la modulazione subarmonica dei richiami. Lo Storm si apre con un urletto di 820 ms. Picco della partita registrata in preview 19630/32767, senza saturazione. Da ascoltare sul CoreS3.

Nella tendina il tasto rosso Nascita apre la quarta pagina. Il tempo della partita continua a scorrere e solo un nuovo tap su RESET cancella i progressi. Verificati in preview lo stato e i valori prima e dopo l’avviso, lo scorrimento all’indietro e il reset esplicito. Il test tests/birth_warning.cpp copre anche il contatto annullato e la richiesta di scrittura su microSD.

## 24 dicembre 2026 · La vittoria non fa più ammalare

Il costo fisso di −10 nutrimento e −20 energia portava a Malato partendo da nutrimento 30 e a Dorme partendo da energia 45. Ora si consuma solo ciò che supera nutrimento 25 ed energia 35. Lontano dalle soglie il costo è invariato e l’umore sale sempre di 10. Se un valore è già sotto il minimo resta com’è. I consumi ordinari continuano: chi gioca molto vicino alle soglie può ammalarsi o stancarsi poco dopo per il passare del tempo.

I minimi 25 e 35 sono valori iniziali da provare con le persone. Test `c++ -std=c++17 tests/victory_cost.cpp -o /tmp/harduino-vittoria && /tmp/harduino-vittoria`: gioca cinque centri e attende la fine di Storm con nutrimento da 22 a 100 ed energia da 31 a 100. Superato su computer, fallisce con la regola precedente. Da provare sul CoreS3.


## 24 dicembre 2026 · Unisono comune v2

HARDUINO usava il protocollo v1, ignorato dai dispositivi aggiornati della classe. Ora include `unisono_comune.h` v2, identico al file del docente. L’adattamento dell’11 dicembre (`harduino_v2.zip` nel Drive del corso) partiva da una versione precedente: ne è stata ripresa la sola logica radio.

Si accetta da ogni stato, senza soglie. Energia e pausa di 4 minuti valgono solo per proporre. Lo Storm apre la sessione solo se sente un vicino entro 5 s. Battito, frase sonora e disegno partono dal tempo comune, anche per chi entra a metà.

Differenze rispetto all’adattamento dell’11 dicembre:

- Il dito che raccoglie lo Storm resta spesso appoggiato oltre i 2 s. Conta come uscita solo un tocco iniziato a Unisono già in corso.
- I bisogni sono fermi. Al ritorno riprendono la schiusa dell’uovo, i gruppi già calmati e il ritmo della malattia.
- Un salvataggio durante l’incontro conserva lo stato sospeso: un uovo non nasce e Morto non resuscita al riavvio.
- Uno stato scelto a mano fa uscire la creatura dalla sessione.

Test `c++ -std=c++17 tests/unisono_v2.cpp -o /tmp/harduino-unisono && /tmp/harduino-unisono`, superato con i tre precedenti. Il firmware compila. Il test usa una sessione simulata e non esercita la radio.

Da provare: ingresso entro 2 s fra due CoreS3 e con le altre specie, uscita col dito, rientro, continuità senza origine. Nei log dell’11 dicembre l’Unisono girava a circa 13 fps. I tre crash registrati prima delle 15:53 di quel giorno sono coerenti con lo stack sforato dal riverbero, già corretto in `swarm_audio.h`: i due log successivi non ne contengono. Codice specie 5 da confermare con il docente. Il rientro è possibile solo da seriale.

### Prova su un CoreS3, 24 dicembre 2026

Scheda 68:EE:8F:D8:2B:68, firmware Unisono v2 caricato da questo ramo. Partita ripresa dalla microSD, nessun crash in circa 4 minuti di prove.

| Stato | Fotogrammi al secondo | Disegno | Invio al display |
|---|---|---|---|
| Sveglio, Dorme | circa 30 | 5–7 ms | 13–22 ms |
| Gioco | circa 28 | 7 ms | 21 ms |
| Storm | 15–18 | 16–23 ms | 31–42 ms |
| Unisono | circa 13 | 29 ms | 41 ms |

Audio: nessuna interruzione, nessun invio respinto e nessun campione al limite. Unisono radio senza altre schede: 60 s, poi ritorno a Sveglio e 10 s di riposo. Memoria interna libera minima 18 KB.

Annoiato, Malato, Morto e uovo non sono stati forzati per conservare la partita. L’energia è stata portata a 85 con il comando `e`. Restano da provare la sincronizzazione fra due schede, l’uscita col dito e l’ascolto a orecchio.

### Unisono e Storm più fluidi

Prima loop() disegnava e poi aspettava l’invio al display. Ora copia i rettangoli cambiati in PSRAM e riparte a disegnare, mentre un task sul core 0 li invia. Il task ha priorità sotto l’audio e non supera mai le fasce già copiate. Il confronto fra fotogrammi usa un’impronta a 32 bit al posto del CRC a byte. Lo sketch è compilato con O2.

| Stato, stesso CoreS3 | Prima | Dopo |
|---|---|---|
| Unisono | circa 13 fps | circa 23 fps |
| Storm | 15–18 fps | circa 29 fps |
| Altri stati provati | 28–30 fps | circa 30 fps |

Con più nutrimento i pallini sono di più e il disegno rallenta: a 100 l’Unisono sarà sotto il valore misurato (nutrimento 38–55). Con un brano della microSD in ascolto manuale scende a circa 20.

Display e microSD condividono i fili: chi legge o scrive sulla SD deve tenere `BusLock`, sempre prima di `AudioLock`. In Unisono non ci sono salvataggi periodici, perché i valori sono fermi. Provati Storm con brani e salvataggi, cambio volume e Unisono radio di 60 s: nessun crash, nessuna interruzione audio, salvataggi senza errori. Memoria interna libera minima 12 KB durante l’ascolto dei brani, circa 17 KB altrimenti. L’immagine va controllata a occhio.

### Rallentamenti e lampo rosso, 24 dicembre 2026

- **Salvataggi.** Ogni scrittura sulla microSD fermava il ciclo per quasi 50 ms (misurati 48–50 ms sul CoreS3). Da malata il nutrimento cala ogni 4 s, quindi lo scatto si ripeteva di continuo; negli altri stati seguiva umore, energia e pasti. Ora la scrittura è divisa in cinque passi, uno per fotogramma. Stato, vittorie, schiusa e calma si salvano subito; i bisogni al massimo ogni 10 s. Se si spegne a metà resta valida l’altra copia.
- **Dito fermo.** L’alone attorno al dito usa pixel interi: stesso aspetto, meno calcoli.
- **Lampo rosso.** In Malato ogni tocco colora di rosso tutto lo sciame per circa un terzo di secondo.
- **Pallini colorati.** Da malata si perdono per primi, dal più vecchio, tre alla volta. Il cibo restituisce solo pallini bianchi. Finché ne resta uno le vittorie restano; persi tutti, vittorie e difficoltà ripartono da zero. I colorati persi si salvano nei bit liberi di `flags`. Prova: `tests/lost_colors.cpp`.
- **Uovo.** La membrana impiegava circa 40 ms a fotogramma (21 fps). Ora calcola un punto ogni tre e interpola: 27 ms, 30 fps sul CoreS3. Scarto massimo rispetto a prima: 10 livelli su 63, in pochi pixel.
- **microSD all’avvio.** Un secondo tentativo, dopo aver tolto e ridato corrente alla scheda, evita che un montaggio fallito faccia ripartire dall’uovo.
- Misure sul CoreS3 senza microSD: Uovo, Sveglio, Annoiato, Gioco, Storm, Dorme, Spaventato e Malato (anche col dito fermo) a circa 30 fps, Unisono a circa 27, zero interruzioni audio. Nutrimento a 21 in quasi tutte le prove: con più pallini Storm e Unisono costano di più (prima, a 38–55, Unisono era a circa 23). Nascita e Morto non misurati. Con la microSD inserita ogni passo di salvataggio dura al massimo 9,5 ms (prima 48–50 in un colpo solo) e gli fps restano a 30. A nutrimento 99 Storm scende a circa 23 fps: il disegno di 2048 pallini richiede 30 ms (poi migliorato, vedi sotto). Unisono a nutrimento pieno non misurato.
- **Pulsante Dorme.** Tenendo il CoreS3 inclinato, Dorme diventava subito Spaventato: contava l’inclinazione assoluta. Ora conta quanto cambia la posa durante il sonno. Nei primi 3 s la posa si assesta liberamente; poi appoggiarla non la spaventa, rovesciarla di colpo sì. Il seriale scrive il motivo con `[SONNO]`. Prova: `tests/sleep_pose.cpp`.
- **microSD non rilevata.** Anche uno sketch minimo non la trova a 25, 4 e 0,4 MHz, con alimentazione attiva. Risolto togliendo e reinserendo la scheda a dispositivo spento: era il contatto. Salvataggio ripreso intatto.
- **Storm.** Correnti, profondità e oscillazioni comuni si ricalcolavano per ogni pallino. Ora si calcolano una volta per fotogramma, o si riusano: 2048 pallini come prima e immagini equivalenti. Sul CoreS3 da circa 23 fps (nutrimento 99, disegno 30 ms) a circa 28 (nutrimento 85, disegno 21 ms).


## 25 dicembre 2026 · Tolleranza, spavento, carezze e paesaggio sonoro

Richieste di Claudia del 24 dicembre. I valori numerici sono proposte da provare con le persone.

| Regola | Prima | Ora |
|---|---|---|
| Tolleranza sul battito | ±240 ms | ±320 ms (il battito più stretto dura 680 ms, le finestre non si toccano) |
| Scossa che spaventa | un picco di 2 g oltre la gravità; in Storm bastavano 0,24 g | tre picchi di 3 g in un secondo, distanti almeno 80 ms, in ogni stato |
| Spavento nel sonno | cambio di posa oltre circa 65° | solo la scossa molto forte |
| Scossa leggera (0,24 g) | in ogni stato | solo in Gioco |
| Nascita | tre tocchi o una scossa | tre tocchi |
| Nutrimento alla nascita | 80 (240 pallini) | 20 (60 pallini) |
| Soglia di Malato, guarigione | 20, 21 | 10, 11 |
| Energia nel sonno | +1 ogni 10 s | +1 ogni 10 s, ogni 2,5 s con le carezze |
| Umore con le carezze | nessun effetto | +1, al massimo ogni 2 s |

- **Nascita e malattia.** Con 20 di nutrimento e soglia a 20 sarebbe nata malata. È cambiata solo la soglia, due costanti in `creature_lab_core.h` (`birthFood`, `sickFood`): dalla nascita ci sono circa 10 minuti per nutrirla. Effetto collaterale: chi si ammala ha già solo 30 pallini, quindi perde tutti i colorati in circa 40 s invece di 80.
- **Fuori programma.** Le tre scosse leggere in Sveglio non arrivano più dall’accelerometro. Restano il comando `r` e la preview. Anche l’accento acuto in Unisono e il ritorno dell’uovo da Morto richiedono la scossa molto forte.
- **Peso.** Molla smorzata in volo, attrito e rimbalzo a terra, rimbalzo morbido sulle pareti.
- **Tocco nel sonno.** Sveglia al rilascio, altrimenti ogni carezza la sveglierebbe.
- **Alone delle carezze.** Provvisorio, sostituito dalle fusa (vedi sotto).
- **Suoni.** Respiro interrotto e vetro scelti da Claudia fra le proposte, con un solo timer di 2–5 minuti. Sul computer restano da 4 a 10 dB sotto la voce.

Test nuovi `tests/gestures.cpp` e `tests/ambient.cpp`, riscritto `tests/sleep_pose.cpp`, aggiornati `birth_warning` e `lost_colors`. Tutti gli otto test superati sul computer.

Sul CoreS3 68:EE:8F:D8:2B:68, con nutrimento 77–79: partita ripresa dalla microSD, nessun crash in circa 2 minuti di prove, nessuna interruzione audio.

| Stato | Fotogrammi al secondo | Disegno |
|---|---|---|
| Sveglio, anche con respiro interrotto | 30 | 7–8 ms |
| Storm | circa 30, 25–27 nei primi due secondi | 20 ms |
| Dorme con vetro | 30 | 6 ms |
| Annoiato con respiro interrotto | 30 | 7 ms |

Memoria globale 79%, memoria interna libera 21 KB, minimo 16 KB, come prima.

Da provare a mano sulla scheda: scossa molto forte e falsi spaventi, cerchi e alone, carezze nel sonno, salti dei pallini, nascita, tolleranza del ritmo e ascolto dei due suoni. Unisono, Gioco e Malato non rimisurati.

### Fusa

Claudia ha scelto la risposta definitiva alle carezze: «Lo sciame si stringe e vibra piano, con piccole onde che lo attraversano». Sostituisce l’alone, rimosso. Vale per carezze dritte, in cerchio e nel sonno. Nessun suono nuovo; umore, energia e sonno seguono le regole di prima.

| Valore | Sveglia | Nel sonno |
|---|---|---|
| Stringimento | 16% (circa 6% nel cerchio, per restare vicino al dito) | 7%, solo di lato |
| Onde | 2 px, 0,8 al secondo | 1,4 px, 0,35 al secondo |
| Vibrazione | 1 px, 3,6 al secondo | 0,6 px, 1,8 al secondo |
| Luce sulla cresta | 45% | 30% |

Tutti i valori sono in `purrAwake` e `purrAsleep`, l’effetto in `applyPurr`. Mancano di proposito in Spaventato e Malato. Il pallino del gioco non vibra. Il comando seriale `fusa` le mostra per 6 secondi.

Sul CoreS3, avviate dal seriale: 30 fps in Sveglio (disegno da 5,6 a circa 7 ms) e in Dorme (da 5,5 a circa 7 ms). Memoria libera 21 KB, minimo 14,6 KB. Le carezze col dito e il cerchio sono verificati solo al computer.

### Stormo, fusa, sonno e suoni casuali, seconda versione

Dalle osservazioni di Claudia: fusa incomprensibili, cerchio troppo circolare, suoni casuali non sentiti, rimbalzi del sonno poco naturali.

**Suoni casuali.** Il timer funzionava e i suoni partivano da soli, ma spesso con il volume a zero, a un livello di 6-10 dB sotto la voce, ogni 2-5 minuti, o venivano interrotti da un gesto durante l’inizio. Ora: pausa 1-3 minuti, livello più alto, voce di fondo dimezzata mentre suonano, attesa se il volume è zero, nuovo tentativo entro 20-40 s se interrotti. Partenze, rinvii e motivi sono nel log.

**Stormo** (`Flock` in `swarm_motion.h`). Sostituisce l’inseguimento del cerchio. La traccia del dito dura 0,52 s; ogni pallino la segue con ritardo, larghezza e prontezza propri, si allinea a pochi vicini e tiene 10 px di distanza. Al rilascio si scioglie in 1,2-2,9 s.

**Fusa.** Respiro del 32% ogni 1,5 s (24% ogni 3 s nel sonno), onde di 3-4 px, colore ambra e rosa sui pallini, dimezzato su quelli vinti. Suono scelto da Claudia: a granelli con meno di 100 pallini, di respiro da 100 (il primo limite era 50, alzato perché restava una finestra troppo stretta). Fino a 10 di nutrimento è Malato e non fa fusa, quindi i granelli si sentono con nutrimento 11-33.

**Sonno** (`Pile`). Gravità vera, passo fisso di 12,5 ms (poi 17,5 ms al massimo, vedi sotto), urti con rimbalzo 0,35-0,50, attrito diverso per pallino. Quando il mucchio è calmo si ferma del tutto. Con `sleepAbyss` la gravità agisce anche in profondità: è la lettura di «la gravità può far andare i pallini anche in fondo e non farmeli più vedere», da confermare con Claudia. Prima i pallini andavano verso il fondo ma restavano visibili.

Mentre dorme lo sciame non segue il dito e non mangia. Era già così; ora la regola sta in un punto solo, `followsFinger`, ed è coperta da `tests/sleep_pose.cpp`.

| CoreS3, circa 200 pallini | Fotogrammi al secondo | Disegno |
|---|---|---|
| Sveglio | 30 | 8-9 ms |
| Fusa | 30 | 13 ms |
| Fusa e stormo (dito finto) | 30 | 20 ms |
| Dorme, caduta e fusa | 30 | fino a 23 ms |

La prima stesura scendeva a 22-25 fps. Hanno contato: niente posto a terra calcolato per chi vola, niente punti di scia nascosti, vicini cercati una volta per fotogramma, pezzi rari fuori dal ciclo del disegno.

Test nuovi: `tests/swarm_motion.cpp` e `tests/purr_audio.cpp`. Solo al computer: inclinazioni e caduta in fondo nel sonno, livelli, assenza di click e saturazione. Da provare a mano: gli stessi movimenti sulla scheda e l’ascolto delle fusa.

### Pallini stanchi e scatti, 25 dicembre 2026

Claudia: «i pallini stancati che cadono dallo sciame non si devono muovere se non solo con la gravità. Esegui anche debug che va un po’ a scatti».

**A terra.** Prima, durante una carezza, circa due terzi dei pallini a riposo si alzavano nello stormo; fusa e contraccolpo del tocco muovevano anche gli altri, e i pallini in volo urtavano senza farsi vedere quelli a terra. Ora chi è stanco è solo del mucchio (`settleTired`, `Pool::down`). Cade da dove vola e si rialza solo con l’energia. Eccezioni lasciate per scelta di progetto: Spaventato (tutto lo sciame arretra), Storm, Malato, Unisono, nascita. Nel sonno le fusa muovono ancora il mucchio.

**Misura.** Il comando `misura` (`frame_bench.h`) ripete 17 scene con dito e inclinazione simulati su una creatura provvisoria. La partita è copiata prima e rimessa dopo. Intervallo fra un’immagine e l’altra in ms, obiettivo 33:

| Scena, 300 pallini | Prima: mediana, 95°, 99°, massimo | Oltre 40 / 60 ms | Dopo: mediana, 95°, 99°, massimo | Oltre 40 / 60 ms |
|---|---|---|---|---|
| Sveglia ferma | 33, 33, 33, 34 | 0 / 0 | 33, 33, 33, 34 | 0 / 0 |
| Carezza a stormo | 39, 42, 43, 44 | 55 / 0 | 32, 33, 34, 34 | 0 / 0 |
| Stormo e fusa sonore | 46, 51, 56, 60 | 111 / 1 | 33, 38, 40, 41 | 2 / 0 |
| Stanchi a terra, inclinando | 46, 69, 74, 75 | 149 / 29 | 33, 33, 34, 34 | 0 / 0 |
| Stanchi e carezza | 45, 49, 50, 50 | 112 / 0 | 32, 34, 34, 34 | 0 / 0 |
| Sonno inclinando | 41, 67, 110, 113 | 95 / 22 | 33, 33, 34, 34 | 0 / 0 |
| Sonno e fusa sonore | 33, 48, 49, 50 | 60 / 0 | 33, 38, 40, 41 | 4 / 0 |
| Storm | 38, 44, 46, 47 | 89 / 0 | 36, 42, 42, 43 | 76 / 0 |

Sonno fermo, caduta in fondo, pasto, Gioco, suono casuale e salvataggio erano già a 33-35 ms e lo sono ancora. Così anche le scene con 60 pallini.

**Cause.**
- Sul CoreS3 divisione e radice sono funzioni lente in ROM, chiamate migliaia di volte per immagine. Ora `inverse` e `root` usano le istruzioni del processore. Il fotogramma di confronto è identico al precedente.
- Negli urti a terra un’immagine lenta chiedeva più passi di fisica alla successiva, che diventava ancora più lenta. Ora due passi per immagine, quattro al massimo.
- La cadenza ripartiva dal ritardo dell’immagine precedente. Ora è regolare.
- L’audio teneva occupata la creatura per due blocchi di fila. Ora lascia un varco.

Provato e scartato: copiare l’immagine sull’altro processore. Rendeva il display più irregolare.

**Resta.** Storm muove 2048 punti più le loro compagne e ridisegna tutto lo schermo: circa 27 immagini al secondo. Per arrivare a 30 servirebbero meno punti, da decidere con Claudia. Movimento solo per pixel interi per le teste più grandi: invariato.

**Vittorie dal seriale.** `vittorie N`, da 0 a 60 (`mostWins`). Test nuovo: `tests/tired.cpp`.

## Suono che grattava, 25 dicembre 2026

Segnalazione di Claudia: gratta sempre, un po’ di più con le fusa, a volume massimo.

**Causa trovata nel segnale.** L’eco della voce leggeva la registrazione al campione intero più vicino. Quando la creatura è un po’ stanca la voce rallenta, e ogni tanto un campione si ripeteva. Lo stesso difetto era nel respiro del sonno, nella masticazione e nella quinta di Unisono. Ora tutte le letture passano da `sampled`, che interpola.

| Misura al computer, mix finale | Prima | Dopo |
|---|---|---|
| Click della voce in 8 secondi, energia 95 | 52 | 0 |
| Disturbo aggiunto dall’eco rispetto alla voce, energia 90 | -28 dB | tolto |
| Click durante “Respiro interrotto” / “Vetro” | 28 / 17 | 0 / 0 |
| Salto peggiore al cambio di stato | 3466 | 0 |
| Ruvidità delle fusa di respiro (voce: 24%) | 40% | 27% |
| Energia della voce sotto 200 Hz | 9,6% | 2,8% |

**Altre correzioni.**
- Buchi di respiro e vetro: rampe da 5 ms ad angoli tondi, prima 2-3 ms diritte.
- Cambio di stato: il salto si scioglie in 15 ms.
- Fusa di respiro: tremolo profondo 50%, prima 80%. Ritmo e note uguali.
- Secondo passa-alto a 200 Hz: l’altoparlantino non rende quei bassi.
- Limite morbido oltre il 70%, al posto del taglio netto.

**Volume.** Il massimo dell’altoparlante è lo stesso. La voce perde circa 1 dB, tutto nei bassi. A volume 100 M5Unified dimezza il segnale, quindi i picchi arrivano fra il 5% e il 28% del fondo scala nelle scene normali: niente saturazione digitale.

**Sul CoreS3, volume 100.** 0 interruzioni, 0 blocchi rifiutati, 0 campioni al limite, picco 6411 su 32767 con le fusa. Tutte le scene restano a 33 ms di mediana, Storm a 38. Memoria libera 20.020 byte, minimo 14.800.

**Non misurato.** La distorsione acustica di amplificatore e altoparlante: microfono e altoparlante condividono lo stesso bus e non lavorano insieme. Da ascoltare con Claudia. Il comando seriale `massimo 80` prova un tetto più basso fino al riavvio; la costante è `speakerMax`.

Restano secchi per scelta gli urti in Malato. Test nuovo: `tests/clean_audio.cpp`.

### Seguito: gratta ancora un pochino

Per Claudia gratta poco, anche con `massimo 80` e `massimo 60`. Il volume da solo quindi non lo spiega. L’uscita è stata ricostruita al computer dal codice di M5Unified 0.3.2.

**Corretto.** M5Unified portava i nostri 22050 Hz a 48000 con una retta fra due campioni, e aggiungeva toni estranei. Ora esce a 44100, il doppio esatto.

| Nota pura | Toni estranei a 48000 | A 44100 |
|---|---|---|
| 1000 Hz | -62 dB | -80 dB |
| 3000 Hz | -43 dB | -79 dB |
| 4000 Hz | -38 dB | -79 dB |

Nella voce, che sta quasi tutta sotto 3000 Hz, il guadagno è piccolo: 4 dB fra 4 e 7 kHz, già a -65 dB. Può non bastare.

**Escluso al computer.** Saturazione digitale: guadagno di M5Unified a volume 100 pari a 0,49 (`magnification` 4). Pochi bit utili: circa 65 dB fra voce e arrotondamento, 55 con `massimo 60`. Raccordo fra blocchi: M5Unified conserva la posizione fra un buffer e l’altro.

**Sospetto più forte, da confermare a orecchio.** La registrazione SVEGLIO 3 ha già una vibrazione veloce, fra 25 e 150 Hz, del 31-48% secondo la banda. Nella stessa misura un tono puro dà 15% e un tono fatto raschiare apposta 24-30%. Non è stata modificata.

**Non verificato.** Amplificatore AW88298: M5Unified lo usa a volume pieno, con boost e controllo automatico spenti. Il significato dei registri viene dai commenti di M5Unified, non dalla scheda tecnica.

Il comando `ascolta` separa le cause a orecchio.

**Prova a orecchio di Claudia, 25 dicembre, versione `7f31c58` sul CoreS3.** Grattano, "pochissimo forse", la 2 (tono puro) e la 3 (registrazione originale). Non ha segnalato la 4, 5, 6 e 7, cioè voce, fusa e insieme. Il tono puro non contiene nulla di nostro: il residuo indica altoparlante o amplificatore. La registrazione nella prova 3 suona senza il taglio dei bassi che ha nella voce. SVEGLIO 3 e il volume massimo restano come sono.
