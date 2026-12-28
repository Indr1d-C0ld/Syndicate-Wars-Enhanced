# Navigazione tattica e accerchiamento

Avvia una partita singola dalla cartella principale con `./avvia-gl.sh --vga --ambiente 1280x720`. Le funzioni tattiche si attivano con `--ambiente`. L'opzione `--vga` applica la palette di 256 colori.

## Come provarla

Apri [un varco pedonale](VARCHI.md) e assegna a un agente una destinazione oltre il muro, anche fuori asse rispetto alla breccia. Il pianificatore locale può proporre un percorso attraverso il varco o una deviazione attorno a un incendio. Se cambi la destinazione, il vecchio percorso perde subito validità. Il nuovo ordine può essere valutato al primo turno disponibile senza attendere la scadenza dei 18 turni previsti per riprovare una ricerca fallita. Per esempio, se hai indicato un punto troppo lontano, puoi subito scegliere una destinazione più vicina oltre una seconda breccia. Rimane il limite globale di due personaggi per turno. Ripetere le stesse coordinate non anticipa la ricerca.

Puoi anche dare l’ordine mentre la breccia si sta formando. Dopo una ricerca locale fallita, un varco diventato disponibile nel frattempo può anticipare il prossimo tentativo. Il controllo considera aperture entro 2500 unità su ciascun asse e larghe abbastanza per l’agente. Il percorso deve comunque superare i controlli di quota, ostacoli e incendi. Se l’ordine è terminato o esiste già un percorso valido, la nuova breccia non devia l’agente.

I personaggi ostili armati si coordinano quando appartengono allo stesso gruppo e hanno già acquisito lo stesso agente come bersaglio. Fino a quattro combattenti partecipano alla manovra. Il primo può mantenere la posizione se ha già un tiro ravvicinato libero. Gli altri cercano i due fianchi e il lato opposto. L'asse della formazione dipende dalla posizione del primo combattente. Se un settore è ostruito vengono provate due angolazioni vicine. Il motore seleziona il bersaglio. L’IA può richiedere anche raffiche di copertura e tiro attraverso una breccia.

Per distribuire la squadra, apri due brecce vicine e manda due agenti verso punti oltre il muro. Quando pianifica un ordine, il gioco controlla il primo varco dei percorsi validi dei compagni dello stesso gruppo. Conta solo gli attraversamenti ancora da compiere. Il varco più richiesto costa 520 unità in più nella ricerca, quindi un’alternativa troppo lunga può restare meno conveniente. Cambiare la destinazione di un compagno libera il suo posto nei calcoli successivi. La scelta non modifica gli ordini già assegnati.

I compagni possono preferire varchi diversi. Un combattente vicino all'imbocco ha precedenza su chi sta arrivando. Il controllo considera i compagni a piedi entro 52 unità di quota dal varco ed esclude quelli privi di sensi o fuori mappa. Chi cede il passo può aspettare fino a 12 tentativi senza perdere il percorso. Quando il passaggio si libera, può ripartire prima che il gioco verifichi se è rimasto fisicamente bloccato. Alla tredicesima attesa consecutiva il pianificatore abbandona il percorso e può cercarne un altro. Il contraccolpo e la ritirata per la perdita di una copertura hanno priorità. Il gioco conserva la verifica finale di ogni passo, compresi gli urti con altri personaggi. I combattenti si orientano verso il bersaglio passando per le direzioni intermedie, lasciando al motore il controllo della posa di sparo. Le pose di camminata, frenata e rotazione seguono lo spostamento effettivo. Il terreno conserva per pochi istanti impronte alternate, granelli e sbuffi di polvere.

### Perdita di sensi e rientro

Con `--ambiente` una guardia che perde conoscenza durante una ritirata interrompe il movimento tattico e il tiro attraverso la breccia. Se il varco si apre mentre è già priva di sensi, la guardia non avvia la reazione. Le stesse regole valgono per i personaggi temporaneamente fuori mappa.

Il pianificatore esclude questi personaggi prima di assegnare le due ricerche disponibili per turno. Un agente con un ordine di movimento non accumula quindi un nuovo ritardo di 18 turni mentre è incosciente. Al rientro il gioco ricontrolla identità, gruppo, destinazione e durata del percorso. Un ordine cambiato, un percorso scaduto o un ostacolo possono comunque richiedere un nuovo calcolo.

