# Wolfenstein 3D Redux

**Officina 041** · FPS procedurale per un giocatore · Pixel art VGA a 256 colori · Italiano e inglese

[Avvio rapido](#avvio-rapido) · [Compilazione](#compilare-officina) · [Comandi](#comandi) · [English build guide](docs/BUILD.md) · [GPLv3](LICENSE)

![Officina, corridoio industriale con ventola e illuminazione locale](docs/images/031-corrente.png)

Una spedizione inizia con un seme e tre piani industriali. Puoi attraversare un corridoio illuminato, togliere corrente al settore o cercare un varco di servizio. Una porta metallica richiede entrambe le mani. Forzarla richiede tempo, farla saltare può richiamare una pattuglia. Le risorse che consumi oggi ti mancheranno al piano successivo.

**Wolfenstein 3D Redux** è un progetto indipendente e non ufficiale basato su [ECWolf](https://github.com/ECWolfEngine/ECWolf). La campagna sperimentale si chiama **Officina**. Il generatore prepara i livelli prima dell’avvio. Il motore gestisce combattimento, illuminazione, oggetti e interazioni durante la partita.

> Per giocare serve una copia personale della versione DOS completa a sei episodi di Wolfenstein 3D. Il repository contiene sorgenti, patch, strumenti e immagini dimostrative. I dati commerciali, i pacchetti generati e gli eseguibili restano sul computer del giocatore. Per provare il generatore e il laboratorio VGA basta il codice qui pubblicato.

## Avvio rapido

Con Git e Node.js 26 puoi generare una mappa, controllarne il percorso e visualizzarla senza installare librerie JavaScript.

~~~sh
git clone https://github.com/Indr1d-C0ld/Wolfenstein-3D-Redux.git
cd Wolfenstein-3D-Redux
node 005-generatore/genera.mjs --seed 42 --out .re/demo42
node 005-generatore/valida.mjs .re/demo42/mappa.json
~~~

Apri `.re/demo42/anteprima.svg` nel browser. Per una vista interattiva apri [004-vga/index.html](004-vga/index.html) dal disco, scegli **Pianta** e importa `mappa.json`. Il laboratorio include anche una scena sintetica per confrontare illuminazione e resa cromatica.

| [Seme 42](005-generatore/esempi/42/mappa.json) | [Seme 43](005-generatore/esempi/43/mappa.json) |
|---|---|
| ![Pianta verificata del seme 42](005-generatore/esempi/42/anteprima.svg) | ![Pianta verificata del seme 43](005-generatore/esempi/43/anteprima.svg) |

Ogni pianta occupa **64 × 64 celle**. Il generatore separa geometria, incontri e decorazioni. Il validatore rilegge le celle finali, controlla il percorso verso la chiave e verifica che obiettivo, uscita e premio segreto restino nelle zone previste. Un percorso valido non garantisce di sopravvivere ai nemici.

[Formato, parametri e limiti del generatore](005-generatore/README.md) · [Laboratorio VGA](004-vga/README.md)

## La spedizione

1. **Scegli l’equipaggiamento.** Inizia in esplorazione per imparare la mappa oppure attiva il combattimento. Il seme 42 è il riferimento delle prove.
2. **Trova la chiave d’oro e attiva la caldaia.** Le stanze tematiche distribuiscono scorte, nemici, macchinari e ripari. Un passaggio segreto può valere la deviazione.
3. **Raggiungi la pompa.** Recupera la chiave d’argento e cerca l’uscita. Conserva munizioni e valuta se affrontare l’obiettivo secondario.
4. **Prepara il piano successivo.** Gestisci inventario, modificatori delle armi, esperienza e talenti. Una spedizione usa tre semi consecutivi.

### Combattimento e furtività

Le pattuglie reagiscono ai rumori, indagano nelle stanze vicine e possono individuare i caduti. In combattimento avanzato entrano in gioco caricatori, rinculo, raffiche, riposizionamento e cooperazione. I nemici élite e gli obiettivi facoltativi offrono rischi e ricompense aggiuntivi.

### Luce e impianti

| Corrente attiva | Emergenza |
|---|---|
| ![Corridoio con impianto attivo](docs/images/031-corrente.png) | ![Illuminazione di emergenza nello stesso corridoio](docs/images/031-emergenza.png) |

Circuiti, valvole e quadri collegano le stanze. Un guasto può cambiare la visibilità e richiamare chi prova a ripararlo. Vapore, fumo, incendi, ventilazione, acqua ed elettricità cambiano le condizioni di passaggio. Vetri, casse, barili e punti deboli delle pareti reagiscono agli urti.

### Mani e oggetti

![Dettagli nel motore della maniglia, della cassa, della leva e della valvola](docs/images/041-dettaglio.png)

La 041 aggiunge sette prese contestuali. La mano segue lateralmente la casella osservata. L’effetto di gioco si applica al contatto, dopo aver ricontrollato bersaglio e orientamento. Per annullare una presa prolungata lascia il comando prima dello scatto. Anche voltarsi o attaccare può interromperla.

| Oggetto | Gesto | Tempo al contatto a 70 tic/s |
|---|---|---|
| Porta scorrevole | Premi una volta. Restano necessari i requisiti della serratura. | 10 tic |
| Porta di servizio | Tieni premuto e forza la maniglia con l’altra mano in appoggio. | 33 tic integra, 28 o 23 se danneggiata |
| Cassa | Tieni premuto e solleva il coperchio. | 26 tic integra, 16 lesionata |
| Quadro | Premi per azionarlo o ripararlo. | 7 o 20 tic |
| Leva | Afferra e abbassa. | 13 tic |
| Valvola | Tieni premuto e ruota con entrambe le mani. | 30 tic in apertura, 40 per chiudere sotto pressione |
| Scorte | Premi per raccogliere. | 15 tic |

<details>
<summary>Guarda le sette sequenze di presa a confronto</summary>

![Tre pose per ciascuna presa della 041](docs/images/041-prese.png)

Ogni riga mostra avvicinamento, presa e applicazione della forza. Le animazioni usano 24 fotogrammi ciascuna, con alcune pose mantenute. La luce locale segue il settore in modalità avanzata.
</details>

### Traguardi

![Album dei traguardi con la prima medaglia sbloccata](docs/images/034-galleria.png)

L’album raccoglie **60 traguardi**. Le medaglie si rivelano allo sblocco. L’album delle partite normali si conserva localmente in `.re/traguardi034/` e rimane separato dalle prove automatiche.

## Compilare Officina

Il percorso di riferimento è **Linux x86-64 con layout Debian**. Servono Bash, Git, curl, dpkg-deb, compilatori C e C++, CMake, Ninja, Node.js 26, Python 3, Pillow, NumPy, SciPy, OpenCV, font DejaVu e le librerie runtime SDL2 e SDL2_mixer. Zenity serve per il menu grafico. Riserva diversi GB liberi per le risorse intermedie.

1. Dalla radice del progetto crea `pre_assets/Wolf3D/WOLF3D/WOLF3D/` e copia in questa cartella gli otto file della tua edizione registrata, con i nomi in maiuscolo.

~~~text
AUDIOHED.WL6    AUDIOT.WL6     GAMEMAPS.WL6   MAPHEAD.WL6
VGADICT.WL6     VGAGRAPH.WL6   VGAHEAD.WL6    VSWAP.WL6
~~~

2. Prepara ECWolf, genera le risorse e compila il gioco. Il primo passaggio richiede rete per i sorgenti e le dipendenze mancanti. Lo script verifica i [digest dei pacchetti SDL](strumenti/dipendenze.sha256). Il secondo legge la palette dalla revisione fissata di ECWolf e ricostruisce i pacchetti locali. Può richiedere diversi minuti.

~~~sh
bash strumenti/compila-010.sh
bash strumenti/assets041.sh
python3 strumenti/compila024.py --041 --qa
~~~

3. Avvia il menu e scegli **041 · Prese e resistenza**. Le altre voci sono esperimenti precedenti e possono richiedere compilazioni separate.

~~~sh
./strumenti/gioca.sh
~~~

Per saltare il menu esegui uno dei seguenti comandi.

~~~sh
# Esplorazione in italiano
./strumenti/contatto041.sh it 42 visita avanzata avanzata wasd

# Combattimento in italiano
./strumenti/contatto041.sh it 42 azione avanzata avanzata wasd

# English, classic lighting and advanced combat
./strumenti/contatto041.sh en 43 azione classica avanzata wasd
~~~

Gli argomenti sono lingua, seme, modalità, grafica, combattimento e comandi. Grafica e combattimento si configurano separatamente. I profili sono sotto `.re/run/`. Conserva i salvataggi prima di ricreare l’ambiente di compilazione.

[Guida in inglese con versioni, dipendenze e risoluzione dei problemi](docs/BUILD.md)

## Comandi

| Tasto nel profilo WASD | Azione |
|---|---|
| W A S D · mouse · Maiusc | Movimento, visuale, corsa |
| Clic sinistro · R · 1–4 | Attacco, ricarica, selezione arma |
| E o clic destro | Usa. Mantieni per porte di servizio, casse e valvole. |
| C · Q | Accovacciati, lancia una moneta |
| C + Z | Azione furtiva alle spalle di un avversario ignaro |
| X · L | Trascina o lascia, nascondi presso un armadietto |
| B · H | Carica di demolizione, kit medico |
| I · J · P · G | Inventario, diario, progressione, traguardi |

## Verifiche ripetibili

~~~sh
(cd 004-vga && node test/run.mjs)
(cd 005-generatore && node --test)
node strumenti/verifica-005.mjs

# Dopo la compilazione con --qa
bash strumenti/banco041.sh
python3 strumenti/test041.py
python3 strumenti/anteprima041.py
bash strumenti/resistenza041.sh
~~~

La galleria locale viene scritta in `analisi/041-banco.html`. I fotogrammi grezzi occupano diverse centinaia di MB.

| Prova di riferimento | Risultato e copertura |
|---|---|
| Laboratorio VGA | 55 prove, nessun pixel fuori palette nel campione sintetico |
| Generatore | 30 test e 1.000 semi verificati, con 492 porte verticali e 508 orizzontali |
| Prese | 168 fotogrammi rigenerabili, interruzione, serratura, cassa lesionata e porta danneggiata |
| Spedizione 42–44 | Percorsi automatici completati in esplorazione e combattimento. La replica di combattimento accelerata ha raccolto sette reliquie. |

Le prove usano percorsi prestabiliti e posizioni di controllo. La sensazione del peso, il bilanciamento e i contatti da angoli obliqui richiedono ancora partite manuali. Le mani sono sprite bidimensionali. Il generatore opera prima della partita. Questa versione è per giocatore singolo.

## Struttura e contributi

| Percorso | Contenuto |
|---|---|
| [004-vga](004-vga/) | Laboratorio browser e test del renderer sintetico |
| [005-generatore](005-generatore/) | Generazione, validazione, SVG ed esempi |
| [mod](mod/) | Generatori di risorse, conversione delle mappe e testi italiani |
| [mod/renderer](mod/renderer/) | Patch e moduli C++ per ECWolf |
| [strumenti](strumenti/) | Compilazione, avvio, integrazione incrementale e collaudi |

Per segnalare un problema indica il tag, il seme, il piano, la lingua, le modalità grafiche e di combattimento e i passi per riprodurlo. Per le modifiche artistiche mantieni i bordi netti, la leggibilità delle sagome e i gruppi di pixel coerenti con il materiale. Evita segni decorativi simili a caratteri. Non allegare file WL6, pacchetti contenenti risorse estratte o salvataggi personali.

I tag [generator-005](https://github.com/Indr1d-C0ld/Wolfenstein-3D-Redux/tree/generator-005) e [v0.41.0](https://github.com/Indr1d-C0ld/Wolfenstein-3D-Redux/tree/v0.41.0) identificano rispettivamente il generatore autonomo e la prima pubblicazione di Officina 041.

## Licenza e riconoscimenti

Il codice originale di Redux è pubblicato sotto [GNU GPL versione 3](LICENSE) (`GPL-3.0-only`). Il progetto integra modifiche per [ECWolf, revisione 8fbaf4e](https://github.com/ECWolfEngine/ECWolf/tree/8fbaf4e47c2e0314840bed557287bd505c80d7ce). Le porzioni di codice a monte mantengono le rispettive [attribuzioni e condizioni](docs/ECWolf-NOTICES.txt).

Wolfenstein 3D è opera di id Software. Nomi, marchi e contenuti del gioco appartengono ai rispettivi titolari. Le immagini documentano il progetto in esecuzione e non concedono diritti sui materiali originali rappresentati. La licenza del codice non si estende ai dati commerciali o alle risorse da essi ricavate.

Il laboratorio 004 e il generatore 005 sono nati con il contributo di Grok e ChatGPT nel flusso di sviluppo AIs Orchestra. La compilazione e il gioco non richiedono account IA.
