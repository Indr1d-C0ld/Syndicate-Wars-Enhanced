# Navigazione tattica e accerchiamento

Avvia una partita singola dalla cartella principale con `./avvia-gl.sh --vga --ambiente 1280x720`. Le funzioni tattiche si attivano con `--ambiente`. L'opzione `--vga` applica la palette di 256 colori.

## Come provarla

Apri [un varco pedonale](VARCHI.md) e assegna a un agente una destinazione oltre il muro, anche fuori asse rispetto alla breccia. La correzione locale entra in gioco per gli ordini di movimento verso un punto quando trova un percorso attraverso un varco. Se cambi la destinazione, il vecchio percorso perde subito validità. Il nuovo ordine può essere valutato al primo turno disponibile senza attendere la scadenza dei 18 turni previsti per riprovare una ricerca fallita. Per esempio, se hai indicato un punto troppo lontano, puoi subito scegliere una destinazione più vicina oltre una seconda breccia. Rimane il limite globale di due personaggi per turno. Ripetere le stesse coordinate non anticipa la ricerca.

Puoi anche dare l’ordine mentre la breccia si sta formando. Dopo una ricerca locale fallita, un varco diventato disponibile nel frattempo può anticipare il prossimo tentativo. Il controllo considera aperture entro 2500 unità su ciascun asse e larghe abbastanza per l’agente. Il percorso deve comunque superare i controlli di quota, ostacoli e incendi. Se l’ordine è terminato o esiste già un percorso valido, la nuova breccia non devia l’agente.

I personaggi ostili armati si coordinano quando appartengono allo stesso gruppo e hanno già acquisito lo stesso agente come bersaglio. Fino a quattro combattenti partecipano alla manovra. Il primo può mantenere la posizione se ha già un tiro ravvicinato libero. Gli altri cercano i due fianchi e il lato opposto. L'asse della formazione dipende dalla posizione del primo combattente. Se un settore è ostruito vengono provate due angolazioni vicine. Il motore seleziona il bersaglio. L’IA può richiedere anche raffiche di copertura e tiro attraverso una breccia.

Per distribuire la squadra, apri due brecce vicine e manda due agenti verso punti oltre il muro. Quando pianifica un ordine, il gioco controlla il primo varco dei percorsi validi dei compagni dello stesso gruppo. Conta solo gli attraversamenti ancora da compiere. Il varco più richiesto costa 520 unità in più nella ricerca, quindi un’alternativa troppo lunga può restare meno conveniente. Cambiare la destinazione di un compagno libera il suo posto nei calcoli successivi. La scelta non modifica gli ordini già assegnati.

I compagni possono preferire varchi diversi. Un combattente vicino all'imbocco ha precedenza su chi sta arrivando. Il controllo considera i compagni a piedi entro 52 unità di quota dal varco ed esclude quelli privi di sensi o fuori mappa. Chi cede il passo può aspettare fino a 12 tentativi senza perdere il percorso. Quando il passaggio si libera, può ripartire prima che il gioco verifichi se è rimasto fisicamente bloccato. Alla tredicesima attesa consecutiva il pianificatore abbandona il percorso e può cercarne un altro. Il contraccolpo e la ritirata per la perdita di una copertura hanno priorità. Il gioco conserva la verifica finale di ogni passo, compresi gli urti con altri personaggi. I combattenti si orientano verso il bersaglio passando per le direzioni intermedie, lasciando al motore il controllo della posa di sparo. Le pose di camminata, frenata e rotazione seguono lo spostamento effettivo. Il terreno conserva per pochi istanti impronte alternate, granelli e sbuffi di polvere.

## Portata e limiti

Il pianificatore A* lavora su una griglia locale di 25 × 25 punti distanti 192 unità, con due punti aggiuntivi ai lati di ciascuna apertura vicina. Valuta larghezza e quota, scarta incendi e ingombri solidi degli arredi e aumenta il costo delle macerie. Per ogni turno vengono valutati al massimo due personaggi. Ogni ricerca verso una posizione candidata ha un limite di 320 espansioni. Il movimento ricontrolla il tratto immediato. Un incendio, un blocco prolungato o un bersaglio spostato di almeno 240 unità possono richiedere un nuovo calcolo.

Gli ordini oltre 3072 unità, gli itinerari senza soluzione locale, i piani sopraelevati e i veicoli restano al sistema originale. Le manovre ostili riguardano il combattimento a terra entro 2048 unità dal bersaglio. Truppe aggiuntive, ordini speciali, rete e replay conservano la gestione originale. Il comportamento non garantisce di chiudere ogni via di fuga. I percorsi temporanei vengono cancellati al riavvio della missione.

## Prove

[Filmato in VGA](grafica/aggiramento.mp4) · [Dati della ripresa](opengl/prove/aggiramento.txt) · [Test del pianificatore](opengl/prove/navigazione.txt)