## Leggere il percorso sul terreno

**Confronta i percorsi della squadra.** Con `--ambiente` premi **Ctrl + F7** per vedere chi passerà dalla stessa breccia o da quale lato ciascuno aggirerà un incendio. Segui le frecce fino alle mete numerate. L’agente 1 usa il ciano, il 2 l’ambra, il 3 il rosa e il 4 il verde lime. Se più agenti condividono la meta, i numeri appaiono affiancati. Puoi cambiare agente senza perdere la vista d’insieme. **Maiusc + F7** torna al percorso del singolo agente. Ripeti il comando attivo per nascondere la guida.

![Quattro percorsi colorati con mete numerate durante la prova di formazione a Londra](grafica/percorsi-squadra.png)

Entrambe le viste leggono i percorsi locali già calcolati. Non impartiscono ordini e non avviano nuove ricerche. I quattro agenti condividono 64 indicatori. Sui tratti lunghi le frecce si diradano per lasciare spazio a tutte le mete. L’esercitazione londinese usa un bersaglio virtuale per mostrare insieme i quattro percorsi. In partita compaiono solo gli ordini validi sul terreno gestiti dal pianificatore locale.

La numerazione segue i posti della squadra indicati sull’interfaccia. La guida esclude il tratto di un agente se uno degli attraversamenti futuri non è più sicuro. Gli altri percorsi restano visibili. Se non c’è spazio nemmeno per tutte le mete, il gioco dà precedenza agli effetti della scena e omette la guida per quel fotogramma.

Dalla radice usa `./analysis/cattura-percorso.sh --squadra` per ricreare l’immagine. Nel [registro](opengl/prove/percorsi-squadra.txt) confronta gli spostamenti dei quattro agenti con gli stessi ordini a guida spenta, singola e di squadra.

In missione singola con `--ambiente` premi **Maiusc + F7**. Dai all’agente controllato un ordine oltre una breccia oppure indica un punto sicuro oltre un incendio. Quando il pianificatore locale prende in carico il movimento, le frecce ciano indicano la svolta e il rombo dorato indica la meta. Se preferisci cambiare lato, scegli una destinazione intermedia. La guida segue l’ordine corrente e si spegne a ogni nuova missione. F7 da solo mantiene il comando di zoom.

La guida legge il percorso già calcolato, senza spendere altre ricerche A*. Esclude tragitti ordinari, ordini di combattimento, rete e riproduzione. Se le fiamme raggiungono un tratto ancora da percorrere la traccia si nasconde. La distanza tra le frecce si misura dalla meta, così restano ferme sulla strada mentre l’agente avanza. Si disegnano al massimo 64 segni negli spazi rimasti dopo gli effetti della scena. Se lo spazio manca la guida salta quel fotogramma.

![Dettaglio della guida nel test di formazione a Londra](grafica/percorso-tattico.png)

`./analysis/cattura-percorso.sh` ripete l’esercitazione e ritaglia il fotogramma a 1280 × 720. Il bersaglio arancione è virtuale. Per riprodurre le stesse svolte, soltanto nella prova nascosta viene visualizzato il percorso dell’attore 49 assegnato al settore posteriore. Il [confronto dei fotogrammi](opengl/prove/percorso-tattico.txt) isola i pixel della guida e controlla che il pannello rimanga intatto. La [prova tattica](opengl/prove/navigazione.txt) verifica separatamente il comando da tastiera, l’ordine del giocatore, la propagazione del fuoco e l’annullamento.

## Macerie sul percorso

**Riconosci le macerie.** Due barre ambra dietro una freccia indicano un tratto di strada ingombro. Il colore della punta identifica ancora l’agente nella vista di squadra. Sul terreno sgombro le frecce tornano a pulsare. Le due guide controllano il suolo sotto ogni freccia, perciò un ostacolo breve tra due segni può sfuggire. Se il tratto prende fuoco, la traccia si nasconde fino a quando torna disponibile un percorso sicuro.

![L’agente 1 attraverserà le macerie segnalate da due barre dietro ogni punta ciano](grafica/percorso-macerie.png)

