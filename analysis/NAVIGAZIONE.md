# Navigazione tattica e accerchiamento

Avvia una partita singola dalla cartella principale con `./avvia-gl.sh --vga --ambiente 1280x720`. Le funzioni tattiche si attivano con `--ambiente`. L'opzione `--vga` applica la palette di 256 colori.

## Come provarla

Apri [un varco pedonale](VARCHI.md) e assegna a un agente una destinazione oltre il muro, anche fuori asse rispetto alla breccia. La correzione locale entra in gioco per gli ordini di movimento verso un punto quando trova un percorso attraverso un varco. Se cambi la destinazione, il vecchio percorso perde subito validità.

I personaggi ostili armati si coordinano quando appartengono allo stesso gruppo e hanno già acquisito lo stesso agente come bersaglio. Fino a quattro combattenti partecipano alla manovra. Il primo può mantenere la posizione se ha già un tiro ravvicinato libero. Gli altri cercano i due fianchi e il lato opposto. L'asse della formazione dipende dalla posizione del primo combattente. Se un settore è ostruito vengono provate due angolazioni vicine. Il motore seleziona il bersaglio. L’IA può richiedere anche raffiche di copertura e tiro attraverso una breccia.

I compagni possono preferire varchi diversi. Un combattente vicino all'imbocco ha precedenza su chi sta arrivando. Il contraccolpo e la ritirata per la perdita di una copertura hanno priorità. Il gioco conserva la verifica finale di ogni passo, compresi gli urti con altri personaggi. I combattenti si orientano verso il bersaglio passando per le direzioni intermedie, lasciando al motore il controllo della posa di sparo. Le pose di camminata, frenata e rotazione seguono lo spostamento effettivo. Il terreno conserva per pochi istanti impronte alternate, granelli e sbuffi di polvere.

## Portata e limiti

Il pianificatore A* lavora su una griglia locale di 25 × 25 punti distanti 192 unità, con due punti aggiuntivi ai lati di ciascuna apertura vicina. Valuta larghezza e quota, scarta incendi e ingombri solidi degli arredi e aumenta il costo delle macerie. Per ogni turno vengono valutati al massimo due personaggi. Ogni ricerca verso una posizione candidata ha un limite di 320 espansioni. Il movimento ricontrolla il tratto immediato. Un incendio, un blocco prolungato o un bersaglio spostato di almeno 240 unità possono richiedere un nuovo calcolo.

Gli ordini oltre 3072 unità, gli itinerari senza soluzione locale, i piani sopraelevati e i veicoli restano al sistema originale. Le manovre ostili riguardano il combattimento a terra entro 2048 unità dal bersaglio. Truppe aggiuntive, ordini speciali, rete e replay conservano la gestione originale. Il comportamento non garantisce di chiudere ogni via di fuga. I percorsi temporanei vengono cancellati al riavvio della missione.

## Prove

[Filmato in VGA](grafica/aggiramento.mp4) · [Dati della ripresa](opengl/prove/aggiramento.txt) · [Test del pianificatore](opengl/prove/navigazione.txt)

Il filmato mette in scena un'esercitazione guidata sulla mappa di Londra. I quattro agenti della squadra ricevono settori intorno a un punto virtuale. L'indicatore arancione è visibile solo durante questa prova. Nella ripresa il percorso posteriore parte per primo e le altre partenze sono sfalsate. Il calcolo dei tragitti e le collisioni usano il codice del gioco. Le decisioni autonome dei nemici sono verificate separatamente su una mappa di prova con bersagli e ostacoli controllati.

Nella ripresa finale gli scarti dal centro dei quattro settori sono stati di 2, 9, 6 e meno di 1 unità di mappa, rispettivamente per il fronte, i due fianchi e il retro.

Da `analysis` eseguire `./compila-gl.sh`, `./verifica-tattica.sh`, `./verifica-spari.sh`, `./verifica-macerie.sh` e `./cattura-aggiramento.sh`.

## Ritirata e fuoco di copertura

In partita singola con `--ambiente`, un difensore a un terzo della salute massima o meno lascia la formazione. Se il bersaglio è entro 1500 unità, cerca di arretrare di 360 unità. Controlla prima la direzione opposta al bersaglio e poi due diagonali. Evita incendi, salti di quota e ostacoli. Se non trova una via praticabile, il motore conserva il controllo.

Un alleato con Uzi o minigun fuori da una manovra attiva può fornire fuoco di soppressione durante lo spostamento di un compagno entro 950 unità. Entrambi devono aver acquisito lo stesso agente. Per tre turni su dieci, sfalsati per tiratore, il sistema può richiedere il fuoco se il bersaglio è in gittata e la traiettoria diretta lo raggiunge per primo. La cadenza e il tiro ordinario rimangono gestiti dal motore. Il tiro attraverso i varchi mantiene i suoi controlli separati.

## Crolli ravvicinati e macerie

Se un edificio standard conserva al massimo il 75% della salute e riceve un secondo urto da crollo entro 48 turni, il nuovo danno aumenta del 50% arrotondato per difetto. L’onda lascia sempre almeno un punto di salute. La memoria degli urti si azzera a inizio missione e al cambio di edificio.

Il pianificatore controlla anche le singole lastre, dal loro atterraggio fino a 420 turni dalla nascita del gruppo. Usa lo stesso raggio della collisione, così una persona già dentro l’ingombro può uscirne.

## Passi e meteo

Nelle missioni terrestri piovose o nevose il renderer aggiunge precipitazioni e coni di luce attorno ai lampioni. Gli agenti a terra in movimento producono increspature e spruzzi sulla strada bagnata oppure sollevano neve. Il test `./analysis/verifica-meteo.sh 960x540` simula entrambe le condizioni nella stessa scena e salva le anteprime sotto `analysis/work`.