Il filmato mette in scena un'esercitazione guidata sulla mappa di Londra. I quattro agenti della squadra ricevono settori intorno a un punto virtuale. L'indicatore arancione è visibile solo durante questa prova. Nella ripresa il percorso posteriore parte per primo e le altre partenze sono sfalsate. Il calcolo dei tragitti e le collisioni usano il codice del gioco. Le decisioni autonome dei nemici sono verificate separatamente su una mappa di prova con bersagli e ostacoli controllati.

Nella ripresa finale gli scarti dal centro dei quattro settori sono stati di 2, 9, 6 e meno di 1 unità di mappa, rispettivamente per il fronte, i due fianchi e il retro.

Da `analysis` eseguire `./compila-gl.sh`, `./verifica-tattica.sh`, `./verifica-spari.sh`, `./verifica-macerie.sh` e `./cattura-aggiramento.sh`.

## Ritirata e fuoco di copertura

In partita singola con `--ambiente`, un difensore a un terzo della salute massima o meno lascia la formazione. Se il bersaglio è entro 1500 unità, cerca di arretrare di 360 unità. Confronta la direzione opposta al bersaglio e due diagonali. Scarta i tratti bloccati da incendi, dislivelli e ostacoli. Ordina quelli percorribili in base alla quantità di macerie attraversata e prova i percorsi con A* in questo ordine. A parità di costo mantiene la precedenza della linea retta. Se entrambe le diagonali sono in fiamme può ancora arretrare sulle macerie. Se non trova una via praticabile, il motore conserva il controllo.

Un alleato con Uzi o minigun fuori da una manovra attiva può fornire fuoco di soppressione durante lo spostamento di un compagno entro 950 unità. Entrambi devono aver acquisito lo stesso agente. Per tre turni su dieci, sfalsati per tiratore, il sistema può richiedere il fuoco se il bersaglio è in gittata e la traiettoria diretta lo raggiunge per primo. La cadenza e il tiro ordinario rimangono gestiti dal motore. Il tiro attraverso i varchi mantiene i suoi controlli separati.

## Crolli ravvicinati e macerie

Se un edificio standard conserva al massimo il 75% della salute e riceve un secondo urto da crollo entro 48 turni, il nuovo danno aumenta del 50% arrotondato per difetto. L’onda lascia sempre almeno un punto di salute. La memoria degli urti si azzera a inizio missione e al cambio di edificio.

Il pianificatore controlla anche le singole lastre, dal loro atterraggio fino a 420 turni dalla nascita del gruppo. Usa lo stesso raggio della collisione, così una persona già dentro l’ingombro può uscirne.

## Passi e meteo

Nelle missioni terrestri piovose o nevose il renderer aggiunge precipitazioni e coni di luce attorno ai lampioni. Gli agenti a terra in movimento producono increspature e spruzzi sulla strada bagnata oppure sollevano neve. Lo spostamento delle precipitazioni somma il contributo del vento proiettato sullo schermo per ogni intervallo di simulazione. La rotazione della telecamera cambia la direzione della deriva senza spostare di colpo le particelle già in scena. La deriva riparte da zero al cambio di mappa, missione o tipo di precipitazione. Per evitare salti al riavvio del ciclo di animazione, ciascuno dei due strati di precipitazioni usa uno spostamento continuo. Prima del passaggio allo shader, lo spostamento viene ridotto al periodo di 256 celle della trama. La prova tattica controlla entrambi i lati del punto di riavvio per pioggia e neve. Per le increspature della pioggia il motore proietta due assi orizzontali di 64 unità dall’appoggio. La proiezione determina larghezza, altezza e inclinazione dell’ellisse indipendentemente dalla direzione del piede. Il calcolo approssima la strada con un piano orizzontale locale e mantiene un raggio minimo per la leggibilità a distanza. Nel controllo manuale, un appoggio ogni 96 unità di mappa segue il tratto effettivamente percorso. Se un movimento copre due appoggi, il motore li colloca entrambi lungo il tratto e alterna il lato del piede. La distanza residua passa al tratto successivo anche in curva. Uno spostamento di almeno 192 unità in una sola volta azzera il conteggio senza generare tracce intermedie. Ogni appoggio conserva la condizione meteorologica del momento del contatto. Sulla neve il bordo di tacco e punta riceve un riflesso chiaro e l’impronta si attenua in 48 passi di animazione anziché 24. Gli spruzzi si esauriscono in 7 passi. Il limite complessivo rimane di 64 impronte e i percorsi dei personaggi non cambiano. Il test `./analysis/verifica-meteo.sh 960x540` simula entrambe le condizioni nella stessa scena e salva le anteprime sotto `analysis/work`.