La guida campiona `street[k].rubble` a ogni disegno. La doppia barra rimane fissa e occupa la stessa istanza della freccia. Non cambia la meta, la lunghezza espressa in unità di mappa o il limite di 64 segni. La distanza indicata dal monitor misura lo spazio da percorrere, senza stimare i tempi di attraversamento.

Con `./analysis/cattura-percorso.sh --macerie` il test di Londra aggiunge detriti nella cella della quarta freccia a partire dalla meta dell’agente 1 dopo aver calcolato le rotte. I [risultati](opengl/prove/percorso-macerie.txt) riguardano il disegno e la posizione delle frecce. Gli spostamenti di questa esercitazione sono guidati da uno script. La prova tattica controlla anche il confine fra due celle, la rimozione dei detriti e la precedenza del fuoco.

### Quanto rallenta il passo

`city_stride` e `stationary_defenders` condividono la funzione `street_stride`. Il primo interviene sul movimento ordinario. Il secondo può muovere chi non ha ancora fatto un passo tattico in quel turno. Dopo aver evitato i detriti solidi e prima del controllo delle collisioni, la funzione riduce entrambe le componenti dello spostamento a tre quarti se il passo parte da una cella coperta di macerie. La velocità memorizzata resta invariata. Il passo successivo sulla strada libera torna normale.

![Avvicinamento al fotogramma 198 su strada libera a sinistra e tra le macerie a destra](grafica/passo-macerie.png)

Esegui `./analysis/cattura-percorso.sh --passo` a 1280 × 720 per ripetere le due prove. L’agente 1, attore 49 nel registro, raggiunge la meta in 78 spostamenti sul terreno libero e 84 con i detriti. Solo 26 spostamenti iniziano sulla cella ingombra. Gli altri tre agenti mantengono lo stesso numero di passi. Aggiungi `--esporta` per riutilizzare i due fotogrammi e i registri locali.

La prova tattica intercetta il vettore all’ingresso del controllo delle collisioni. Su terreno sgombro, ingombro e di nuovo sgombro la guardia arretra rispettivamente di 12, 9 e 12 unità. L’agente in deviazione avanza di 18, 13,5 e 18. Il registro esprime le componenti in duecentocinquantaseiesimi di unità. La prova controlla anche che il movimento ordinario impedisca un secondo passo tattico nello stesso turno.

## Scelta di un percorso alternativo

**Cambia strada senza cambiare meta.** Se la traccia porta sotto il tiro nemico, lascia la guida accesa e premi **Ctrl + Maiusc + F7** prima di raggiungere l’ostacolo. Se una cella in fiamme blocca la linea diretta, l’agente cerca un passaggio dal lato opposto del fuoco. Davanti a un muro cerca un’altra breccia. Anche nella vista di squadra il comando vale solo per l’agente che controlli.

Le frecce cambiano se il pianificatore trova un percorso praticabile. Se il secondo varco è troppo stretto o ostruito, resta il percorso precedente. Una nuova destinazione sostituisce la richiesta. Tenere premuti i tasti non avvia altre ricerche. Se il fuoco si propaga sul tragitto, la deviazione di sicurezza ha la precedenza. Il comando esclude il movimento ordinario e le manovre di combattimento.

![Due ordini sul terreno. La linea continua aggira il fuoco dall’altro lato o attraversa la seconda breccia per raggiungere B](grafica/percorso-alternativo.svg)

Il tratteggio indica il percorso iniziale, la linea continua quello scelto. Nel primo esempio il fuoco rimane nella stessa cella. Da A (3712, 4224) l’agente passa dalla strada a Z 4416 a quella a Z 4032, sempre verso B (4736, 4224). Nel secondo esempio la mappa è ruotata di 90 gradi. Le due brecce si trovano a X 3810 e X 4290 sullo stesso muro a Z 4100. I numeri e le tappe sono nel [registro della prova](opengl/prove/percorso-alternativo.txt).

La richiesta resta associata all’ordine anche se passi a un compagno. Le pressioni prima dello stesso aggiornamento valgono come una sola richiesta. Il limite complessivo di due ricerche per turno rimane invariato. Se il fuoco taglia la linea diretta, la ricerca esclude il lato usato dalla traccia attuale rispetto al centro della cella. Altrimenti esclude la prima breccia del percorso se è ancora da attraversare. La nuova traccia sostituisce la precedente solo dopo la verifica di un tragitto completo. Il comando non valuta la posizione dei tiratori e non garantisce copertura.

