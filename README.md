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

1. Tocca sei volte la bolla viola al centro. I pallini bianchi si disperdono per due secondi, si fermano, ricoprono i granuli sul bordo inferiore e riprendono il volo di Sveglio. Entra in **Gioco**, poi tocca il punto arancione in orbita. Il punto si sposta al centro e i bianchi si raccolgono attorno a lui.
2. Segui il cuore con **Scossa leggera** o con l’accelerometro. Il cuore pulsa ogni 1080 ms. Ogni battito centrato aumenta il raggio del cuore e dello sciame. Il primo gesto a tempo avvia la serie. Da quel momento un gesto fuori tempo o un battito mancato azzera la serie e lo sciame trema in rosso. Al sesto centro consecutivo, tutti i punti sono arancioni: tre secondi di esplosione e sette di balletto con figure che cambiano ogni due secondi. Toccare lo schermo durante Storm spaventa lo sciame. Poi riprende Sveglio. In Sveglio tre scosse leggere attivano ancora il Fuori programma.
3. Per Unisono usa l’invito simulato con energia > 80 e cooldown scaduto. Tocca il display durante Unisono per silenziare o ripristinare il suono. Per la prova del Germoglio seleziona **Partner maturo simulato**, matura fino a Nirvana e completa un incontro. Il Germoglio diventa un tratto visivo ereditato alla rinascita nella stessa sessione; la persistenza dopo riavvio e lo scambio fra dispositivi richiedono il collegamento alla piattaforma.

| Parametro | Valore iniziale |
|---|---:|
| Finestra del battito | ±240 ms |
| Ingresso nel gioco | Energia > 30 |
| Storm | Al sesto battito; durata 10 s |
| Unisono | Energia > 80; durata 8 s |
| Cooldown Unisono | 4 min, regolabile da 3 a 5 min |

### Scelte tra tavole e sandbox precedente

| Punto | Variante adottata |
|---|---|
| Ingresso in Storm | Il core prima usava solo energia > 80. La tavola FSM mostra anche una freccia con nutrimento > 80. La prova attuale usa sei battiti corretti consecutivi, senza ulteriori soglie al completamento. Energia > 30 avvia il gioco; il nutrimento resta nel ramo fame/malattia. |
| Nascita e durata Storm | Sei tocchi sulla membrana avviano la schiusa e il pasto prima di Sveglio. La durata iniziale di Storm è 10 s. |
| Invito, uscita e cooldown | La FSM 680:12 annota controllo > 40 e passa attraverso Traccia, mentre la presentazione Unisono richiede energia > 80. Uso l'energia della presentazione, un cooldown di 4 min, ritorno allo stato precedente e una traccia sovrapposta allo stato Sveglio. |
| Fame, malattia e scossa | La tavola FSM 680:12 usa nutrimento < 10 / > 40 per malattia/recupero e indica controllo e timeout aggiuntivi. Il core conserva entrata < 20, recupero con una carezza per individuo colpito (minimo tre), con possibilità di giocare anche sotto 20 dopo la cura, morte quando umore, energia o nutrimento arriva a zero, scossa forte per entrare in Spaventato e dieci carezze per calmare progressivamente la paura. Dopo 20 s di paura senza carezze comincia la malattia. Ogni 10 s in paura l’umore scende di 10; in malattia lo stesso calo si applica a umore ed energia. Il nutrimento scende di un solo punto ogni 10 s dalla schiusa. Dopo la cura ci sono 30 s per riportarlo ad almeno 20. |
| Quiete dopo Storm | Alla scadenza lo sciame torna direttamente Sveglio. |
| Fuori programma | Uso la tavola dedicata 475:2, tre scosse distanziate con ripetizione degli stessi intervalli. Una bozza in Ricerca Concept indica due secondi e un dispositivo vicino. Questa prova usa la finestra di ascolto configurabile e un solo CoreS3. |

