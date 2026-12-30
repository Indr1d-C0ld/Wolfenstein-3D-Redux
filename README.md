# Wolfenstein 3D Redux

**Officina** · FPS procedurale per un giocatore · Motore proprio in C++20 e SDL3 · 960 × 540 · Pixel art a 256 colori

[Scaricare](#scaricare) · [Compilare](#compilare) · [Il gioco](#il-gioco) · [Officina 041 per ECWolf](#officina-041-la-versione-per-ecwolf) · [English guide](docs/BUILD.md) · [GPLv3](LICENSE)

![Il colonnello Varn, uno dei cinque comandanti](docs/images/050-castellano.png)

Una notte, nove piani, tre comandanti. Si entra alle 22 in un complesso che cambia a ogni partita: castello, bunker, officine, cisterne e scalo ferroviario nascono da un seme, con le loro chiavi, i loro segreti e un presidio di persone diverse fra loro. Si può passare al buio con il coltello o spazzare i corridoi con la rotante, e il presidio impara come giochi. Alle 6 fa giorno.

**Wolfenstein 3D Redux** è un progetto indipendente e non ufficiale, un omaggio ai giochi DOS in VGA e soprattutto a Wolfenstein 3D. **Per giocare non serve il gioco originale**: motore, figure, armi, livelli, suoni e musica stanno in questo repository. I testi sono in italiano.

> Una notte si gioca dall’inizio alla fine, ma finora l’hanno percorsa le prove automatiche e un giocatore simulato. Ritmo e difficoltà vanno ancora tarati con partite a mano: le segnalazioni sono benvenute, e il [riepilogo della notte](#raccontare-una-partita) serve a questo.

## Scaricare

I pacchetti pronti stanno fra le [release](https://github.com/Indr1d-C0ld/Wolfenstein-3D-Redux/releases). Il più recente è [Officina 0.65.0](https://github.com/Indr1d-C0ld/Wolfenstein-3D-Redux/releases/tag/v0.65.0).

| Sistema | File | Come si avvia |
|---|---|---|
| Debian 13 a 64 bit | `officina_0.65.0_amd64.deb` | `sudo apt install ./officina_0.65.0_amd64.deb`, poi «Officina» nel menu dei giochi |
| Linux a 64 bit, altre distribuzioni (glibc 2.38 o successiva: Ubuntu 24.04, Fedora 39, Arch) | `Officina-0.65.0-linux-x86_64.tar.gz` | si estrae e si avvia `./officina`; SDL3 è dentro |
| Windows 10 (1903 o successiva) e 11 a 64 bit | `Officina-0.65.0-windows-x64.zip` | si estrae tutto e si apre `officina.exe` |

Accanto a ogni file c’è la sua impronta SHA-256. Serve un processore dal 2009 in poi. Il programma per Windows non è firmato: se SmartScreen avvisa, «Ulteriori informazioni» e poi «Esegui comunque». Finora è stato provato solo sotto Wine.

Notte, carriera, mappe e opzioni restano in `~/.local/share/Officina/stanza042` su Linux e in `%APPDATA%\Officina\stanza042` su Windows. Le istantanee di `F12` vanno nella cartella Officina dentro Immagini.

Un salvataggio che non si legge più non viene mai coperto: il gioco lo rinomina in `notte.txt.illeggibile` (o `profilo.txt.illeggibile`), lo dice nel titolo e ne comincia uno nuovo. Le copie successive prendono un numero.

![Il titolo dopo un avvio andato male: la mod è stata spenta e la notte illeggibile messa da parte](docs/images/064-avvisi.png)

## Compilare

Servono Git, CMake, Ninja, un compilatore C++20 e SDL3 3.2 o successiva. Il percorso provato è Linux x86-64. Su Debian 13 i pacchetti sono `git cmake ninja-build g++ libsdl3-dev`. Senza SDL3 si costruiscono solo le prove e il banco di misura.

~~~sh
git clone https://github.com/Indr1d-C0ld/Wolfenstein-3D-Redux.git
cd Wolfenstein-3D-Redux
bash engine/costruisci.sh
engine/build/officina data
~~~

Le prove e le misure si lanciano dalla stessa cartella.

~~~sh
engine/build/prove                 # 261 prove, più `ascolto` per il suono: vita del complesso, file guasti, fisica, regole, il Mulino, mod, rovine, armi per pezzi, impostazioni, armi, generatore, cisterne, treni, partite simulate, incarichi, addestramento, editor, obiettivi, 256 colori
engine/build/officina-banco data tempi 8
~~~

I pacchetti si rifanno da un’esportazione pulita di git. Per Windows servono [llvm-mingw](https://github.com/mstorsjo/llvm-mingw/releases) e l’archivio MinGW di [SDL3](https://github.com/libsdl-org/SDL/releases).

~~~sh
strumenti/pacchetti/prepara.sh deb v0.65.0
strumenti/pacchetti/prepara.sh linux v0.65.0
LLVM_MINGW=… SDL3_MINGW=…/x86_64-w64-mingw32 strumenti/pacchetti/prepara.sh windows v0.65.0
~~~

## Il gioco

![La Fonderia nel nuovo motore, 960 × 540 a 256 colori](docs/images/043-fonderia.png)

Officina gira su un motore scritto da zero in **C++20 e SDL3**, a **960 × 540** e **256 colori**. Dal titolo si comincia una **notte di nove piani**, si gioca un livello solo o si apre l’**editor di mappe**.

- **Architettura.** Pavimenti e soffitti ad altezze diverse, passerelle con grate trasparenti, volte a botte, colonne tonde, cortile sotto la pioggia, pozzanghere che riflettono.
- **Acqua.** Nelle Cisterne un solo pelo d’acqua sale e scende con le pompe: rallenta, nasconde, porta la corrente.
- **Treni.** Nello Scalo i convogli passano da soli: travolgono chi trovano, coprono gli spari, si fermano e si chiamano dal segnale.
- **Luce.** Lampade colorate con rimbalzi e ombre, calcolate all’avvio. Il quadro elettrico spegne la stanza: chi resta al buio si vede meno.
- **Otto armi.** P38, MP40, K98, rotante, doppietta, balestra, pistola lanciarazzi e lanciafiamme, ognuna con un modo suo di giocare. **Quasi nessuna è uguale a un’altra**: ogni esemplare nasce da un seme, con officina, sezioni, materiali, usura e matricola suoi. Le ricariche hanno da 18 a 24 quadri, i pezzi montati si vedono in mano, e più un’arma si usa più la si conosce.
- **Bottino.** Cinque livelli di rarità, pezzi da montare, sei tasche e una bottega fra un livello e l’altro.
- **Combattimento.** Colpi alla testa, al braccio e alla gamba, ricarica attiva, granate, coltello, corpi da nascondere. Ogni materiale risponde ai colpi a modo suo.
- **Nemici.** Ognuno ha un nome e un carattere. L’ufficiale divide i compiti fra i suoi, il cane segue l’odore, e il presidio impara come giochi. Ogni gesto è disegnato da tutti i lati: si vede a chi stanno sparando.
- **Vita del complesso.** Quando nessuno li disturba, i soldati mangiano, dormono, fumano, scrivono e parlano fra loro. Chi ascolta senza farsi vedere impara dov’è una chiave, una cassa, un passaggio.
- **Carriera.** Quaranta livelli, venticinque perizie, trenta reperti da collezione, statistiche e albo delle notti migliori.
- **Incarichi.** Su ogni piano un lavoro diverso, facoltativo: dal forziere da aprire a orecchio al deposito da far saltare. Chi lo fa trova cambiato il piano dopo.
- **Rovine.** I muri si sfondano, le colonne si abbattono, i tavoli diventano ripari e quasi tutto si può scagliare.
- **Fisica.** Ogni mobile ha un peso: si spinge, rotola, si impila, cade addosso a chi c’è sotto e ne trascina altri.
- **Il Mulino.** Una casa fra una notte e l’altra: stanze da ricostruire, armi da conservare, poligono, contratti e chi hai liberato.
- **Obiettivi.** Centosessantotto, ognuno con la sua icona in pixel art e un avviso in gioco.
- **Mod.** Immagini, suoni, palette, mappe, regole e dialoghi tuoi in una cartella, da accendere e ordinare dentro il gioco.
- **Suoni delle armi.** Spari registrati dal vero, con più riprese per arma, l’eco della stanza e ricariche gesto per gesto.
- **Musica.** Nove brani suonati da un sintetizzatore FM scritto per il gioco, più tesi quando scatta l’allarme.

Comandi: WASD e mouse, clic per sparare, `1` `2` `3` o rotella per cambiare arma, `R` ricarica, `E` usa e prende (per un incarico si tiene premuto), `V` o tasto destro coltello, `Z` o primo tasto laterale mira con il fucile, `G` o tasto centrale granata, `X` afferra oggetti e corpi, `clic` li scaglia, `H` cura, `I` inventario, `Spazio` salta, `Ctrl` si abbassa, `Maiusc` cammina, `TAB` pianta, `F2` cambia aspetto, `F3` misure, `F11` schermo intero, `F12` istantanea. Tranne `Esc` e i tasti funzione, si cambiano tutti dalle impostazioni.

### Impostazioni

Si aprono dal titolo e dalla pausa, e ogni cambiamento vale subito. Sette pagine: schermo, immagine, interfaccia, audio, mouse e gamepad, comandi, gioco.

![La pagina dello schermo, con riempimento, pixel, monitor e colore](docs/images/058-impostazioni.png)

- **Schermo.** L’immagine riempie la finestra a qualunque misura. Si sceglie se mantenere il 16:9, stirarla su tutto lo schermo o usare solo multipli interi. I pixel possono restare uniformi, netti o morbidi; ci sono righe da tubo catodico, limite di immagini al secondo, luminosità, contrasto, colore e ombre.
- **Immagine.** Campo visivo, dondolio del passo, scossa e lampi delle esplosioni, quantità di detriti e di macerie disegnate, graffi e tacche sulle armi.
- **Interfaccia.** Quadro completo, essenziale o nascosto; forma, colore e grandezza del mirino; inviti, messaggi e carattere dei nemici si spengono uno per uno. I sottotitoli di chi parla sono grandi, piccoli o spenti.
- **Audio.** Volumi separati per musica, effetti, ambiente, voci e menu, larghezza dello stereo ed eco delle stanze.
- **Gioco.** Velocità di tutta la partita dal 50 al 200%, senza toccare quella del mouse; andatura, mira da tenere o da alternare, ricarica automatica, pausa in secondo piano.
- **Comandi.** Venticinque azioni, ognuna con due tasti di tastiera o mouse e un pulsante del gamepad. Un tasto fa una cosa sola: se era già preso passa alla voce nuova, e il gioco dice quale è rimasta senza. Inviti e lezioni mostrano i tasti scelti.

![La pagina dei comandi, con due tasti e un pulsante del gamepad per ogni azione](docs/images/058-comandi.png)

### Le mod

![La Fonderia con la mod Edera, i muri di mattoni coperti dai rampicanti](docs/images/059-edera.png)

Una mod è una cartella con immagini PNG, suoni WAV, palette, mappe dell’editor e due file di testo: uno con le misure di armi, nemici, ambiente, fisica e vita del complesso, uno con i dialoghi dei soldati. Non si compila niente e non contiene codice.

- **Dalla pagina Mod**, nel titolo, si accendono, si ordinano, se ne crea una da cui partire e si guardano e copiano i materiali del gioco.
- **Un file sbagliato non ferma niente.** Si salta, e la pagina dice quale e perché, con la riga.
- **Se il gioco cade mentre carica una mod**, al riavvio la spegne e dice quale era. Lo stesso vale per una mappa tua.
- **La carriera non si falsa.** Chi cambia le regole gioca su una copia.
- **Tre esempi già dentro:** Edera, Cinegiornale in bianco e nero, Colpo secco con armi più letali.

![La pagina delle mod](docs/images/059-mod.png)

La guida è in [docs/MOD.md](docs/MOD.md), con tutti i nomi e i limiti.

### La prima notte

![Il corpo di guardia dell’addestramento, con la scheda della lezione in alto a sinistra](docs/images/055-lezione.png)

Chi comincia trova in cima al menu **La prima notte**: un avamposto scritto a mano, nove stanze e diciotto lezioni brevi, una alla volta. Una scheda dice che cosa fare e disegna i tasti giusti, quelli della tastiera o del gamepad. La lezione è superata quando il gesto riesce davvero.

- **Che cosa insegna.** Mirare, ricaricare a tempo, curarsi, scegliere da una cassa, restare al buio, colpire alle spalle, spostare un corpo, lanciare una granata, svolgere un incarico, sfondare una porta con la doppietta.
- **È facoltativa.** Si può passare oltre in ogni momento: quello che resta indietro è segnato come saltato, e alla fine l’elenco ricorda con quali tasti si fa.
- **Chi cade riprende dalla stanza in cui era.** Le stanze già passate restano vuote.
- **Non conta niente.** Nessuna esperienza, nessun obiettivo, nessuna statistica. Resta nel menu per chi vuole ripassare.

![Le diciotto lezioni alla fine, con i tasti di quelle saltate](docs/images/055-quaderno.png)

### Una notte nel complesso

![La mappa della notte: tre distretti, strade a bivi e un comandante in fondo a ciascuno](docs/images/050-notte.png)

Si entra alle 22 e alle 6 fa giorno. In mezzo ci sono nove piani in tre distretti, pescati fra cinque: castello, bunker, officine, cisterne e scalo. Li collegano dei bivi. Di ogni piano vedi prima il carattere, la misura, la forza del presidio, quello che ci puoi trovare e l’incarico che ti aspetta.

- **Sei caratteri di piano.** Guarnigione, arsenale, corsia, caveau, buio e comando cambiano nemici, bottino e luce.
- **L’orologio.** Un piano piccolo costa mezz’ora, uno grande più di un’ora. Riposare rende salute e costa 45 minuti. Dopo l’alba il presidio sale di grado.
- **Cadere non chiude la notte.** Torni alla sosta, perdi mezz’ora e scegli se ritentare, comprare o cambiare strada. Il comandante conserva una parte delle ferite.
- **L’ufficiale che ti ha visto.** Se resta vivo ti ritrova al piano dopo, promosso e con lo stesso carattere.
- **Si riprende quando si vuole.** La notte si salva da sola a ogni sosta.

#### Raccontare una partita

A notte finita **Copia il riepilogo**, oppure `C` sulla mappa durante una sosta, mette negli appunti un testo breve da incollare dove si vuole: seme, rigore e livello, poi piano per piano tempo, voto, nemici, mira, danni subiti e da chi, salute e incarico. Non contiene nomi né dati del computer, e il gioco non lo manda a nessuno. Incollato in una [segnalazione](https://github.com/Indr1d-C0ld/Wolfenstein-3D-Redux/issues), con due righe di impressioni, aiuta a tarare la difficoltà.

In fondo a ogni distretto il montacarichi parte solo quando chi comanda è a terra. Ognuno ha un gesto che avvisa e un momento in cui resta scoperto.

| Colonnello Varn, il Castellano | Dottor Raske, il Primario |
|---|---|
| ![Il Castellano con le due rotanti](docs/images/050-castellano.png) | ![Il Primario fra i vapori delle sue fiale](docs/images/050-primario.png) |
| Spazza la sala con due rotanti, poi deve lasciarle raffreddare. La corazza regge finché non si apre. | Tiene le distanze, lancia fiale di vapore velenoso e sveglia i suoi soggetti. |

| Mastro Grell, il Fonditore | Commodoro Sund, il Palombaro |
|---|---|
| ![Il Fonditore fra gli sfiati della fonderia](docs/images/050-fonditore.png) | ![Il Palombaro nella sua vasca allagata](docs/images/056-palombaro.png) |
| Tira granate a parabola. Da vicino batte il martello, che si evita con un salto. | Lancia fiocine e, ferito, apre le chiuse. Pianta la fiocina nell’acqua e la scarica prende chi ci sta dentro. L’elmo devia i colpi, le bombole sulla schiena no. |

| Kehr, il Capostazione |
|---|
| ![Il Capostazione con la lanterna mentre il treno attraversa la sala](docs/images/057-capostazione.png) |
| Spara, tira lanterne che incendiano e fischia: il treno arriva subito. I binari valgono anche per lui, e se il convoglio lo prende resta scoperto a lungo. |

### Le Cisterne

![Una cisterna allagata, con la passerella, la boa e la barca](docs/images/056-cisterna.png)

Più di una notte su due uno dei distretti è quello delle Cisterne: vasche fra i pilastri, passerelle, sale delle pompe, canali lungo i corridoi.

- **L’acqua sale e scende.** Il livello è uno solo per tutto il piano. Un volantino rosso ferma o riaccende le pompe, e l’acqua ci mette circa mezzo minuto. Se stacchi la corrente le pompe si fermano, e sale lo stesso.
- **Starci dentro.** Si va piano e si fa rumore. Abbassati si dà meno nell’occhio, e un caduto rimasto sott’acqua non lo trova nessuno. Il fuoco si spegne, barche e boe galleggiano.
- **I cavi scoperti.** Sfrigolano, poi scaricano: chi è nell’acqua lì vicino prende la scossa, presidio compreso. All’asciutto, o senza corrente, non succede niente.

| Pompe accese: il fondo quasi asciutto | La sala delle pompe, con il comando |
|---|---|
| ![La vasca con l’acqua bassa](docs/images/056-asciutta.png) | ![Il volantino delle pompe e un’idrovora](docs/images/056-pompe.png) |

### Lo Scalo

![Un convoglio attraversa la stazione fra le banchine](docs/images/057-treno.png)

Tre notti su quattro uno dei distretti è lo Scalo: stazioni con le banchine, rimesse, gallerie nel buio, orologi fermi quasi a mezzanotte e tabelloni delle partenze.

- **I treni passano da soli.** Il semaforo diventa rosso, la campana suona e tre secondi dopo arriva il convoglio. Travolge chi sta sui binari, te compreso, e spazza via ciò che ci hai lasciato.
- **Il presidio li conosce.** Chi è sveglio si scansa. Chi dorme e i mutanti no. Chi sta mirando ci mette di più.
- **Mentre passa.** Toglie la vista, ferma i proiettili e copre i rumori: è il momento per sparare senza farsi sentire o per attraversare la sala.
- **Il segnale.** Una leva a muro blocca la linea o la riapre. Quando la riapri chiami il treno.

| La locomotiva esce dalla galleria | Il comando del segnale |
|---|---|
| ![La locomotiva con i fanali accesi](docs/images/057-arrivo.png) | ![La leva del segnale in una rimessa](docs/images/057-segnale.png) |

### Gli incarichi

![Le valvole della radio si staccano tenendo premuto E](docs/images/053-radio.png)

Sui sei piani senza comandante c’è un lavoro da fare. Non è obbligatorio: il montacarichi parte lo stesso. Ma ognuno cambia il piano dopo, e la mappa della notte dice prima quale incarico trovi su ogni strada e che cosa ne viene.

| Incarico | Come si fa | Il piano dopo |
|---|---|---|
| Far tacere la radio | Si staccano le valvole, o si fa a pezzi | Nessuno chiama aiuto, e la tua fama pesa la metà |
| Le carte nel forziere | Si cercano gli scatti a orecchio. Un ufficiale ha in tasca la combinazione. L’esplosivo apre, ma brucia le carte | La pianta è completa, passaggi segreti compresi |
| Far saltare il deposito | Si trova la carica, si posa, si hanno trenta secondi. Una granata non aspetta | Un uomo su cinque manca, e nessuno ha granate |
| Il prigioniero | Gli si tagliano le corde | Ti cura, e al bivio apre tutte le strade |
| Il dispaccio | Lo porta un ufficiale. Se ti scopre e gli lasci il tempo, lo brucia | Gli ufficiali sono altrove, al loro posto guardie semplici |
| Fermare i generatori | Si chiude il carburante a ogni motore, o si spacca. Fermi tutti, le porte magnetiche si sganciano | Le lampade sono quasi tutte spente |
| Distruggere le colture | Si svuotano i cilindri, o si rompono da lontano: il vapore è velenoso | I mutanti dormono in piedi, e gli altri sentono la metà |

- **Con calma o alla svelta.** Il gesto si fa tenendo premuto `E`, e un colpo addosso lo interrompe. Rompere è più rapido, ma si sente.
- **Si trovano a orecchio.** La radio gracchia, il motore batte, il cilindro gorgoglia, il prigioniero bussa. Sulla pianta il segno compare quando li hai visti.
- **Anche nei livelli singoli.** L’incarico si sceglie dal menu, si lascia a sorte o si toglie, e il vantaggio vale per il livello dopo.
- **Anche nell’editor.** Gli oggetti degli incarichi hanno una famiglia loro, e a un ufficiale si può mettere in tasca il dispaccio o la combinazione.

| La miccia corre | Il prigioniero | Le colture |
|---|---|---|
| ![Trenta secondi per allontanarsi dal deposito, con una guardia ancora in piedi](docs/images/053-miccia.png) | ![Le corde del prigioniero si tagliano tenendo premuto E](docs/images/053-prigioniero.png) | ![Lo scarico di un cilindro si apre a mano, quasi in silenzio](docs/images/053-colture.png) |

![Sei oggetti degli incarichi, sopra come si trovano e sotto a lavoro fatto](docs/images/053-oggetti.png)

Il giocatore simulato ha giocato le stesse 180 notti due volte, 60 per ogni stile. Facendo gli incarichi impiega circa due minuti in più a notte e cade quanto prima, in media 0,6 volte: il vantaggio ripaga il rischio, non regala la notte. Tutte e 360 arrivano in fondo.

### Chi hai davanti

Ogni nemico nasce dal seme con una **tempra** e sette doti: coraggio, furia, prudenza, disciplina, acume, occhio e mano. La classe fissa i limiti. Una guardia può essere coraggiosa, ma non quanto una SS; un mutante non conosce la prudenza.

| Tempra | Che cosa fa |
|---|---|
| Spavaldo | ti viene addosso, soprattutto se ricarichi |
| Cauto | spara dall’angolo e tiene la distanza |
| Ligio | esegue gli ordini; senza ufficiale si perde |
| Nervoso | sente tutto, spara male, può scappare |
| Cacciatore | capisce dove vai, ti gira attorno e non chiama |
| Vendicativo | se cade un compagno non ragiona più |
| Freddo | aspetta al varco con l’arma puntata |
| Svogliato | guarda poco e smette presto di cercare |

- **Si capiscono guardandoli.** Tieni qualcuno nel mirino per un momento e ne leggi nome e tempra. Riconoscerla rende esperienza.
- **Il presidio impara.** Chi si apposta sempre dietro lo stesso angolo viene aggirato e riceve granate. Chi corre addosso trova qualcuno ad aspettarlo. La fama passa da un piano all’altro e si legge sulla mappa, alla voce «Di te si dice».

### La vita del complesso

![Due soldati seduti alla stessa tavola, e altri due più in là](docs/images/065-mensa.png)

Il presidio ha una notte da passare. Ognuno ha fame, sonno, freddo, voglia di fumare e di compagnia, e il suo carattere decide quanto ci mette a cedere: lo svogliato si siede spesso, il ligio resta al suo posto. All’arrivo circa metà di loro sta già facendo altro.

- **Dodici faccende.** Mangiano e riposano dove c’è una tavola, dormono dove c’è una branda, si scaldano alla stufa, bevono, si lavano, scrivono, riparano valvole, fumano contro un muro, parlano. Gli ufficiali passano a ispezionare e svegliano chi dorme; chi ha finito il giro cerca qualcuno che gli dia il cambio.
- **Chi è occupato vede e sente meno**, e ci mette un momento ad alzarsi. Chi dorme non vede niente, ma si sveglia col rumore.
- **Le lampade.** Una lampada spenta a mano non passa inosservata: qualcuno viene a riaccenderla, da solo. Alla seconda volta capisce che non è stato il vento.

| A letto | Fra le carte |
|---|---|
| ![Un soldato addormentato sulla branda, con gli stivali a terra](docs/images/065-branda.png) | ![Un ufficiale chino su un tavolo](docs/images/065-carte.png) |

**Le voci.** Quando non sanno che ci sei, parlano. Da lontano è un brusio; entro nove passi, porte e muri compresi, si capiscono le parole e compaiono i sottotitoli.

![Due guardie si parlano davanti a un tavolo, con i sottotitoli](docs/images/065-voci.png)

- **Centoquattro conversazioni.** Quasi metà sono chiacchiere. Le altre dipendono da ciò che succede: chi manca all’appello, la luce che non torna, come giochi tu.
- **Alcune dicono qualcosa di vero**: chi ha la chiave e dove sta, dov’è una cassa, un passaggio, la leva, il lavoro del piano, il punto debole di chi comanda. La notizia si segna sulla pianta e resta finché non serve più.
- **La pagina «Voci» del fascicolo** conserva quelle sentite fino in fondo. Prima vengono dette quelle che non conosci.

![La pagina Voci del fascicolo, con le conversazioni divise per argomento](docs/images/065-fascicolo.png)

Quanti si distraggono, quanto parlano e quanto dormono si regola con una mod, e con un’altra si aggiungono dialoghi. In 60 piani simulati, con gli stessi semi, il giocatore automatico ne vince 49 con la vita del complesso e 45 senza: una differenza che può essere solo caso.

### Che cosa lascia un colpo

![Lo stesso colpo su ferro, legno, saracinesca, mattone, vaso, lampada, botte e pentole](docs/images/050-effetti.png)

- **Sedici materie.** Pietra, mattone, legno, ferro, vetro, stoffa, coccio, acqua, vino e altre hanno ciascuna sbuffo, schegge, segno e suono propri.
- **Gli arredi si rompono.** Il vaso va in cocci, la botte perde vino, il tubo sfiata vapore. Una lampada rotta si spegne davvero: la stanza resta al buio e chi è di guardia ti vede meno.
- **I corpi rispondono.** Il sangue arriva sul muro dietro, il colpo spinge, uno scoppio sposta anche i caduti.
- **Ogni arma ha la sua vampa**, che illumina la stanza con forza diversa. Le granate lasciano bruciature e fumo.

### Che cosa si rompe

![Un varco aperto nel muro di mattoni: di là si vede la sala da pranzo](docs/images/060-varco.png)

- **I muri cedono.** Una parete sottile fra due stanze si sfonda con le esplosioni: prima perde l’intonaco, poi si apre. Il varco è vero: ci si passa, ci si vede, ci si spara, entra la luce, e anche i nemici lo usano. Reggono sempre il perimetro, il ferro, il terrapieno e ciò che tiene su una porta o un comando.
- **Il materiale conta.** Il legno cede prima, poi l’intonaco, il mattone, il cemento e la pietra. I proiettili consumano il legno; sulla muratura fanno poco.
- **Crolli.** Una colonna cade a rocchi dalla parte opposta al colpo, e può abbatterne un’altra. Una porta divelta ferisce chi sta accanto, te compreso. Il lampadario si stacca e cade su chi ci sta sotto.
- **Casse.** Quelle alte diventano basse, quelle basse spariscono. Ogni tanto dentro c’è qualcosa.
- **Arredi.** Si ammaccano, si sbrecciano e lasciano un moncone, a seconda di quanto li colpisci.

![Un tavolo rovesciato fa da riparo; il fusto dietro perde nafta](docs/images/060-riparo.png)

- **`E` maneggia.** Rovescia tavoli e panche, che riparano chi si abbassa dietro, e li rimette in piedi; spegne una lampada; suona la campana, che attira chi sente; butta giù un’armatura addosso a qualcuno; al lavabo si beve.
- **`X` afferra.** Ciò che è leggero si porta in mano, ciò che pesa si trascina. Con il clic si scaglia o si spinge via: fa male a chi lo prende, e i vasi si rompono.
- **Nafta.** Un fusto bucato lascia una pozza. Basta una fiamma, e il fuoco risale fino al fusto.
- **Il conto.** Il registro tiene muri, colonne, casse, porte, lanci e danni in marchi.

![La pozza di nafta in fiamme accanto al fusto](docs/images/060-nafta.png)

### Che cosa cade

![Una colonna spezzata in rocchi si inclina sopra due tavoli](docs/images/064-colonna.png)

Un motore scritto per il gioco muove tutto ciò che non è fissato al pavimento: ventidue oggetti, i lampadari e i pezzi di ciò che si rompe, ognuno con peso, baricentro e attrito suoi.

- **Si spinge camminando.** Una cassetta scivola via, un fusto di sessanta chili oppone resistenza. Di corsa si spinge di più.
- **Rotola.** Un fusto coricato prende velocità e travolge chi trova, uno dopo l’altro. Vale anche per te.
- **Si impila.** Nei livelli generati ci sono pile di cassette. Togli quella sotto e viene giù il resto.
- **Restano le macerie.** Mattoni, assi, lamiere e sassi volano, rimbalzano, si fermano sul pavimento e ripartono con lo scoppio seguente. A terra ne restano fino a 160.
- **Galleggia o affonda.** Nelle Cisterne le botti e i fusti vengono a galla, le armature no.
- **Fa rumore.** Ogni urto suona secondo il materiale e la forza, e chi è vicino lo sente.
- **Lo stesso seme dà lo stesso crollo.** Il calcolo va a passi fissi: rigiocando gli stessi gesti cade tutto allo stesso modo.

![Dopo uno scoppio: assi in volo, il fusto che rotola, vetri dal lampadario](docs/images/064-pezzi.png)

### Livelli da un seme

![Quattro sale di livelli generati con le sole risorse del repository](docs/images/046-livelli.png)

Lo stesso seme dà sempre lo stesso livello, su Linux come su Windows. Si sceglie la grandezza (piccolo, medio, grande) e il quartiere: **Castello**, **Bunker**, **Officine**, **Cisterne** o **Scalo**, ciascuno con materiali, sale frequenti e palette propri.

- **Missione.** Da due a quattro serrature per livello: chiave d’oro, chiave d’argento, saracinesca con leva, magnete con quadro elettrico. Nessuna si può aggirare. Anelli, scorciatoie e passaggi segreti evitano il percorso obbligato.
- **Sale con un mestiere.** Diciotto tipi, dal refettorio alla sala delle pompe, con volte, colonne, fosse, ballatoi e cortili. Gli arredi formano gruppi: la tavola sotto il lampadario, la branda nella cella.
- **Mai deserti.** Un collaudo indipendente rilegge ogni livello e scarta quelli con sale spoglie, tratti vuoti, vicoli ciechi senza premio, sale al buio o poche munizioni.
- **Dosi.** Nemici, scelti, cani, colpi, cure, tesori, casse, luci e serrature si regolano prima di generare, da zero al triplo.
- **Pianta e riepilogo.** `TAB` mostra ciò che hai visto, con le porte colorate per serratura. All’uscita leggi le percentuali di nemici, segreti e tesori.

![Pianta del seme 77, quartiere Bunker](docs/images/046-pianta.png)

| Verifica | Risultato |
|---|---|
| 1.420 semi collaudati (300 piccoli, 1.000 medi, 120 grandi) | tutti validi, in media 1,3–1,4 tentativi |
| Livello medio | 39 sale e corridoi, 468 oggetti di 46 tipi, 42 nemici, 4 casse |
| Altri 500 semi delle Cisterne e 500 dello Scalo (100 piccoli, 300 medi, 100 grandi) | tutti validi, in media 1,3–1,4 tentativi |
| 704 partite di un giocatore simulato | 583 vinte, 121 perse, nessuna bloccata |

Il giocatore simulato serve a trovare i blocchi. Ritmo e difficoltà richiedono ancora partite manuali.

~~~sh
engine/build/officina --aiuto
engine/build/officina data --genera 77 --grandezza 2 --quartiere bunker --incarico radio
engine/build/officina-genera scrivi 77 livello.map 2        # seme, file, grandezza da 1 a 3
engine/build/officina-genera lotto 1 100 2                  # collauda cento semi
engine/build/officina-genera gioca 1 20 2                   # fa giocare venti livelli
engine/build/officina-genera gioca 1 20 2 -1 1              # gli stessi in silenzio; 2 per l’assalto
engine/build/officina-genera notte 1 4                       # fa giocare quattro notti intere
engine/build/officina-genera notte 1 3 2 10                  # tre carriere di dieci notti all’assalto, con gli obiettivi raggiunti
python3 strumenti/pianta046.py livello.map pianta.png 14    # disegna la pianta, serve Pillow
~~~

### Il bottino

![Una cassa aperta offre due pezzi: la targhetta confronta quello che guardi con l’arma che porti](docs/images/047-cassa.png)

Porti una pistola, due armi lunghe e sei tasche. Trovare qualcosa vuol dire scegliere.

| Livello | Colore | Frequenza di base | Che cosa cambia |
|---|---|---:|---|
| Comune | grigio osso | 60% | arma semplice |
| Da campo | verde | 24% | un pezzo montato |
| Scelto | azzurro | 11% | due pezzi |
| Cimelio | oro | 4% | due pezzi e un tratto |
| Unico | rosso | 1% | nome, storia e due tratti; una sola per spedizione |

- **Casse.** Ognuna offre due pezzi e ne dà uno solo. Quelle dietro una serratura o un segreto partono da un livello più alto. Se non esce niente di Scelto, la cassa seguente ha più probabilità.
- **Sei pezzi da montare.** Caricatore lungo, calcio, mirino, silenziatore, canna pesante, molla tarata. Si montano dall’inventario, e poi si vedono sull’arma.
- **Chi porta, mostra.** La chiave pende alla cintura dell’ufficiale. Cadono arma, caricatori, sieri, medaglie e la mappa della zona.
- **Tesori.** Valgono moneta. All’uscita una bottega vende armi, pezzi, munizioni e cure, e ritira l’arma che lasci.
- **Mai a secco.** Le munizioni necessarie non dipendono dalla rarità e si riparte sempre con almeno 72 colpi corti. Chi porta un’arma con munizioni sue ne trova anche per quella.

| Inventario | La bottega |
|---|---|
| ![Inventario con pistola, mitra e doppietta, e sei tasche](docs/images/047-inventario.png) | ![Bottega fra un livello e l’altro](docs/images/047-bottega.png) |

![Una guardia con la chiave d’oro alla cintura](docs/images/047-chiave.png)

### L’arsenale

![Le otto armi in mano: P38, MP40, K98 e rotante; doppietta, balestra, pistola lanciarazzi e lanciafiamme](docs/images/054-armi.png)

Le quattro armi speciali si trovano nelle casse, a terra e in bottega, sempre con di che usarle. Ognuna ha munizioni sue.

- **Doppietta.** Nove pallini a colpo, due colpi. Da vicino butta a terra, a dieci caselle fa solo rumore. Contro una porta senza serratura la spalanca, addosso a chi ci sta dietro.
- **Balestra.** Non la sente nessuno. Il dardo ci mette il suo tempo e cala, quindi da lontano si mira più in alto. Spesso si riprende da dove si è piantato.
- **Pistola lanciarazzi.** Acceca per due secondi e mezzo chi guarda, resta accesa dodici secondi dove cade, dà fuoco al legno e attira gente.
- **Lanciafiamme.** Arriva a quattro caselle. Chi prende fuoco corre e può accendere chi gli sta accanto. Le fiamme restano a terra, il legno le nutre, i barili saltano, e ti scotti anche tu.

| Il fuoco resta | La doppietta |
|---|---|
| ![Fiamme sul pavimento e addosso a un nemico dopo un getto](docs/images/054-fuoco.png) | ![La vampa della doppietta illumina il corridoio](docs/images/054-doppietta.png) |
| **La balestra si tende a mano** | **Il razzo rischiara la sala** |
| ![La ricarica della balestra a metà, con la barra della ricarica attiva](docs/images/054-balestra.png) | ![Il razzo rosso illumina i nemici e lascia una scia di fumo](docs/images/054-lanciarazzi.png) |

**I pezzi si vedono.** Mirino, silenziatore, caricatore lungo, calcio, canna pesante e molla compaiono sull’arma, in tutte le 34 combinazioni possibili, e restano al loro posto durante le ricariche.

![Le otto armi con i pezzi montati e la finitura da parata](docs/images/054-pezzi.png)

**La confidenza.** Resta da una notte all’altra e cresce con i nemici messi a terra con quell’arma. Si guarda dal fascicolo, alla voce «Armi».

| Grado | Nemici | Che cosa dà |
|---|---:|---|
| Conosciuta | 10 | ricarica un ventesimo più rapida |
| Di casa | 40 | mira un decimo più ferma, e la notte può cominciare con quell’arma |
| Compagna | 120 | un ventesimo di danno in più |
| Parte della mano | 300 | il momento buono della ricarica attiva dura un terzo di più |

Ogni grado apre anche una finitura: brunita, nichelata, da trincea, da parata. Cambiano solo l’aspetto.

![Il foglio delle armi: la balestra nichelata, le sue misure e la confidenza](docs/images/054-foglio.png)

#### Armi una diversa dall’altra

![Otto MP40 da otto semi: sezioni, vernici, usura e tacche diverse](docs/images/061-mitra.png)

Ogni arma che si trova, si compra o cade a qualcuno nasce da un numero, e quel numero dice tutto.

- **Cinque sezioni.** Canna, castello, presa, mira e alimentazione. Oltre a quelle di serie gli armaioli ne fanno tredici per ogni arma, 104 in tutto: canne alettate, coni rompifiamma, guance a spago, alzi a scala, tamburi. Si vedono in mano, in ogni gesto, e ognuna toglie qualcosa e aggiunge altro.
- **La rarità dice quanto si allontana dal modello.** Una Comune di solito è di serie, un Cimelio ne cambia da tre a quattro. Le differenze sono piccole e si compensano: a parità di rarità, nelle prove nessuna rende oltre un quarto in più di quella di serie.
- **Sei officine.** Grell pesta forte e si carica con calma, Raske è precisa e nervosa, Varn è leggera e corta di gittata. Ognuna ha i suoi metalli e i suoi legni.
- **Una storia addosso.** Vernici mimetiche, ruggine, fasce dipinte, metallo nudo dove le mani consumano. Ogni cinque nemici caduti con quell’arma si aggiunge una tacca, fino a otto.
- **Nome e matricola.** «MP40 da torre, Grell e Figli 4417b». Inventario, bottega e targhetta mostrano proprio quell’esemplare e che cosa fa ogni sezione.
- **Il catalogo.** Nel fascicolo, alla voce «Armi», `E` apre le tredici sezioni di ogni arma: a colori quelle già avute in mano. La più fedele, quella con più nemici caduti, si ricorda; se è del modello che preferisci, la notte comincia proprio con lei.

| Nell’inventario | Il catalogo |
|---|---|
| ![Tre armi fuori serie nell’inventario, con officina, matricola e sezioni](docs/images/061-inventario.png) | ![Il catalogo delle sezioni dell’MP40](docs/images/061-catalogo.png) |

Un pezzo da montare prende il posto della sezione che copre: il silenziatore quello della canna, il mirino quello della mira. Le notti salvate con le versioni di prima si leggono ancora, e le loro armi restano di serie.

#### Il cannocchiale del K98

Con il pezzo «Mirino» montato, il fucile si porta all’occhio: 2,5, 4 o 6 ingrandimenti, che cambiano con la rotella. Il tiro è molto più stretto, ma la mano ondeggia: `Maiusc` trattiene il fiato per quattro secondi, poi viene l’affanno. Abbassarsi e stare fermi aiuta. Senza il pezzo si mira sulle tacche, con un ingrandimento appena accennato.

Il tasto destro resta il coltello anche a mira presa. Chi preferisce mirare con quello sceglie «breve o lungo» nelle impostazioni: un tocco colpisce, tenerlo premuto fa prendere la mira.

![Una guardia vista a quattro ingrandimenti nel cannocchiale del K98](docs/images/058-cannocchiale.png)

### Carriera, abiti e reperti

![La pagella alla fine di un piano](docs/images/051-pagella.png)

Ogni piano si chiude con un voto da D a S, che pesa scoperta, mestiere, pelle e tempo. Il voto moltiplica l’esperienza.

- **Quaranta livelli e dieci gradi.** Ogni livello dà un punto da spendere in **25 perizie** divise fra Tiratore, Ombra, Tempra, Artificiere e Rigattiere. L’ultima voce di ogni ramo cambia una regola: per esempio, da abbassati non si fa più alcun rumore. I punti si possono riprendere e ridistribuire.
- **Abiti.** Giubba, stivali, cintura e portafortuna: sedici capi e otto pezzi unici, con pregi che crescono con la rarità. Durano una notte.
- **Trenta reperti in sei serie.** Restano nella raccolta per sempre. Una serie completa dà un vantaggio stabile.
- **Sette rigori.** Vincere una notte apre il successivo: presidio più forte, cure che rendono meno, cadute che costano un’ora.
- **Fascicolo.** Grado, perizie, armi, raccolta, 94 statistiche, conversazioni ascoltate, obiettivi e l’albo delle dieci notti migliori si consultano dal titolo e fra un piano e l’altro.

| Perizie | Raccolta |
|---|---|
| ![Le venticinque perizie in cinque rami](docs/images/051-perizie.png) | ![I trenta reperti in sei serie](docs/images/051-raccolta.png) |

### Il Mulino

![La sala del Mulino, con la macina, il tavolo e la stufa](docs/images/062-sala.png)

Finita la notte si torna a casa: un mulino abbandonato nel bosco, da girare a piedi. All’inizio ci sono una sala, un tavolo e sette stanze in rovina. Dal titolo è la voce «Il Mulino»; da lì si riparte.

- **Marchi di casa.** Dalla notte torna un decimo della moneta, più cento marchi per piano. Se la lasci a metà, la metà. Servono a rimettere in piedi le stanze, tre lavori ciascuna.
- **Le armi restano.** Quelle che hai addosso alla fine vanno sulla rastrelliera, con le loro tacche, purché non siano di serie. Una può partire con te: costa, e se la notte resta a metà è persa.
- **Banco dell’armaiolo.** Smonti i pezzi da un’arma e li monti su un’altra.
- **Poligono.** Trenta secondi e colpi senza fine: bersagli fermi, poi in movimento, poi che spuntano. Ogni arma ha il suo primato.
- **Radio.** Dodici contratti, alcuni per volta: uscire entro le quattro, sessanta nemici in silenzio, nessun mitra. Mancarne uno non costa niente.
- **Dispensa, trofei, dormitorio.** Pacchi da portare via, i reperti raccolti in vetrina, letti per chi hai liberato.
- **Sei abitanti.** Arrivano con i prigionieri che liberi, se c’è un letto, e ognuno cambia una regola di casa. Bruno, muratore, fa costare meno i lavori; Nora, guida, salva l’arma che hai in mano se ti ritiri.
- **La notte del giorno.** Seme e rigore vengono dalla data, uguali per tutti e senza rete. Si parte col corredo di sempre e vale la prima che finisci.
- **L’aspetto è tuo.** Dodici muri, sei pavimenti e sei luci, stanza per stanza, e sei angoli da arredare.

![Bruno, muratore, nel cortile del Mulino: «Un muro è onesto: o tiene o non tiene»](docs/images/062-bruno.png)

| Una stanza in rovina | La rastrelliera |
|---|---|
| ![Una stanza in rovina, con le macerie a terra e il costo del lavoro](docs/images/062-rovina.png) | ![Sei armi riportate a casa, sugli scaffali](docs/images/062-rastrelliera.png) |

| Il poligono | Lavori e aspetto |
|---|---|
| ![Il poligono, con i bersagli in fondo al canale](docs/images/062-poligono.png) | ![La pagina dei lavori, con la sala da arredare](docs/images/062-lavori.png) |

Il Mulino dà scelte, non potenza: niente vita né danno in più. Sei carriere simulate di venti notti lo finiscono fra la quattordicesima e la diciottesima.

### Gli obiettivi

![Il foglio degli obiettivi: due di otto raggiunti nel capitolo Pesi e cadute](docs/images/052-obiettivi.png)

Centosessantotto obiettivi in ventuno capitoli: la notte, i comandanti, ombra, assalto, armi, materia, segreti e tesori, raccolta, guardaroba, rigori, mestiere, incarichi, arsenale, cisterne, scalo, rovine, armaioli, il Mulino, pesi e cadute, voci e turni, editor. Si può finire un piano senza sparare un colpo, far saltare quattro barili, trascinare un caduto dove è buio o vestirsi solo di Cimeli.

- **Quattro metalli.** Ferro, bronzo, argento e oro dicono quanto costa arrivarci, e ognuno ha la sua cornice. Diciannove sono di ferro e si prendono quasi subito, ventisette d’oro.
- **Ventidue sono nascosti.** Sul foglio c’è un lucchetto finché non li raggiungi.
- **Avviso.** Entra di lato, lontano dal mirino e dai messaggi, con un suono suo; quello d’oro è più lungo. Se arrivano insieme, passano uno alla volta.
- **Foglio.** Si apre dal fascicolo, alla voce «Obiettivi»: su e giù scelgono il capitolo. Mostra data, metallo e a che punto sei.
- **Che cosa conta.** Valgono la notte e i livelli generati con le dosi normali. Non contano le prove lanciate dall’editor, i livelli con le dosi ritoccate, la Fonderia e i Quartieri. Una mappa disegnata da te, giocata da «Un livello solo», vale soltanto per il capitolo dell’editor.
- **Profili già iniziati.** Restano validi. Ciò che le statistiche dimostrano già viene riconosciuto al primo avvio.

![L’avviso di un obiettivo durante uno scontro](docs/images/052-avviso.png)

![Le icone dei centoquarantasei obiettivi in vista e il lucchetto di quelli nascosti](docs/images/052-icone.png)

Nove carriere del giocatore simulato, nove notti ciascuna: da 28 a 42 obiettivi dopo la prima notte, da 74 a 81 dopo la nona, 95 diversi in tutto. Gli altri chiedono silenzio, segreti, rigori o l’editor, che lui non usa: per ognuno una prova automatica costruisce la situazione giusta e quella mancata per un soffio.

### L’editor di mappe

![L’editor con il pannello che genera una mappa da un seme e dalle dosi](docs/images/051-editor.png)

Si apre dal titolo e lavora sulle stesse mappe del generatore. Si può partire da una sala vuota oppure far nascere un livello da un seme e cambiarlo.

- **Undici strumenti.** Scegli, sala, muro, passaggi, comandi, superfici, quote, oggetti, nemici, luci e partenza. Ogni gesto si annulla e si ripete.
- **Copia e ruota.** Un’area si copia, si gira di un quarto, si specchia e si incolla con tutto ciò che contiene.
- **Riempi.** Disegna i muri e lascia al generatore arredi, luci, nemici e bottino, in una sala sola o in tutta la mappa.
- **Acqua.** Nella scheda «Mappa» si accende e se ne scelgono le due quote; fra i comandi c’è quello delle pompe, fra gli oggetti barche, boe e cavi.
- **Binari.** Un suolo di rotaie da un muro all’altro, lungo almeno quattro celle, è già una linea su cui passa il treno. Nella scheda «Mappa» si sceglie ogni quanto, fra i comandi c’è il segnale, fra gli oggetti semafori, campane e respingenti.
- **Controllo.** Dice se la mappa si può finire, che cosa manca e dove.
- **Prova.** `F5` la gioca subito, `Maiusc F5` parte dal punto sotto il mouse, `F6` è un giro senza nemici. Alla fine si torna all’editor.

![Lo strumento delle quote, con ripiani, scale, colonne, volte e passerelle](docs/images/051-editor-quote.png)

Le mappe sono file di testo in `~/.local/share/Officina/stanza042/mappe/`. Compaiono nel menu «Un livello solo», dove danno un quarto dell’esperienza e nessun reperto.

### Il combattimento

![Un pastore tedesco salta addosso mentre una guardia prende la mira](docs/images/048-cane.png)

L’arma che porti decide come si gioca. Con la P38 silenziata si passa al buio, alle spalle, un nemico per volta. Con la rotante si tiene giù la testa a una squadra intera.

| Arma | A che cosa serve | Che cosa costa |
|---|---|---|
| P38 | precisa, si può silenziare | un colpo per volta |
| MP40 | controlla una stanza, rapida da ricaricare | poco danno, colpi che si disperdono |
| K98 | lunga distanza, passa il legno delle casse | cinque colpi, ricarica lenta |
| Rotante | inchioda chi sta al riparo | rallenta, prende giri prima di sparare, ricarica lunghissima |
| Doppietta | da vicino stende, spalanca le porte | due colpi, inutile da lontano |
| Balestra | uccide in silenzio a distanza | un dardo per volta, che cala |
| Pistola lanciarazzi | acceca, rischiara, incendia | ferisce poco, un razzo per volta |
| Lanciafiamme | tiene un passaggio, brucia i gruppi | quattro caselle, rallenta, il fuoco non guarda in faccia |
| Coltello | elimina in silenzio alle spalle | di fronte serve a poco |

- **Colpi che contano.** Alla testa il danno è da due a tre volte più alto. Al braccio la mira peggiora e poi l’arma finisce a terra. Alla gamba si zoppica.
- **Fuoco di copertura.** I colpi vicini fanno abbassare guardie, SS e ufficiali. Il mutante non ci fa caso.
- **Ricarica attiva.** Premi `R` una seconda volta nel tratto dorato della barra e la ricarica si chiude subito. Se sbagli, si inceppa.
- **Granate.** Al massimo tre. Chi le vede scappa dal riparo. Le tirano anche i nemici, e un riquadro mostra da che parte sono cadute.
- **Silenzio.** Un colpo alla testa o una lama alle spalle non lasciano il tempo di gridare. Un corpo alla luce si nota da dieci celle, al buio solo da vicino: si può trascinare.
- **Squadra.** Con un ufficiale vivo uno copre e uno aggira. Caduto lui, per qualche secondo nessuno sa che cosa fare.
- **Cane.** Fiuta, corre e morde, ma non apre le porte.

| Coltello | Granata | Ricarica attiva |
|---|---|---|
| ![Coltello alle spalle di una guardia](docs/images/048-coltello.png) | ![Granata a manico lanciata contro due nemici](docs/images/048-granata.png) | ![Barra della ricarica attiva e avviso di granata vicina](docs/images/048-ricarica.png) |

Centottanta notti affidate al giocatore simulato, Cisterne e Scalo compresi: tutte finite, 173 prima dell’alba, 112 senza cadute.

Lo stesso giocatore affronta gli stessi livelli in due modi. Medie delle partite vinte, 80 livelli medi per stile:

| | In silenzio, P38 | All’assalto, rotante |
|---|---:|---:|
| Vinte | 78 su 80 | 59 su 80 |
| Allarmi | 7,6 | 14,8 |
| Eliminazioni silenziose | 2,2 | 0 |
| Colpi sparati | 76 | 180 |
| Nemici disarmati | 1,5 | 5,4 |

### Mappe scritte a mano e risorse

**La prima notte.** `python3 strumenti/addestramento055.py` riscrive `data/mappe/addestramento.map`; le lezioni stanno in `engine/nucleo/src/lezioni.cpp`. `engine/build/officina data --scuola 1` la apre subito.

**Fonderia e Quartieri.** La Fonderia è una sola stanza: si attraversa la sala, si tira la leva sul ballatoio e si esce dal montacarichi. `engine/build/officina data --mappa quartieri` apre i Quartieri: refettorio a volta, studio, celle, laboratorio, cucina e gallerie ad anello. Ogni mappa ha la propria palette da 256 colori, ricavata dalle superfici che usa.

![I Quartieri con le sole risorse del repository](docs/images/044-quartieri.png)

**Arredi, tesori, bottino e cane.** Cinquantadue oggetti e un pastore tedesco animato, dalla tavola apparecchiata alla corona, dalla cassa d’armi alla medaglia, sono modelli originali scritti in `strumenti/oggetti044.cpp` e resi come sprite a tinte piene. Quelli non simmetrici hanno **16 angolazioni**.

**Nemici.** Guardia, SS, ufficiale, mutante e cane hanno vita, passo, modi e aspetto diversi. I quattro soldati sono modelli originali scritti in `strumenti/soldati049.cpp`: uno scheletro si mette in posa e si riprende da **8 o 16 angoli**, 1.848 immagini in tutto. Chi spara di lato si vede di lato, chi volta le spalle le volta anche mentre mira. Chi è ferito alla gamba zoppica, chi è ferito al braccio tira con una mano sola, chi è colpito da dietro cade in avanti.

![Quattro nemici sparano in direzioni diverse e nessuno guarda in camera](docs/images/049-scontro.png)

| Lo stesso sparo da otto angoli | Sedici gesti della guardia |
|---|---|
| ![Guardia, SS, ufficiale e mutante che sparano, visti da otto angoli](docs/images/049-angoli.png) | ![Passo, corsa, mira, tiro con una mano, ricarica, lancio, zoppia, dolore e caduta](docs/images/049-gesti.png) |

**Comandanti, effetti, reperti e panorama notturno** sono originali anche loro: `capi050.py`, `effetti050.py`, `reperti051.py` e `notte050.py`, in `strumenti/`, riscrivono ciascuno il proprio pacchetto in `data/serie/`.

**Cisterne e Scalo.** Ogni distretto nuovo ha un pacchetto suo, con superfici, arredi, comandante e palette: `cisterne056.py` e `scalo057.py`, in `strumenti/`. Treni, semafori e campane sono modelli ripresi da 16 angolazioni come gli altri arredi; `python3 strumenti/scalo057.py foglio prova.png` ne disegna il foglio.

**Oggetti degli incarichi.** Radio, forziere, deposito, prigioniero, generatore, cilindro, carica, dispaccio e combinazione, 21 figure fra stati e movimento, da 16 angolazioni, stanno in `strumenti/incarichi053.hpp`. `python3 strumenti/incarichi053.py` riscrive `data/serie/incarichi.pak`, `python3 strumenti/suoni042.py incarichi` gli otto suoni.

**Armi.** Le prime quattro armi, il coltello e la granata stanno in `strumenti/arma043.cpp`. Le quattro nuove e i pezzi montati su tutte e otto stanno in `strumenti/arsenale054.hpp`, gli oggetti a terra in `terra054.hpp`, vampe, fiamme e finiture in `fuoco054.py`. `python3 strumenti/arsenale054.py` rende ciò che è cambiato e riscrive `data/serie/arsenale.pak`; `python3 strumenti/suoni042.py arsenale` rifà il dardo che si pianta e i suoni del fuoco.

**Sezioni delle armi.** Le 104 sezioni e lo strato che dice dove cadono graffi, chiazze e tacche stanno in `strumenti/fogge061.hpp`, i colori dei materiali in `fogge061.py`. `python3 strumenti/fogge061.py` rende ciò che manca (circa 20 minuti la prima volta) e riscrive `data/serie/fogge.pak`; `python3 strumenti/fogge061.py foglio prova.png mitra` disegna le sezioni di un’arma. Il montaggio lo fa il motore, un’immagine per volta. `engine/build/officina-banco data fogge <cartella> [seme]` ne fotografa otto esemplari per arma.

**Suoni delle armi.** Gli spari vengono da registrazioni vere: `strumenti/spari063.py` unisce per ogni colpo la ripresa da vicino e la coda ripresa più lontano, e ne ricava da tre a cinque riprese per arma. Il gioco non ripete mai due volte di fila la stessa. Ogni nemico spara con la propria arma e, da lontano, si sente la ripresa lontana. Caricatori, otturatori e bossoli suonano quando la figura compie il gesto (`engine/app/gesti.hpp`), e la stanza in cui ti trovi dà l’eco. Le raccolte, tutte CC0, sono elencate in [CREDITI-SPARI.txt](data/suoni/CREDITI-SPARI.txt), insieme alle armi registrate: P38, MP40 e K98 non ci sono, e al loro posto suonano armi dello stesso calibro o quasi. La balestra è vera, dal tiro alla noce. Restano sintetizzati il dardo che si pianta, il getto del lanciafiamme e la vampata del razzo.

![Il suono del Kar98k nella 0.62.0 e nella 0.63.0: due colpi e la ricarica](docs/images/063-onde.png)

**Rovine.** Le sezioni dei muri rotti, gli orli dei varchi, le pozze di nafta, i tavoli rovesciati e l’anta divelta nascono da `strumenti/rovine060.py` e `rovine060.hpp`, che riscrivono `data/serie/rovine.pak`; `python3 strumenti/suoni042.py rovine` rifà i tre suoni. Gli stadi di danno degli arredi li ricava il motore dalle figure integre.

**Ciò che cade e rotola.** Uno sprite ha solo le viste in piedi. Per un fusto coricato o un’asse in volo il motore disegna sul momento una nuvola di punti ricavata dagli stessi modelli, con gli stessi colori: 34 solidi in `data/serie/solidi.pnt`, che `python3 strumenti/fisica064.py` riscrive. I corpi rigidi sono in `engine/nucleo/src/fisica.cpp`, il loro legame col gioco in `corpi.cpp`.

**Il Mulino.** Dieci superfici disegnate per la casa (calce, graticcio, tavole, sasso, cotto, tappezzeria, assito, ammattonato, solaio, uscio) stanno in `strumenti/pareti062.py`; abitanti, macina, scaffali e bersagli in `strumenti/rifugio062.hpp`. `python3 strumenti/rifugio062.py` riscrive `data/serie/rifugio.pak`. Le superfici si usano anche nell’editor. `engine/build/officina <cartella> --mostra casa --dove 20.6,12.6,205` apre la casa in un punto preciso: x, y e gradi.

**Vita del complesso.** Le 27 pose nuove di guardia, SS e ufficiale, la branda occupata, le tavole con una sedia sola e il cane acciambellato stanno in `strumenti/vita065.cpp`, `.hpp` e `vita065_arredi.cpp`. `python3 strumenti/vita065.py` riscrive `data/serie/vita.pak`; con `foglio prova.png guardia mangia0 fuma0` disegna solo le pose indicate. I dialoghi sono in `data/voci.txt`. `python3 strumenti/suoni042.py vita` rifà il parlottio, chi russa, la tosse, le posate, il cerino e la pagina.

**Icone degli obiettivi.** Centosessantotto emblemi e un lucchetto, modellati in `strumenti/obiettivi052.hpp` e resi due volte: a 48 punti per l’avviso, a 96 per il foglio. `python3 strumenti/obiettivi052.py` riscrive `data/serie/obiettivi.pak`; `python3 strumenti/obiettivi052.py foglio prova.png 96 0 1 2` disegna solo le icone indicate. `python3 strumenti/suoni042.py obiettivi` rifà i due suoni dell’avviso; con `riposo` si rifà quello della sosta sulla mappa della notte.

`python3 strumenti/serie042.py soldati` rende di nuovo i soldati: circa 23 minuti di processore, divisi fra i core. `python3 strumenti/soldati049.py foglio prova.png guardia mira fuoco0` disegna solo le pose indicate.

**I nemici del 1992.** Chi possiede Wolfenstein 3D può ottenere la guardia originale ridisegnata a definizione quadrupla: `python3 strumenti/serie042.py classica` legge i fotogrammi dal proprio `VSWAP.WL6`, in `pre_assets/Wolf3D/WOLF3D/WOLF3D/`, e scrive il risultato in `data/locale/`, che resta fuori dal repository. Servono Python con NumPy, SciPy e Pillow, e la palette del gioco in `.re/run/lab/gamepal.dac`. Allo stesso modo `cast` ridisegna SS, ufficiale, mutante e cane, e `pareti` prepara i muri classici restaurati; anche questi restano in `data/locale/`. Nel 1992 mira, sparo, dolore e caduta esistevano solo di fronte: dagli altri lati, e per i gesti nuovi, il gioco usa i modelli del repository.

## Officina 041, la versione per ECWolf

![Officina, corridoio industriale con ventola e illuminazione locale](docs/images/031-corrente.png)

Una spedizione inizia con un seme e tre piani industriali. Puoi attraversare un corridoio illuminato, togliere corrente al settore o cercare un varco di servizio. Una porta metallica richiede entrambe le mani. Forzarla richiede tempo, farla saltare può richiamare una pattuglia. Le risorse che consumi oggi ti mancheranno al piano successivo.

La **041** è la prima versione di Officina, costruita su [ECWolf](https://github.com/ECWolfEngine/ECWolf). Resta nel repository com’è, come termine di paragone. Il generatore prepara i livelli prima dell’avvio. Il motore gestisce combattimento, illuminazione, oggetti e interazioni durante la partita.

> Per giocare alla 041 serve una copia personale della versione DOS completa a sei episodi di Wolfenstein 3D. Il repository contiene sorgenti, patch, strumenti e immagini dimostrative. I dati commerciali, i pacchetti generati e gli eseguibili restano sul computer del giocatore. Per provare il generatore e il laboratorio VGA basta il codice qui pubblicato.

### Il generatore da solo

Con Node.js 26 puoi generare una mappa, controllarne il percorso e visualizzarla senza installare librerie JavaScript.

~~~sh
node 005-generatore/genera.mjs --seed 42 --out .re/demo42
node 005-generatore/valida.mjs .re/demo42/mappa.json
~~~

Apri `.re/demo42/anteprima.svg` nel browser. Per una vista interattiva apri [004-vga/index.html](004-vga/index.html) dal disco, scegli **Pianta** e importa `mappa.json`. Il laboratorio include anche una scena sintetica per confrontare illuminazione e resa cromatica.

| [Seme 42](005-generatore/esempi/42/mappa.json) | [Seme 43](005-generatore/esempi/43/mappa.json) |
|---|---|
| ![Pianta verificata del seme 42](005-generatore/esempi/42/anteprima.svg) | ![Pianta verificata del seme 43](005-generatore/esempi/43/anteprima.svg) |

Ogni pianta occupa **64 × 64 celle**. Il generatore separa geometria, incontri e decorazioni. Il validatore rilegge le celle finali, controlla il percorso verso la chiave e verifica che obiettivo, uscita e premio segreto restino nelle zone previste. Un percorso valido non garantisce di sopravvivere ai nemici.

[Formato, parametri e limiti del generatore](005-generatore/README.md) · [Laboratorio VGA](004-vga/README.md)

### La spedizione

1. **Scegli l’equipaggiamento.** Inizia in esplorazione per imparare la mappa oppure attiva il combattimento. Il seme 42 è il riferimento delle prove.
2. **Trova la chiave d’oro e attiva la caldaia.** Le stanze tematiche distribuiscono scorte, nemici, macchinari e ripari. Un passaggio segreto può valere la deviazione.
3. **Raggiungi la pompa.** Recupera la chiave d’argento e cerca l’uscita. Conserva munizioni e valuta se affrontare l’obiettivo secondario.
4. **Prepara il piano successivo.** Gestisci inventario, modificatori delle armi, esperienza e talenti. Una spedizione usa tre semi consecutivi.

#### Combattimento e furtività

Le pattuglie reagiscono ai rumori, indagano nelle stanze vicine e possono individuare i caduti. In combattimento avanzato entrano in gioco caricatori, rinculo, raffiche, riposizionamento e cooperazione. I nemici élite e gli obiettivi facoltativi offrono rischi e ricompense aggiuntivi.

#### Luce e impianti

| Corrente attiva | Emergenza |
|---|---|
| ![Corridoio con impianto attivo](docs/images/031-corrente.png) | ![Illuminazione di emergenza nello stesso corridoio](docs/images/031-emergenza.png) |

Circuiti, valvole e quadri collegano le stanze. Un guasto può cambiare la visibilità e richiamare chi prova a ripararlo. Vapore, fumo, incendi, ventilazione, acqua ed elettricità cambiano le condizioni di passaggio. Vetri, casse, barili e punti deboli delle pareti reagiscono agli urti.

#### Mani e oggetti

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

#### Traguardi

![Album dei traguardi con la prima medaglia sbloccata](docs/images/034-galleria.png)

L’album raccoglie **60 traguardi**. Le medaglie si rivelano allo sblocco. L’album delle partite normali si conserva localmente in `.re/traguardi034/` e rimane separato dalle prove automatiche.

### Compilare la 041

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

### Comandi della 041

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

### Verifiche ripetibili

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
| [engine](engine/) | Il motore: regole, generatore, grafica, finestra e audio, gioco ed editor, prove |
| [data](data/) | Immagini, suoni, palette e mappe del gioco |
| [strumenti](strumenti/) | Modelli e script che rigenerano figure, armi, icone e suoni; compilazione e collaudi della 041 |
| [strumenti/pacchetti](strumenti/pacchetti/) | Icona, file di sistema e script che prepara i pacchetti per Debian e Windows |
| [docs](docs/) | Guida in inglese, note su ECWolf, immagini |
| [004-vga](004-vga/) | Laboratorio browser e test del renderer sintetico |
| [005-generatore](005-generatore/) | Generazione, validazione, SVG ed esempi |
| [mod](mod/) | Per la 041: generatori di risorse, conversione delle mappe e testi italiani |
| [mod/renderer](mod/renderer/) | Patch e moduli C++ per ECWolf |

Per segnalare un problema indica la versione, il seme, il piano e i passi per riprodurlo; per la 041 anche la lingua e le modalità grafiche e di combattimento. Per le modifiche artistiche mantieni i bordi netti, la leggibilità delle sagome e i gruppi di pixel coerenti con il materiale. Evita segni decorativi simili a caratteri. Non allegare file WL6, pacchetti contenenti risorse estratte o salvataggi personali.

Il tag [v0.54.0](https://github.com/Indr1d-C0ld/Wolfenstein-3D-Redux/tree/v0.54.0) è la prima release del nuovo motore. Il più recente è [v0.65.0](https://github.com/Indr1d-C0ld/Wolfenstein-3D-Redux/tree/v0.65.0). I tag [generator-005](https://github.com/Indr1d-C0ld/Wolfenstein-3D-Redux/tree/generator-005) e [v0.41.0](https://github.com/Indr1d-C0ld/Wolfenstein-3D-Redux/tree/v0.41.0) identificano rispettivamente il generatore autonomo e la prima pubblicazione di Officina 041.

## Licenza e riconoscimenti

Il codice originale di Redux è pubblicato sotto [GNU GPL versione 3](LICENSE) (`GPL-3.0-only`). Il progetto integra modifiche per [ECWolf, revisione 8fbaf4e](https://github.com/ECWolfEngine/ECWolf/tree/8fbaf4e47c2e0314840bed557287bd505c80d7ce). Le porzioni di codice a monte mantengono le rispettive [attribuzioni e condizioni](docs/ECWolf-NOTICES.txt).

Wolfenstein 3D è opera di id Software. Nomi, marchi e contenuti del gioco appartengono ai rispettivi titolari. Le immagini documentano il progetto in esecuzione e non concedono diritti sui materiali originali rappresentati. La licenza del codice non si estende ai dati commerciali o alle risorse da essi ricavate.

Il laboratorio 004 e il generatore 005 sono nati con il contributo di Grok e ChatGPT nel flusso di sviluppo AIs Orchestra. La compilazione e il gioco non richiedono account IA.