### Esiti sul campo

**Leggi l’esito della richiesta.** Dopo **Ctrl + Maiusc + F7** guarda sotto i riquadri degli innesti e dell’arma. **IN CODA** indica che l’agente attende una ricerca. **ALTRO LATO** conferma che aggirerà il fuoco dal lato opposto. **NUOVO VARCO** conferma il cambio di breccia. **VIA INVARIATA** indica che l’agente conserva il percorso attuale.

I numeri confrontano le distanze residue dalla stessa posizione, in unità di mappa (**U**). Nell’esempio il cambio di lato attorno al fuoco lascia invariata la distanza. Attraversare l’altra breccia aggiunge 55 unità. Le misure si riferiscono al momento della scelta. Il tempo di percorrenza dipende anche da macerie, ferite e altri agenti. La linea sottile si accorcia nei 32 turni di simulazione in cui l’esito può restare visibile. La vista di squadra mostra separatamente l’esito di ciascun agente.

![Quattro esempi di messaggi con ricerca in coda, cambio di lato, varco più lontano e percorso invariato](grafica/dossier-esiti-percorso.png)

La distanza somma i segmenti che restano da percorrere sul piano della mappa e arrotonda il totale all’unità più vicina. Sono esclusi i pesi usati dal pianificatore per valutare macerie e affollamento. Se la via resta invariata compare una sola distanza. L’indicazione in coda può durare meno di un fotogramma se la ricerca avviene subito.

Nella vista singola compare soltanto il messaggio dell’agente controllato. In quella di squadra i messaggi sono ordinati per posto. Se l’ordine scade, cambia la meta o la strada diventa pericolosa, il vecchio esito scompare. Spegnere la guida nasconde gli esiti e lascia l’ordine in corso. L’immagine riunisce quattro stati simulati con le distanze misurate nelle due prove dello schema. Per rigenerarla usa `./analysis/cattura-dossier.sh`.

## Passare oltre le fiamme senza aprire un varco

Indica un punto sul terreno tra 160 e 3072 unità di distanza. Se la prima cella intermedia che blocca la linea diretta brucia, il pianificatore cerca un percorso verso la destinazione sicura. Valgono gli stessi controlli su pendenza, ostacoli e larghezza delle brecce. Un incendio altrove non basta ad attivare la ricerca. Un ordine verso le fiamme, un comando fuori distanza o una ricerca senza soluzione lasciano il controllo al sistema originale. La deviazione non garantisce protezione se il fuoco si espande durante il tragitto.

![Il percorso passa dal lato opposto dell’incendio quando la strada iniziale prende fuoco](grafica/deviazione-incendio.svg)

La [mappa di prova](opengl/test-navigation.inc) ha una cella in fiamme centrata in (4224, 4224). La partenza A è in (3712, 4224) e l’arrivo B in (4736, 4224). I quadratini indicano le quattro svolte o tappe intermedie della traccia `fire detour` nel [registro del test](opengl/prove/navigazione.txt). Il percorso passa 64 unità oltre il bordo della cella. Il disegno rappresenta il centro dell’agente.

Nel secondo riquadro prende fuoco anche la cella centrata in (4224, 4480). La prima tappa resta libera. In precedenza l’agente continuava verso la svolta anche se il percorso oltre l’angolo era ormai bloccato. Ora il controllo segue tutti i tratti rimanenti dell’ordine a terra, compresi gli attraversamenti diagonali molto brevi. Il pianificatore può così sostituire la deviazione prima della svolta. La traccia `fire reroute` passa per Z = 4032 anziché 4416. La meta B resta identica e la guida di Maiusc + F7 segue il nuovo percorso.

Il gioco controlla le celle anche a guida spenta. Un incendio lontano, un tratto già superato e una manovra di combattimento non attivano questa nuova ricerca. Se nel frattempo la strada diretta si è liberata e mancano brecce, il movimento torna al sistema originale. Le ricerche per cambiare strada condividono il limite di due per turno con gli altri ordini e le manovre. Il controllo prima del singolo passo rimane attivo anche in attesa di una ricerca.

