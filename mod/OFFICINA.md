# Officina · pilota procedurale

Dalla radice del progetto avvia `./strumenti/gioca.sh`. Scegli Italiano, Officina · Esplorazione inserisci 42 e scegli la grafica. La stessa scelta è disponibile in inglese. La modalità esplorazione omette le guardie. La modalità combattimento aggiunge le guardie indicate nel JSON e usa la simulazione di ECWolf.

~~~bash
./strumenti/officina.sh
./strumenti/officina.sh it 42 visita classica
./strumenti/officina.sh it 42 visita avanzata
./strumenti/officina.sh it 43 azione
./strumenti/officina.sh en 005-generatore/esempi/42/mappa.json visita
~~~

## Grafica 006

Il selettore offre **Classica** con luce uniforme e **Avanzata** con profondità, lampade e ombre. Le animazioni VGA restano in entrambe. Il lanciatore diretto usa Avanzata se ometti la scelta. Riavvia la stessa mappa per cambiare modalità. Seme, modalità di gioco e versione del generatore determinano il piano. I due profili grafici condividono il PK3.

[Versione corrente e istruzioni di compilazione](../README.md)

## Obiettivo

Usa le frecce per muoverti e Spazio davanti ai pannelli. Cerca la chiave dorata nel deposito e apri il primo passaggio blindato. La chiave d'argento alla soglia della sala obiettivo apre la seconda serratura. Raggiungi il terminale con le tre frecce verdi e azionalo con Spazio. Le due serrature usano lo stesso modello di porta. Nel seme 42 parti rivolto a sud. La scorta iniziale è un passo avanti.

Il pannello di bronzo con tre barre turchesi scorre con Spazio. Puoi ignorare il passaggio segreto. Se tocchi il tesoro e hai abbastanza colpi, la spesa è automatica. Nei semi predefiniti costa tre colpi e frutta 1.000 punti. Premi Esc per il menu. Per cambiare seme, riavvia dal selettore.

## Conversione separata

~~~bash
python3 mod/converti.py 42
python3 mod/converti.py 005-generatore/esempi/43/mappa.json --lang en --combat
~~~

È necessario il progetto locale con Node 26, Python 3 e Pillow, il generatore 005, la palette preparata con `python3 strumenti/prepara-vga.py` e, per giocare, il motore e i dati WL6 già installati. Il convertitore stampa il percorso del PK3. Accetta i piani della 005 versione 1 con quantità di cura 10 e 20 e munizioni da 4 a 8 o 24. Valida il JSON prima della conversione. Un input senza soglia compatibile dopo l'obiettivo viene rifiutato. Il nome della mappa deriva dai byte di input e dalla modalità. Conserva il PK3 insieme ai salvataggi se modifichi generatore o materiali.

Ogni archivio contiene la geometria WDC3.1 64×64, un traduttore XLAT, le definizioni DECORATE, MAPINFO, ANIMDEFS, i materiali e un manifesto. Gli indici in melchior.json sono y × 64 + x. Le X sono casse solide. Luci e decorazioni restano attraversabili. Il generatore tratta i nemici con una simulazione semplificata, quindi il percorso certificato non garantisce di sopravvivere al combattimento.

Il laboratorio grafico di Grok resta indipendente. Le texture originali procedurali di officina.py usano 64×64 pixel, quantizzazione sulla palette del campione locale e otto fotogrammi per ventole, tubi con bolle e manometri, e terminale di uscita. I riflessi sono disegnati nei materiali. La build dedicata di ECWolf applica anche la luce locale e le ombre. La campagna originale continua a usare il programma di base.

## Prove ripetibili

- `./strumenti/prova-officina.sh` ricostruisce e avvia 42 in italiano e 43 in inglese. Controlla il contenuto dei due PWAD, i pixel di 12 fotogrammi per mappa e i percorsi delle 1.000 griglie convertite.
- `./strumenti/prova-porte.sh` usa archivi temporanei con corridoio rettilineo e input SDL simulato. Ispezionare le catture .re/prova0-*, prova1-* e prova2-*. I tre casi verificati hanno mostrato rispettivamente la prima porta chiusa, la seconda porta chiusa e la vittoria. Il tesoro ha lasciato 29 colpi dopo la scorta da 24 e gli 8 iniziali, accreditando 1.000 punti.
- Il seme 42 e il JSON di esempio hanno prodotto lo stesso PK3 byte per byte. Un JSON privo di intestazione è stato respinto.

Restano da verificare la navigazione manuale del selettore, il completamento dei livelli interi, il bilanciamento e i salvataggi. Questa è una prova preparatoria alla 006.