[Tavola dei puntini](https://www.figma.com/design/uMThNVGuAmkCXapViaYS0x/ID26_Progetto-Tamagotchi?node-id=678-2) · [Ricerca Concept](https://www.figma.com/design/uMThNVGuAmkCXapViaYS0x/ID26_Progetto-Tamagotchi?node-id=302-227) · [Fuori programma](https://www.figma.com/design/uMThNVGuAmkCXapViaYS0x/ID26_Progetto-Tamagotchi?node-id=475-2) · [FSM](https://www.figma.com/design/uMThNVGuAmkCXapViaYS0x/ID26_Progetto-Tamagotchi?node-id=680-12) · [Unisono](https://www.figma.com/design/uMThNVGuAmkCXapViaYS0x/ID26_Progetto-Tamagotchi?node-id=578-3814)

## Soffio e taratura CoreS3

Nella preview spunta **Vicino**, regola **Intensità sonora** e tieni premuto **Soffio**. Il soffio resta misurabile. Il nutrimento aumenta di 2 punti per battito corretto e ogni Storm conquistato aggiunge 5 pallini arancioni. Durante Unisono i bisogni sono sospesi.

I valori attuali del firmware sono fascia audio normalizzata 0,115–0,70, filtro 45 ms, qualificazione 80 ms, prossimità LTR-553 200/155 conteggi e riferimento RMS 5000. Il comando seriale **i** riporta letture di soffio e ritmo. La scossa ritmica usa l’accelerazione sui tre assi dopo aver sottratto la gravità stimata: ingresso a 0,24 g e rilascio sotto 0,12 g. La scossa forte conserva la soglia di 2,0 g di scostamento dal modulo di gravità. Queste soglie di movimento e il suono vanno provati sul CoreS3 reale.

## Confrontare browser e CoreS3

Nel browser, il menu **Scala** alterna 320 × 240 pixel CSS e ingrandimento 4:3. Imposta lo zoom del browser al 100% per la prova nativa. **Griglia** e **Mirino** sono sovrapposizioni del browser ed escluderli rende il confronto visivo più diretto.

Sul CoreS3 con questo sketch, apri il **Monitor seriale** in Arduino IDE a **115200 baud**. Invia un comando alla volta.

| Comando | Funzione |
|---|---|
| `i` | Mostra scheda rilevata, rotazione, dimensioni, ritaglio, profondità e impostazione dell'ordine dei byte. Attesi rotazione 0, 320 × 240, ritaglio (0,0,320,240). |
| `d` | Mostra la vista **Diagnostica**. Controlla bordo su tutti e quattro i lati, cerchio al centro, angoli rosso/verde/blu/giallo e campioni in basso. |
| `f` | Mostra **Fotogramma di confronto**. Usa i valori iniziali, inclinazione zero, tempo fisso di 2 s e sequenza procedurale senza casualità. |
| `g` / `u` | Simula un evento Gioco / un invito locale a Unisono. |
| `o` | Attiva o rimuove la copertura simulata. In Spaventato, mantienila per 5 s. |
| `e` / `t` | Alterna energia 75/85 / variante Storm espansiva o intrusiva. Usa `g` per iniziare a giocare. |
| `n` | Porta il nutrimento a zero per la prova di Morto e rinascita. Da Sveglio, premi lo schermo ininterrottamente per 5 s dopo l'ingresso in Morto. La nuova generazione riparte con una bolla intatta. |
| `l` | Torna al funzionamento live. |
| `s` | Disattiva o riattiva l'IMU, inclusa la rilevazione della scossa. Il touch resta operativo in Live. |
| `c` | Riattiva l'IMU e ricalibra il neutro. Appoggia la scheda nella posizione neutra e tienila ferma fino al messaggio di conferma. La prima calibrazione si avvia anche all'accensione. |

Seleziona la stessa vista fissa nel menu **Vista** del browser. Confronta l'hash RGB565 mostrato accanto all'anteprima con quello nel Monitor seriale. L'hash riguarda il framebuffer prima del trasferimento LCD e prima delle sovrapposizioni del browser. Su Mac nativo e WebAssembly sono risultati uguali: diagnostica `8b9b2243`, fotogramma `c4963744`. Verifica separatamente i colori sul pannello, perché illuminazione, gamma e luminosità dei due schermi influiscono sull'aspetto anche a parità di pixel.

L'analisi del codice ha individuato tre punti: rotazione 1 forzata mentre il profilo CoreS3 di M5GFX usa 0 per il pannello in orizzontale, inclinazione X grezza applicata direttamente al disegno e interpretazione dei byte RGB565 lasciata all'impostazione implicita. Il firmware ora controlla le dimensioni effettive, azzera il ritaglio e invia il framebuffer intero a (0,0), con lettura esplicita delle parole RGB565 non pre-scambiate. L'asse Y nel disegno era già fisso a 120. L'IMU poteva spostare la creatura in orizzontale; l'eventuale spostamento verticale va verificato sul pannello con `d` e `f`. In Live, la calibrazione usa 64 campioni stabili, una zona morta di 0,06 g e un filtro passa-basso con costante di 150 ms.

## Arduino IDE
Segui https://docs.m5stack.com/en/arduino/m5cores3/program per configurare il board package e le librerie M5Unified/M5GFX. Usa le versioni del docente, se fornite, e registra le versioni effettive. Apri `CreatureLab/CreatureLab.ino`, seleziona il CoreS3 e la porta USB, premi Verifica. Solo dopo una compilazione riuscita, Carica. Un tocco breve fa scartare i punti; al quinto tocco in Sveglio lo sciame si spaventa. Il comando seriale `r` simula una scossa leggera senza usare l’IMU. Uno scorrimento dà una carezza; tenere premuto almeno un secondo e poi rilasciare da Sveglio avvia il gioco. In Morto, una pressione continua di cinque secondi avvia la rinascita e ripristina i bisogni. La generazione resta in memoria fino al riavvio.

Gli inviti abilitati attivano Unisono in locale per 8 s di default. La mano davanti al sensore di prossimità per 0,9 s attiva il sonno. Rimuoverla risveglia lo sciame. La copertura si simula anche con `o` sul CoreS3 e con **Coprire** / **Risveglio / Scoprire** nella preview. La soglia di prossimità per la mano va provata sul pannello reale. La trasmissione fra dispositivi richiede integrazione.

## Skill
La cartella `.agents/skills/creature-lab-m5stack/` contiene la skill aggiornata. Apri questa radice come progetto in Codex e richiama `creature-lab-m5stack` oppure descrivi l'esperimento. Non è una skill installata automaticamente. La cartella è nascosta nei file manager che nascondono i dotfile.

## Collaudo
Compilazioni WebAssembly con LLVM/LLD 23.1.6 e Arduino con M5Stack ESP32 3.3.10, M5Unified 0.3.0 e M5GFX 0.3.0 riuscite. Il confronto tra pannelli dopo il caricamento rimane da effettuare. Le tre forme e la palette sono sperimentali.