Una nuova accensione sul tratto diretto dopo una ricerca fallita può anticipare il tentativo successivo. Lo stesso focolaio non consuma il budget a ogni turno. Se tre compagni ricevono insieme l’ordine di aggirare un incendio, il terzo può essere servito dal turno seguente. Un percorso valido resta attivo e ogni passo viene ricontrollato.

Nel [test in missione](opengl/prove/deviazione-incendio.txt) all’ottavo turno si accende la cella della scena di Londra. Un pedone simulato con raggio 80 prova ciascuna delle otto direzioni dai centri delle celle vicine verso la cella opposta. Al turno 20 la prima propagazione raggiunge cinque percorsi con meta ancora sicura. Tutti e cinque trovano una via alternativa. Altre due destinazioni bruciano e un tragitto resta libero. Per isolare l’effetto dell’incendio la prova riutilizza le posizioni iniziali e ricontrolla ogni tratto sulla mappa reale senza impartire ordini alla squadra. La prova controllata separata verifica lo spostamento, i cambi d’ordine, l’assenza di una via di uscita e lo spegnimento.

## Attraversare una diagonale

Un segmento tra due punti sicuri può attraversare per un tratto brevissimo una terza cella. Nella [prova su mappa controllata](opengl/test-navigation.inc) il percorso da (4009, 4008) a (4201, 4200) entra nella cella a est quando X raggiunge 4096 e ne esce a 4097. Se quella cella brucia, il pianificatore trova un percorso in due tratti. Se il fuoco si accende dopo la scelta del percorso, il controllo prima del passo ferma l’agente.

Il [controllo del percorso](opengl/navigation.inc) confronta l’ordine di attraversamento dei confini delle celle. Se due confini vengono raggiunti nello stesso istante, il percorso tocca un vertice e prosegue direttamente nella cella diagonale. La destinazione deve sempre essere percorribile. Un agente già in una cella pericolosa può lasciarla. Il controllo segue il centro dell’agente. Restano separati la larghezza dei varchi, la collisione fisica, il campionamento delle quote e il costo delle macerie.

### Contatti nelle celle libere

Il movimento ordinario e i percorsi tattici della versione OpenGL passano per lo stesso controllo delle collisioni. Nella scansione originale il risultato locale poteva restare indeterminato in assenza di ostacoli. A Londra questo provocava soste ripetute nei cambi di direzione dell’agente diretto al settore posteriore. La [copia generata durante la compilazione](opengl/movement.py) inizializza il risultato a zero prima di esaminare gli occupanti di ciascuna cella. Le regole sui contatti reali restano in vigore.

Dopo la modifica ricompila con `./analysis/compila-gl.sh` prima di eseguire `./analysis/verifica-tattica.sh`. Il banco di prova estrae la scansione dalla copia compilata e alterna una cella con un ostacolo, una vuota e una con un occupante che lascia passare l’agente.

## Portata e limiti

Il pianificatore A* lavora su una griglia locale di 25 × 25 punti distanti 192 unità, con due punti aggiuntivi ai lati di ciascuna apertura vicina. Valuta larghezza e quota, scarta incendi e ingombri solidi degli arredi e aumenta il costo delle macerie. Per ogni turno vengono valutati al massimo due personaggi. Ogni ricerca verso una posizione candidata ha un limite di 320 espansioni. Il movimento ricontrolla il tratto immediato. Un incendio, un blocco prolungato o un bersaglio spostato di almeno 240 unità possono richiedere un nuovo calcolo.

Gli ordini oltre 3072 unità, gli itinerari senza soluzione locale, i piani sopraelevati e i veicoli restano al sistema originale. Le manovre ostili riguardano il combattimento a terra entro 2048 unità dal bersaglio. Truppe aggiuntive, ordini speciali, rete e replay conservano la gestione originale. Il comportamento non garantisce di chiudere ogni via di fuga. I percorsi temporanei vengono cancellati al riavvio della missione.

## Prove

[Filmato in VGA](grafica/aggiramento.mp4) · [Dati della ripresa](opengl/prove/aggiramento.txt) · [Test del pianificatore](opengl/prove/navigazione.txt)

