# HARDUINO · Confronto tra i due CoreS3

Apri CreatureLab/CreatureLab.ino. In Arduino IDE scegli M5CoreS3 e la porta USB del dispositivo da provare. Apri **Strumenti → Monitor seriale**, scegli **115200 baud** e **New Line**. Invia un comando per volta. Chiudi la tendina sul display durante le misure.

## Dispositivo di riferimento

Il suo firmware resta invariato. Invia `i` per le informazioni, `sd` per la lista, `b` per i tempi di ogni stato e `p` per le statistiche. Dopo dieci secondi invia di nuovo `p` per fermarle. I comandi `debug` e `radio` richiedono il nuovo sketch.

## Nuovo sketch

1. Invia `stato sveglio`, poi `debug`. Attendi la riga [DEBUG FINE]. Copia tutte le righe a partire da [DEBUG INIZIO] e indica quale scheda usi, che cosa senti e in quale momento noti scatti.
2. Ripeti con `stato storm`. Per confrontare i suoni prova `sd off` e poi `sd on`. Il volume generale si modifica con + e - e viene salvato. I comandi 1, 2 e 3 provano separatamente 550, 1000 e 1600 Hz. Usa un volume iniziale basso.
3. Per la rete accendi entrambe le unità fuori dalla modalità aereo. Chi propone deve essere nato, con energia maggiore di 80 e pausa conclusa; chi riceve può essere in qualsiasi stato. Invia `radio`, poi `debug` e subito `prova unisono` da una sola unità. Durante l’incontro invia `radio` per leggere la sessione e quanti altri partecipanti risultano annunciati. Verifica visivamente che anche l’altra scheda partecipi. L’avvio su una sola scheda non dimostra sincronizzazione. `stato unisono` è una prova locale di 8 s, senza radio.
4. `d` apre la diagnostica visiva, `f` il fotogramma fisso e `l` torna al live. `?` elenca i comandi. Evita `b` durante una misura: il benchmark compie lavoro extra e fa avanzare l’audio.

## Interpretare i dati

- [STAT] riporta i fotogrammi disegnati al secondo e i tempi medi/massimi in microsecondi per aggiornamento, disegno e trasferimento al display. Una tendina immobile può portare gli fps a zero. Il ciclo live punta a circa 30 fps (33 ms). `lcd` è il tempo che il ciclo spende per confrontare, copiare e aspettare il display; `invio` è la durata dell’ultimo trasferimento, svolto in parallelo.
- [DEBUG FINE] conta soltanto l’intervallo misurato. Interruzioni, invii respinti e campioni al limite dovrebbero restare a zero. Il picco PCM precede il volume dello speaker. Questi dati non misurano il suono nell’aria. [SD] vuoti conta gli esaurimenti del buffer dalla partenza. Il comando `sd` elenca i gruppi, `suona sveglio` forza un gruppo fino al cambio stato o a `sd on`, `k` regola il livello dei brani.
- [SCOSSA] riporta ogni picco oltre 3 g fuori dal gioco. Ne servono tre in un secondo per spaventare. Se compare quando la passi di mano o la appoggi, annota il valore.
- [RADIO] riporta stato radio, canale, vicini, sessione, pacchetti ricevuti e scartati e le condizioni per proporre. Se `scartati` cresce c’è un dispositivo con un altro protocollo. Confronta gli ID delle schede, che devono essere diversi: con `ID DOPPIO` fissane uno con `#define UNISONO_ID n` prima dell’include.

## microSD

A dispositivo spento inserisci la scheda originale oppure una seconda microSD FAT32 con la cartella **harduino** nella radice. Il lettore apre i WAV in sola lettura (PCM16 mono 22050 Hz). Senza scheda funziona il sintetizzatore integrato. La preview HTML usa il sintetizzatore condiviso senza il livello aggiuntivo della microSD.

Il lettore è ricostruito a partire dalla diagnostica del firmware di riferimento. I sorgenti del progetto di debug dell’11 dicembre hanno fornito il task audio separato, l’accordatura, il riverbero e le misure. La macchina a stati, la modulazione del tono e il protocollo ESP-NOW provengono dal progetto aggiornato.

## Installazione via USB con scheda già inserita

La procedura per il secondo CoreS3 usa il pacchetto Mac «Carica HARDUINO e suoni.command». Va tenuto insieme a installa.py, CreatureLab/ e microSD/harduino/ (21 WAV). Chiudi il Monitor seriale, collega il secondo dispositivo e avvia il file .command per ricompilare lo sketch incluso nel pacchetto e copiare i brani. L’installatore controlla l’identificativo della scheda e si ferma se trova un WAV con contenuto diverso a parità di nome. Verifica sia la lunghezza sia il CRC32. Per riprendere la sola copia esegui `python3 installa.py --solo-suoni` dalla cartella del pacchetto. Il trasferimento completo provoca un riavvio.

Dopo la prima installazione, il pulsante Carica di Arduino IDE aggiorna lo sketch lasciando i WAV sulla scheda. Per controllare i brani invia `sd` a 115200 baud. Se il volume è a zero, `+` lo porta a 10. Se si cambia microSD, occorre trasferire di nuovo i brani.
