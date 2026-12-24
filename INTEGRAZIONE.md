# Creature Lab CoreS3

Modulo C++11 condiviso, basato sul diagramma della macchina a stati e sulla tavola **Grammatica dello sciame #2** del PDF 4_4. Il modulo riceve i dati del gioco, aggiorna la FSM e produce cerchi colorati su un'area logica 320 × 240. Le forme sono procedurali.

## Consegna a Codex in VS Code

Apri la cartella del progetto Creature Lab e allega `creature_lab_core.h`, questa guida e, per la verifica su Mac, `creature_lab_test.cpp`. Puoi incollare questa richiesta:

> Integra creature_lab_core.h nel progetto Creature Lab aperto, seguendo INTEGRAZIONE.md. Prima leggi lo sketch, creature.h, l'adattatore WebAssembly, la preview e gli script di build. Mantieni gli entry point, i controlli della preview, le impostazioni della scheda e le interazioni esistenti. Collega entrambi i target allo stesso header fisico. Compila la preview e, se la toolchain è disponibile, anche lo sketch. Mostrami i file modificati, le verifiche riuscite e gli aspetti da provare sul CoreS3.

## Collegamento del modulo

1. Colloca l'header nella posizione già usata dal codice condiviso. Fai in modo che lo sketch e il build WebAssembly risolvano lo stesso file. Se `creature.h` espone già funzioni usate da JavaScript o dallo sketch, mantienilo come punto di accesso e adatta lì le chiamate esistenti.
2. Conserva un'istanza di `creature_lab::Core` per creatura. All'avvio chiama `reset(now, generazione)` con il clock e l'eventuale generazione già salvata. In Arduino, usa `millis()`. Nel browser, usa lo stesso riferimento monotono per l'intera sessione, per esempio `performance.now() >>> 0` sul lato JS.
3. Costruisci `Input` a ogni aggiornamento. Passa energia, umore e nutrimento nell'intervallo 0–100. Usa i riconoscitori esistenti per ricavare gli eventi, poi trasferisci gli effetti al modello dati esistente.

| Campo | Collegamento |
|---|---|
| `gioco` | Un impulso per evento di gioco riconosciuto |
| `scossaForte` | Un impulso per scossa intensa riconosciuta |
| `invito` | Un impulso per invito accettato dall'interfaccia esistente |
| `coperto` | Livello vero per tutto il tempo in cui la creatura è coperta |
| `premuto` | Livello vero per tutto il tempo della pressione destinata alla rinascita |
| `storm` | Variante selezionata all'ingresso in Storm |
| `Effects::deltaUmore` | Applica una volta al valore persistente e limita il risultato a 0–100 |
| `Effects::rinato` | Ripristina le statistiche di una nuova creatura e salva `generation()` se il progetto conserva la generazione |

Il modello esistente gestisce variazione delle statistiche, sensori, alimentazione, comunicazione e salvataggio. Se manca una routine di reinizializzazione, i valori predefiniti in `Input` (60, 60, 70) sono utilizzabili per ripartire. Ripristina il nutrimento al tick della rinascita, prima del successivo `update()`.

```cpp
creature_lab::Core creature;  // Istanza persistente, inizializzata in setup.

// Frammento del loop dopo aver acquisito gli input del progetto.
const auto effects = creature.update(now, input);
// Qui applica effects al modello esistente e ricava nutrimentoAggiornato.
// Al momento del disegno:
creature_lab::render(sink, creature.frame(now, nutrimentoAggiornato));
```

Puoi aggiornare la FSM alla frequenza degli input e disegnare a una frequenza separata. Mantieni gli impulsi fino al primo aggiornamento che li legge. I timer usano differenze tra interi a 32 bit e reggono il rollover di `millis()`. Le pressioni e le coperture partono dal primo campione vero nello stato pertinente e si azzerano al rilascio.

## Rendering sui due target

Il renderer usa coordinate assolute e il centro logico **(160, 120)**. Il sink deve implementare `clear(Rgb)` e `disc(x, y, r, Rgb)`. Inizia con l'adattatore grafico esistente. Per uno sketch che usa già M5Unified e una superficie RGB565, l'interfaccia minima è:

```cpp
template<class Surface>
struct CoreS3Sink {
    Surface& surface;

    void clear(creature_lab::Rgb c) {
        surface.fillScreen(creature_lab::rgb565(c));
    }

    void disc(int x, int y, int r, creature_lab::Rgb c) {
        surface.fillCircle(x, y, r, creature_lab::rgb565(c));
    }
};
```