La riga `GL route corners` confronta sulla griglia di Londra il passaggio in entrambe le direzioni con lo stato della cella laterale. Controlla anche il passaggio esatto sul vertice. La prova usa i dati della mappa senza accendere incendi o spostare personaggi. Le fiamme, il cambio di percorso e la riapertura sono verificati a parte sulla mappa controllata.

Nell’esercitazione le righe `GL route actor` contano gli spostamenti effettivi dopo la collisione nativa. Per ogni agente la verifica richiede almeno un movimento, zero attraversamenti di celle interdette e zero punti del percorso ancora da raggiungere. Il controllo finale delle distanze usa la posizione reale, con una tolleranza inferiore a 15 unità per ognuno dei quattro settori.

Il filmato mette in scena un'esercitazione guidata sulla mappa di Londra. I quattro agenti della squadra ricevono settori intorno a un punto virtuale. L'indicatore arancione è visibile solo durante questa prova. Nella ripresa il percorso posteriore parte per primo e le altre partenze sono sfalsate. Il calcolo dei tragitti e le collisioni usano il codice del gioco. Le decisioni autonome dei nemici sono verificate separatamente su una mappa di prova con bersagli e ostacoli controllati.

Nella ripresa finale gli scarti dal centro dei quattro settori sono stati di 2, 9, 6 e meno di 1 unità di mappa, rispettivamente per il fronte, i due fianchi e il retro.

Da `analysis` eseguire `./compila-gl.sh`, `./verifica-tattica.sh`, `./verifica-spari.sh`, `./verifica-macerie.sh` e `./cattura-aggiramento.sh`.

## Ritirata e fuoco di copertura

In partita singola con `--ambiente`, un difensore a un terzo della salute massima o meno lascia la formazione. Se il bersaglio è entro 1500 unità, cerca di arretrare di 360 unità. Confronta la direzione opposta al bersaglio e due diagonali. Scarta i tratti bloccati da incendi, dislivelli e ostacoli. Ordina quelli percorribili in base alla quantità di macerie attraversata e prova i percorsi con A* in questo ordine. A parità di costo mantiene la precedenza della linea retta. Se entrambe le diagonali sono in fiamme può ancora arretrare sulle macerie. Se non trova una via praticabile, il motore conserva il controllo.

Un alleato con Uzi o minigun fuori da una manovra attiva può fornire fuoco di soppressione durante lo spostamento di un compagno entro 950 unità. Entrambi devono aver acquisito lo stesso agente. Per tre turni su dieci, sfalsati per tiratore, il sistema può richiedere il fuoco se il bersaglio è in gittata e la traiettoria diretta lo raggiunge per primo. La cadenza e il tiro ordinario rimangono gestiti dal motore. Il tiro attraverso i varchi mantiene i suoi controlli separati.

## Crolli ravvicinati e macerie

Se un edificio standard conserva al massimo il 75% della salute e riceve un secondo urto da crollo entro 48 turni, il nuovo danno aumenta del 50% arrotondato per difetto. L’onda lascia sempre almeno un punto di salute. Un incendio successivo può però provocare il cedimento di un edificio standard già indebolito. Servono almeno 56 turni di calore al piano inferiore, 48 al successivo e una salute al massimo pari al 55% del valore di picco. La memoria degli urti si azzera a inizio missione e al cambio di edificio.

Il pianificatore controlla anche le singole lastre, dal loro atterraggio fino a 420 turni dalla nascita del gruppo. Usa lo stesso raggio della collisione, così una persona già dentro l’ingombro può uscirne.

## Incendi e passaggi a terra

Un muro può proteggere un percorso di ritirata. Se la cella accanto prende fuoco, considera anche l’effetto di una breccia prima di sfondare. Al dodicesimo turno del focolaio, il gioco controlla le quattro direzioni cardinali a partire da quella del vento. Il fuoco può raggiungere due celle vicine, una con la pioggia, fino a due generazioni. Un ostacolo lascia disponibile il tentativo per la direzione successiva. Una breccia aperta dopo quel turno non riattiva il focolaio.

