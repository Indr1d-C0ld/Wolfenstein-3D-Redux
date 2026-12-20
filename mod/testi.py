def articolo(*pagine):
    return (''.join('^P\r\n^C7e'+titolo+'\r\n^C00\r\n'+testo.replace('\n','\r\n')+'\r\n' for titolo,testo in pagine)+'^E\r\n\0').encode('ascii')

testi={
'HELPART.txt':articolo(
('GUIDA RAPIDA',"Frecce per muoverti e girare. Ctrl per sparare, Alt per spostarti di lato. Premi Spazio davanti a porte, pareti mobili e interruttori.\n\nUsa le frecce per sfogliare la guida. Esc torna al menu. Puoi cambiare i tasti in Opzioni e Comandi."),
('FUGA DAL CASTELLO',"Sei B.J. Blazkowicz, agente degli Alleati. I nazisti ti hanno rinchiuso nel castello di Wolfenstein. Ora hai una pistola, pochi colpi e una via di fuga da trovare.\n\nCerca gli ascensori. Alcune porte si aprono soltanto con la chiave giusta."),
('EQUIPAGGIAMENTO',"Con i tasti da 1 a 4 scegli fra le armi raccolte. Conserva le munizioni. Il coltello funziona solo da vicino.\n\nCibo e kit medici ripristinano la salute. Raccogli i tesori e cerca stanze nascoste dietro le pareti."),
('SALVARE LA PARTITA',"F2 salva, F3 carica. F8 e F9 richiamano le funzioni rapide.\n\nF1 apre questa guida. F4 regola il suono. F5 cambia la visuale. F6 apre i comandi. F7 termina la partita e F10 esce dal gioco."),
('SALA DELLE LANTERNE',"Nel livello sperimentale cerca la chiave dorata nella nicchia a nordovest. Attraversa la sala verso est e apri la porta. Premi Spazio sul comando dell'ascensore.\n\nPer cambiare lingua o illuminazione, riavvia dal selettore di Melchior.")),
'ENDART1.txt':articolo(
('CE L\'HAI FATTA!',"Fuggi dal castello e raggiungi la Resistenza. Le voci erano vere. Nei pressi del castello di Hollehammer sono stati visti i risultati di orrendi esperimenti sugli esseri umani. L'operazione Eisenfaust esiste!\n\nFerma il dottor Schabbs prima che il suo esercito di morti viventi marci contro l'umanita'."),
('ANCORA WOLFENSTEIN',"Nel terzo episodio Hitler si nasconde in un bunker gigantesco mentre il Terzo Reich crolla. Devi porre fine al suo folle dominio.\n\nTi aspettano anche i tre antefatti di Missioni notturne, con trenta nuovi livelli.")),
'ENDART2.txt':articolo(
('MISSIONE COMPIUTA!',"Davanti al corpo gonfio e putrido di Schabbs tiri un sospiro di sollievo. I suoi diari e le sue attrezzature verranno distrutti. Le orde di mutanti non minacciano piu' l'umanita'.\n\nMa le atrocita' naziste continuano. Migliaia di persone marciano verso i campi di sterminio. C'e' un solo modo di fermare questa follia..."),
('ELIMINA HITLER',"Nel terzo episodio Hitler si nasconde nel suo bunker mentre il Reich crolla. Scoprirai che e' fuggito al Reichstag. Dovrai affrontarlo proprio li'.\n\nPoi prova i trenta livelli della trilogia Missioni notturne!")),
'ENDART3.txt':articolo(
('VITTORIA!',"Adolf Hitler, il male in persona, giace ai tuoi piedi in una pozza di sangue. Il volto rugoso e contratto sembra voler gridare ancora. Folle persino nella morte. Con un sorriso amaro gli stacchi la testa con un calcio e sputi sul cadavere.\n\nSieg heil? All'inferno."),
('E ORA SI RICOMINCIA!',"Nei trenta livelli di Missioni notturne, B.J. affronta i nazisti mentre preparano una guerra chimica su vasta scala.\n\nSfida Otto Giftmacher, Gretel Grosse e il generale Fettgesicht!")),
'ENDART4.txt':articolo(
('OTTO GIFTMACHER E\' MORTO!',"Lo scienziato che ha ideato la guerra chimica giace ai tuoi piedi, ma la prima offensiva e' gia' iniziata.\n\nLa fortezza di Erlangen custodisce i piani della Giftkrieg, la guerra dei veleni. Trovali e saprai dove si nasconde il generale Fettgesicht, a capo dell'attacco."),
('LA PROSSIMA MISSIONE',"Non perdere tempo. Parti subito alla ricerca dei piani!")),
'ENDART5.txt':articolo(
('HAI PRESO I PIANI!',"Gretel Grosse, la gigantesca sentinella, e' caduta. Speriamo che suo fratello Hans non se la prenda...\n\nCorri alla base militare di Offenbach. Ferma l'attacco prima che le nubi corrosive uccidano migliaia di persone. Solo tu puoi farcela, B.J.!"),
('LA FINE E\' VICINA!',"Raggiungi il generale Fettgesicht prima che scateni il suo folle piano di distruzione!")),
'ENDART6.txt':articolo(
('MISSIONE COMPIUTA!',"Il generale esala l'ultimo respiro. Il mondo libero e' salvo dalla guerra chimica nazista. Al quartier generale alleato ti aspetta una medaglia d'onore.\n\nIl comando ti segnala strane attivita' al castello di Hollehammer. Qualcosa a proposito di soldati furiosi dalla pelle grigia..."),
('CE L\'HAI FATTA!',"Hai concluso il sesto episodio di Wolfenstein!\n\nSei un vero eroe! Il mondo grida il tuo nome. Ti fotografano col presidente. La gente da' il tuo nome ai figli. Sposi una stella del cinema. Che vita!\n\nFINE"))
}