Usa la rotazione in cui la superficie esistente misura 320 × 240 e passa il display o lo sprite già presente all'adattatore. Se usi uno sprite, presenta il frame completo a (0, 0). Il modulo non alloca framebuffer. Per il disegno diretto, misura i tempi e controlla lo sfarfallio soprattutto in Unisono. Il sink deve ritagliare i cerchi ai bordi del display.

Nella preview, collega il sink al backend esistente. Se renderizzi su Canvas 2D, imposta il buffer logico a 320 × 240, disegna le coordinate senza traslazione e scala la presentazione mantenendo il rapporto 4:3. Riutilizza l'eventuale conversione di palette da RGB565 per confrontare i colori. Se anteprima e display mostrano punti diversi, confronta prima la posizione di `disc(160, 120, 3, {255, 255, 255})` e controlla impostazioni di rotazione, ritaglio e offset dello sprite. L'inclinazione non trasla il renderer condiviso.

## Regole e interpretazioni da confermare

| Punto | Comportamento implementato |
|---|---|
| Guardia di Sveglio a 5 min | Dopo 5 min di permanenza, il primo aggiornamento con umore < 40 passa ad Annoiato. Se i 5 min devono essere un singolo evento, cambia questa valutazione. |
| Condizioni simultanee | In Salute, la malattia precede la scossa e la scossa precede l'invito. In Sveglio, il gioco valido precede la noia. In Gioco Fisico, energia > 80 precede il timeout. All'uscita da Storm, energia < 20 precede umore < 20. |
| Storia H* | Ripristina stato e tempo già trascorso, in pausa durante l'interruzione. Se spaventa la fine di Storm, coprire riporta a Sveglio per evitare di ripetere la scelta appena terminata. Entrando in Salute da Malato si parte da Sveglio. |
| Malattia e scossa | Le transizioni partono da In Salute, come disegnato. In Spaventato, il nutrimento viene rivalutato dalla FSM al ritorno in Salute. A nutrimento zero in Salute, il passaggio a Malato e poi a Morto avviene nello stesso aggiornamento. |
| Storm | La FSM ha uno stato Storm con due rese. Il chiamante sceglie la variante, espansiva per impostazione predefinita. Solo la transizione da scossa forte applica umore −10. |
| Unisono | Con `radioUnisono` si entra da qualsiasi stato e ci si resta finché la sessione è attiva, al massimo 60 s. Stato, età e bisogni sono sospesi e riprendono all'uscita. La prova locale dura 8 s. La sincronizzazione viene da `unisono_comune.h`; `Creature::followSession` è l'unico punto di collegamento. |
| Nascita / Affamato / Cooldown / Traccia | Sono fasi visive di Sveglio, con precedenza in quest'ordine. Nascita dura 2 s dall'avvio o dalla rinascita, Affamato richiede 20 ≤ nutrimento < 35, Cooldown dura 3 s dopo Storm → Sveglio e Traccia dura 15 s dalla fine di Unisono. La durata decorre anche quando la fase è nascosta. Puoi cambiare soglia e durate in `Config`. |

## Verifica

Esegui il test in una cartella di lavoro del Mac, con header e test affiancati. Tieni il file di test fuori dalla cartella dello sketch, perché contiene un proprio `main()`.

```sh
clang++ -std=c++11 -Wall -Wextra -Werror -pedantic creature_lab_test.cpp -o creature_lab_test
./creature_lab_test
```

Il test controlla soglie, alcuni percorsi temporizzati, interruzione della copertura, storia, rollover, rinascita, conversione RGB565 e produzione di cerchi per tutte le rese. Esce senza stampare quando riesce.

1. Ricompila WebAssembly con lo script già usato dal progetto e apri la preview tramite il suo server. Prova il punto centrale di riferimento e poi confronta forme e proporzioni con la tavola.
2. Pilota gli input dalla preview o tramite il sistema di debug esistente. Usa valori appena sotto, uguali e appena sopra le soglie. Prova le due varianti Storm, entrambe le uscite da Annoiato, un invito durante uno stato temporizzato e copertura o pressione interrotta a 4,9 s.
3. Apri lo sketch originale in Arduino IDE, seleziona la scheda e la porta USB che usi per il CoreS3, esegui Verifica e Carica. Se compare `no upload port provided`, seleziona una porta in **Strumenti → Porta** e ripeti il caricamento.
4. Sul CoreS3 controlla centro, clipping, ordine dei colori ed eventuale sfarfallio. Verifica che il sonno completi un respiro ogni 5 s e che Morto resti fermo fino alla pressione continua di 5 s. Confronta i due target con gli stessi input.

Il test C++ è passato anche con AddressSanitizer e UndefinedBehaviorSanitizer. Il modulo è stato compilato e collegato in un WebAssembly minimale. La preview del progetto e lo sketch sul CoreS3 richiedono verifica dopo l'integrazione.