Per ogni coppia di celle il controllo segue la linea tra i centri e usa la quota del terreno al confine. Verifica le pareti con la stessa geometria dei percorsi A*. Una barriera attraversabile o un’apertura già libera a livello stradale lascia passare una scintilla, a meno che intervenga un secondo muro. Il margine per le spalle serve soltanto agli agenti. Restano validi i vincoli sulla superficie stradale e sul dislivello. Questo modello riguarda il contagio tra celle. Incendi interni, danni diretti e detriti incandescenti possono accendere focolai indipendenti.

![Fiamme e fumo nella prova guidata su una strada di Londra](grafica/vga-incendio-strada.png)

Da `analysis` esegui `./verifica-macerie.sh` per simulare una parete con un impianto carico dall’altro lato e verificare la propagazione prima e dopo il distacco del pannello. Con `SWFX_VGA_TEST=1 SWFX_VGA_CAPTURE=1 ./verifica-gl.sh 960x540 ambiente` puoi controllare le coppie di celle in entrambe le direzioni sulla mappa di Londra. La scena guidata mostra un incendio all’aperto. Il fotogramma 120 è in `work/gl/960x540/vga-sprite.bmp`. [Prove registrate](opengl/prove/incendi.txt).

### Quando torna percorribile la strada

Il tempo si conta dall’accensione di ciascuna cella. Con la pioggia il primo turno libero dal fuoco è il 48°, con la neve il 60° e all’asciutto il 92°. Da quel turno A*, la scelta di un fianco e il passo di ritirata accettano la cella se non ci sono altri ostacoli. Rimangono il rallentamento delle macerie e la collisione con le lastre. Gli ordini già terminati non ripartono da soli. Per altri 50 turni la traccia a terra impedisce una nuova accensione. Da sola non riscalda più automobili, detriti o edifici.

### Fumo dopo lo spegnimento

La [prova del fumo](opengl/prove/fumo-stradale.txt) segue gli stessi sette incendi. Al turno 100 il primo tratto è percorribile e restano in aria nove volute del focolaio spento. Tra 107 e 108 cambia la direzione della raffica. Al 124 tutti gli incendi sono spenti, ma si vedono ancora 44 particelle di fumo. Al 151 sono scomparse. Le catture usano il turno in cui il motore prepara la strada, perché la simulazione può avanzare prima della presentazione del fotogramma.

![Fiamme, fumo residuo e strada libera dalle fiamme](grafica/vga-fumo-stradale.png)

Il [disegno delle volute](opengl/street_fx.inc) ricostruisce la deriva dal vento di ogni turno trascorso dopo l’emissione. Una cella adiacente chiusa attenua il movimento in quella direzione. La pioggia riduce la salita al 68%. Ogni cella produce al massimo una voluta ogni tre turni, fino a nove contemporanee. La coda di fumo usa gli spazi liberi dopo gli effetti attivi e riserva 64 posti per la guida. Non emette luce, non infligge danni e non blocca un ordine di movimento.

Nella [sequenza di Londra](grafica/vga-riapertura.png) il focolaio iniziale nasce al turno 8. Al turno 99 brucia ancora, al 100 il terreno è percorribile con le macerie presenti. Al turno 120 restano quattro incendi sui sette della prima immagine. Le registrazioni a parità di fotogramma possono raggiungere turni diversi. Il log riporta il tempo di simulazione nel campo `tick`.

Da `analysis` puoi ripetere la prova a 1280 × 720 con `SWFX_VGA_TEST=1 SWFX_PANEL_CLIP=1 ./verifica-gl.sh 1280x720 ambiente`. Le immagini del confronto sono ritagli dei fotogrammi 180 e 240, salvati come `city-060.bmp` e `city-090.bmp` in `work/gl/1280x720`. Le prove isolate `./verifica-tattica.sh` e `./verifica-macerie.sh` controllano anche la ritirata con le altre due vie in fiamme e il limite di riaccensione nei tre climi.

## Passi e meteo

Nelle missioni terrestri piovose o nevose il renderer aggiunge precipitazioni e coni di luce attorno ai lampioni. Gli agenti a terra in movimento producono increspature e spruzzi sulla strada bagnata oppure sollevano neve. Gli spruzzi ricadono sul piano locale campionato per le onde del tallone. Le 32 altezze possibili degli spruzzi corrispondono a tempi di volo compresi fra circa 4,6 e 7 passi. Il tempo cresce con la radice quadrata dell’altezza per mantenere costante l’accelerazione verticale. Quando ricade la goccia più alta delle quattro sollevate a ogni passo, un anello si espande dal punto di impatto e si attenua in quattro passi di simulazione. La proiezione segue lo stesso piano locale delle onde del tallone e della punta. Le 64 impronte possono quindi generare al massimo 192 anelli simultanei. La direzione e la lunghezza di ogni goccia dipendono dallo spostamento proiettato in un passo di simulazione, indipendentemente dalla frequenza di rendering. La lunghezza delle scie di pioggia segue la velocità verticale proiettata di ciascuno strato. Lo shader limita il semiasse fra 4 e 9,4 unità della griglia locale e lascia un quarto della cella come margine per non tagliare le estremità inclinate. Nella neve, alla deriva comune si somma una piccola oscillazione ellittica. Ogni fiocco mantiene la propria fase e compie uno o due giri per ciclo. In pausa il moto si arresta e al riavvio del ciclo la traiettoria rimane continua. Lo spostamento delle precipitazioni somma il contributo del vento proiettato sullo schermo per ogni intervallo di simulazione. La rotazione della telecamera cambia la direzione della deriva senza spostare di colpo le particelle già in scena. La deriva riparte da zero al cambio di mappa, missione o tipo di precipitazione. Per evitare salti al riavvio del ciclo di animazione, ciascuno dei due strati di precipitazioni usa uno spostamento continuo. Prima del passaggio allo shader, lo spostamento viene ridotto al periodo di 256 celle della trama. La prova tattica controlla entrambi i lati del punto di riavvio per pioggia e neve. Per le increspature della pioggia il motore misura la pendenza della strada su due assi di 64 unità centrati sul tacco. Memorizza i dislivelli al contatto e li usa per proiettare entrambi gli anelli. Se un campione dista più di 32 unità in verticale dal centro, il relativo asse resta orizzontale per evitare di seguire il bordo di un salto. La proiezione determina larghezza, altezza e inclinazione dell’ellisse indipendentemente dalla direzione del piede. Dopo un passo e mezzo di animazione dal contatto del tallone, un secondo anello compare sulla punta. Si allarga sullo stesso piano stradale e si attenua fino a sparire insieme al primo al settimo passo. Il calcolo approssima la strada con un piano locale e mantiene un raggio minimo per la leggibilità a distanza. Sui percorsi tattici e nel controllo manuale sotto pioggia o neve, un appoggio ogni 96 unità di mappa segue il tratto effettivamente percorso dopo il controllo delle collisioni. Il passaggio da una modalità di guida all’altra conserva la distanza residua. Attendere davanti a un varco non genera impronte. Ogni appoggio registra separatamente la quota del terreno sotto il tacco e sotto la punta, distanti 13 unità. Se il dislivello supera 13 unità la punta resta alla quota del tacco. Se il terreno sotto il tacco dista più di 52 unità in verticale dal personaggio, entrambi i punti mantengono la quota del personaggio. Se un movimento copre due appoggi, il motore li colloca entrambi lungo il tratto e alterna il lato del piede. La distanza residua passa al tratto successivo anche in curva. Uno spostamento di almeno 192 unità in una sola volta azzera il conteggio senza generare tracce intermedie. Ogni appoggio conserva la condizione meteorologica del momento del contatto. Sulla neve il bordo di tacco e punta riceve un riflesso chiaro e l’impronta si attenua in 48 passi di animazione anziché 24. Lo spostamento iniziale dietro al piede usa una distanza negativa in virgola mobile. Questo corregge un errore di segno che poteva proiettare fuori scena spruzzi, granelli e neve. Gli spruzzi d’acqua si esauriscono in 7 passi. La neve sollevata dallo stivale resta in aria per 10 passi. I granelli perdono slancio mentre il vento del momento del contatto li sposta lateralmente. Il calcolo avviene sulla mappa, così la rotazione della telecamera non cambia la traiettoria né sposta l’impronta. Il limite complessivo rimane di 64 impronte e i percorsi dei personaggi non cambiano. Il test `./analysis/verifica-meteo.sh 960x540` simula entrambe le condizioni nella stessa scena e salva le anteprime sotto `analysis/work`.
