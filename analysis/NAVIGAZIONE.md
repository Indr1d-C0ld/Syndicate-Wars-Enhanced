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

Entrambe le viste leggono i percorsi locali già calcolati. Non impartiscono ordini e non avviano nuove ricerche. I percorsi attivi dei quattro agenti condividono 64 indicatori. Sui tratti lunghi le frecce si diradano per lasciare spazio a tutte le mete. L’esercitazione londinese usa un bersaglio virtuale per mostrare insieme i quattro percorsi. In partita compaiono solo gli ordini validi sul terreno gestiti dal pianificatore locale.

**Distingui i compagni all’uscita di un vicolo.** Se due mete appaiono molto vicine sullo schermo, i cerchi numerati si separano in orizzontale. Ciascuno conserva il suo colore e la sua profondità. Se più agenti condividono un punto, leggi i numeri in ordine da sinistra a destra. Le frecce continuano a indicare le mete effettive. Puoi così chiedere una deviazione al compagno giusto anche quando tutti convergono sullo stesso ingresso.

![Quattro numeri distinti sopra le frecce convergenti nella prova londinese con mete virtuali ravvicinate](grafica/mete-vicine.png)

**Segui una meta al bordo dello schermo.** Con **Ctrl + F7** osserva le frecce mentre sposti la telecamera. Finché la meta è in campo, il suo numero rientra dal margine superiore o inferiore. Se il pannello della squadra copre il cerchio, il gioco cerca uno spazio libero nelle vicinanze. Le frecce continuano a puntare alla destinazione originale. Quando la meta esce dall’inquadratura, il numero scompare.

Nella prova di Londra vedi a sinistra il bordo superiore e a destra quello inferiore, entrambi ingranditi due volte. Il numero 1 scende sotto il pannello dell’arma e il 2 trova spazio accanto. Edifici, veicoli e pannelli estesi possono ancora nascondere un numero.

![Due coppie di mete numerate vicino ai bordi superiore e inferiore dello schermo](grafica/mete-bordi.png)

**Leggi i numeri accanto al radar.** Quando due mete raggiungono il margine destro del radar o la barra verticale a sinistra, i cerchi possono scorrere insieme verso destra. Leggili nello stesso ordine da sinistra a destra, poi segui le punte delle frecce per capire dove si fermeranno gli agenti. Gli anelli colorati identificano sempre gli stessi compagni.

Il primo ritaglio mostra 1 e 2 accanto alla barra di stato. Nel secondo, 3 e 4 affiancano il radar. Se una meta è molto all’interno del radar, il numero può restare nascosto. Sposta la telecamera per scoprirlo.

![I numeri della squadra rimangono in ordine accanto alla barra di stato e al radar](grafica/mete-radar.png)

La numerazione segue i posti della squadra indicati sull’interfaccia. La guida esclude il tratto di un agente se uno degli attraversamenti futuri non è più sicuro. Gli altri percorsi restano visibili. Se non c’è spazio nemmeno per tutte le mete, il gioco dà precedenza agli effetti della scena e omette la guida per quel fotogramma.

Dalla radice usa `./analysis/cattura-percorso.sh --squadra` per ricreare l’immagine. Nel [registro](opengl/prove/percorsi-squadra.txt) confronta gli spostamenti dei quattro agenti con gli stessi ordini a guida spenta, singola e di squadra.

Con `./analysis/cattura-percorso.sh --mete` riproduci la [prova delle mete vicine](opengl/prove/mete-vicine.txt). Le quattro mete virtuali distano dieci unità di mappa l’una dalla successiva. La prova conta le sovrapposizioni prima e dopo la disposizione dei cerchi, verifica la maschera dell’interfaccia e misura gli spostamenti per il confronto con la prova ordinaria. La verifica tattica copre 30.720 disposizioni con entrambe le dimensioni dei cerchi.

Con `./analysis/cattura-percorso.sh --bordi` riproduci la [prova dei margini](opengl/prove/mete-bordi.txt). Due coppie di mete virtuali partono ai bordi opposti. La prova legge 60 celle delle cifre a ciascuna delle tre risoluzioni. Le verifiche tattiche coprono 32.768 disposizioni ai bordi e 308 spessori dei pannelli.

Con `./analysis/cattura-percorso.sh --radar` riproduci la [prova del radar](opengl/prove/mete-radar.txt). La prova colloca due mete virtuali sul margine sinistro e altre due appena dentro il radar. Controlla le quattro cifre alle tre risoluzioni. Le verifiche tattiche coprono 304 disposizioni della barra, ordine invertito dei posti e spazio insufficiente per spostare una coppia.

Il calcolo avviene dopo la proiezione. Per ogni coppia si ricava lo spazio orizzontale necessario dal diametro e dalla differenza di quota sullo schermo. Due passaggi in direzioni opposte ripartiscono lo spostamento tra i cerchi. I bordi laterali limitano la correzione. Una meta fuori campo non sposta quelle visibili. Pareti, veicoli e pannelli possono ancora coprire i numeri. Le guide attive condividono 64 segni.

Il gioco riporta il cerchio entro i margini verticali prima di separare i numeri in orizzontale. Entro cinque raggi dal bordo, cerca una posizione libera verso il centro della finestra, per uno spostamento massimo di altri sei raggi. Rispetta gli altri cerchi e la maschera dell’interfaccia. Se manca spazio il pannello ha la precedenza. La correzione riguarda solo i numeri della guida di squadra.

Vicino al lato sinistro e nel quarto sinistro della metà inferiore dello schermo, la guida cerca una fascia libera a destra. Legge la maschera del pannello colonna per colonna e può spostare ogni cerchio al massimo di sei raggi. Se lo spazio finisce, annulla gli spostamenti che coprirebbero o scavalcherebbero un vicino. A ogni fotogramma riparte dalle posizioni proiettate, anche quando il motore riutilizza la stessa scena.

La prova sostituisce solo le tracce disegnate nei primi istanti dell’esercitazione. Gli agenti continuano a eseguire i quattro ordini della formazione. Le posizioni delle mete virtuali servono a verificare la leggibilità e non simulano l’affollamento di un varco.

In missione singola con `--ambiente` premi **Maiusc + F7**. Dai all’agente controllato un ordine oltre una breccia oppure indica un punto sicuro oltre un incendio o un ostacolo solido. Quando il pianificatore locale prende in carico il movimento, le frecce ciano indicano la svolta e il rombo dorato indica la meta. Se preferisci cambiare lato, scegli una destinazione intermedia. La guida segue l’ordine corrente e si spegne a ogni nuova missione. F7 da solo mantiene il comando di zoom.

La guida legge il percorso già calcolato, senza spendere altre ricerche A*. Esclude tragitti ordinari, ordini di combattimento, rete e riproduzione. Se le fiamme o un ostacolo solido bloccano un tratto ancora da percorrere, la traccia si nasconde. La distanza tra le frecce si misura dalla meta, così restano ferme sulla strada mentre l’agente avanza. I percorsi attivi usano al massimo 64 segni negli spazi rimasti dopo gli effetti della scena. Se lo spazio manca la guida salta quel fotogramma.

![Dettaglio della guida nel test di formazione a Londra](grafica/percorso-tattico.png)

`./analysis/cattura-percorso.sh` ripete l’esercitazione e ritaglia il fotogramma a 1280 × 720. Il bersaglio arancione è virtuale. Per riprodurre le stesse svolte, soltanto nella prova nascosta viene visualizzato il percorso dell’attore 49 assegnato al settore posteriore. Il [confronto dei fotogrammi](opengl/prove/percorso-tattico.txt) isola i pixel della guida e controlla che il pannello rimanga intatto. La [prova tattica](opengl/prove/navigazione.txt) verifica separatamente il comando da tastiera, l’ordine del giocatore, la propagazione del fuoco e l’annullamento.

## Macerie sul percorso

**Anticipa le macerie.** Nell’immagine segui la traccia ciano da destra verso sinistra. **Una barra ambra** avverte che incontrerai detriti entro la prossima freccia o la meta. **Due barre** indicano macerie proprio sotto la freccia. La punta conserva il colore dell’agente. Sul terreno sgombro la traccia pulsa come di consueto.

Entrambe le guide seguono le curve tra le frecce anche quando gli indicatori si diradano nella vista di squadra. L’avviso si aggiorna quando i detriti compaiono o vengono rimossi. Un breve tratto tra l’agente e la prima freccia può ancora rimanere senza avviso. Se il fuoco interrompe il percorso, la traccia scompare finché torna disponibile una via sicura.

![Una barra anticipa il tratto con due barre lungo il percorso ciano verso la meta 1](grafica/percorso-macerie.png)

La guida legge `street[k].rubble` durante il disegno. Per verificare anche gli attraversamenti diagonali molto brevi usa lo stesso controllo delle celle del pianificatore. I tempi di attraversamento dei bordi si calcolano sul segmento originale. Arrotondare prima la posizione delle frecce potrebbe trasformare il contatto con un vertice in un falso ingresso nella cella adiacente.

Se tra due indicatori c’è una svolta, il controllo segue la strada fino alla curva e poi prosegue lungo il tratto successivo. Quando una freccia viene omessa per rispettare il limite di 64 segni, il suo preavviso passa alla freccia precedente nel senso di marcia. Le due barre hanno precedenza sulla barra singola e usano lo stesso spazio grafico. La distanza mostrata dal monitor rimane una misura del percorso in unità di mappa.

Con `./analysis/cattura-percorso.sh --macerie` il test di Londra aggiunge detriti nella cella della quarta freccia a partire dalla meta dell’agente 1 dopo aver calcolato le rotte. I [risultati](opengl/prove/percorso-macerie.txt) riguardano il disegno e la posizione delle frecce. Gli spostamenti di questa esercitazione sono guidati da uno script. Nel registro, `approach` conta le frecce con una barra e `warnings` quelle con due. La prova tattica verifica anche 1.458 contatti con un vertice, 85.344 combinazioni di spaziatura e posizione dell’avviso, un ingresso in diagonale per una frazione di unità, la rimozione dei detriti e la precedenza del fuoco.

### Quanto rallenta il passo

`city_stride` e `stationary_defenders` condividono la funzione `street_stride`. Il primo interviene sul movimento ordinario. Il secondo può muovere chi non ha ancora fatto un passo tattico in quel turno. Dopo aver evitato i detriti solidi e prima del controllo delle collisioni, la funzione riduce entrambe le componenti dello spostamento a tre quarti se il passo parte da una cella coperta di macerie. La velocità memorizzata resta invariata. Il passo successivo sulla strada libera torna normale.

![Avvicinamento al fotogramma 198 su strada libera a sinistra e tra le macerie a destra](grafica/passo-macerie.png)

Esegui `./analysis/cattura-percorso.sh --passo` a 1280 × 720 per ripetere le due prove. L’agente 1, attore 49 nel registro, raggiunge la meta in 78 spostamenti sul terreno libero e 84 con i detriti. Solo 26 spostamenti iniziano sulla cella ingombra. Gli altri tre agenti mantengono lo stesso numero di passi. Aggiungi `--esporta` per riutilizzare i due fotogrammi e i registri locali.

La prova tattica intercetta il vettore all’ingresso del controllo delle collisioni. Su terreno sgombro, ingombro e di nuovo sgombro la guardia arretra rispettivamente di 12, 9 e 12 unità. L’agente in deviazione avanza di 18, 13,5 e 18. Il registro esprime le componenti in duecentocinquantaseiesimi di unità. La prova controlla anche che il movimento ordinario impedisca un secondo passo tattico nello stesso turno.

## Scelta di un percorso alternativo

**Cambia strada senza cambiare meta.** Se la traccia porta sotto il tiro nemico, lascia la guida accesa e premi **Ctrl + Maiusc + F7** prima di raggiungere l’ostacolo. Se una cella in fiamme blocca la linea diretta, l’agente cerca un passaggio dal lato opposto del fuoco. Davanti a un muro cerca un’altra breccia. Anche nella vista di squadra il comando vale solo per l’agente che controlli.

**Scegli il lato dopo un crollo.** Se la prima deviazione espone un agente al tiro di un cecchino, chiedi un’altra via prima che superi la lastra. Il pianificatore prova ad aggirare dal lato opposto l’ostacolo solido più vicino che blocca la linea diretta verso la meta. Hanno precedenza un incendio su quella linea o una breccia ancora da attraversare. Il pianificatore verifica se la via è percorribile. La scelta del lato che offre riparo spetta a te.

Le frecce cambiano se il pianificatore trova un percorso praticabile. Se il secondo varco è troppo stretto o ostruito, resta il percorso precedente. Una nuova destinazione sostituisce la richiesta. Tenere premuti i tasti non avvia altre ricerche. Se un nuovo incendio o un oggetto appena caduto blocca il tragitto, la deviazione di sicurezza ha la precedenza. Il comando esclude il movimento ordinario e le manovre di combattimento.

![Due ordini sul terreno. La linea continua aggira il fuoco dall’altro lato o attraversa la seconda breccia per raggiungere B](grafica/percorso-alternativo.svg)

Il tratteggio indica il percorso iniziale, la linea continua quello scelto. Nel primo esempio il fuoco rimane nella stessa cella. Da A (3712, 4224) l’agente passa dalla strada a Z 4416 a quella a Z 4032, sempre verso B (4736, 4224). Nel secondo esempio la mappa è ruotata di 90 gradi. Le due brecce si trovano a X 3810 e X 4290 sullo stesso muro a Z 4100. I numeri e le tappe sono nel [registro della prova](opengl/prove/percorso-alternativo.txt).

La richiesta resta associata all’ordine anche se passi a un compagno. Le pressioni prima dello stesso aggiornamento valgono come una sola richiesta. Il limite complessivo di due ricerche per turno rimane invariato. Se il fuoco taglia la linea diretta, la ricerca esclude il lato usato dalla traccia attuale rispetto al centro della cella. Altrimenti esclude la prima breccia del percorso se è ancora da attraversare.

Se resta un ostacolo solido, il gioco confronta le distanze dai centri delle lastre e degli arredi che bloccano la linea verso la meta. La scelta tiene conto della quota e del momento dell’impatto. Per separare i due lati passa per il centro più vicino una linea perpendicolare alla direzione dell’ordine. Anche in diagonale, il nuovo percorso deve attraversarla dal lato opposto. Un oggetto già superato o rimosso non provoca un ritorno sui propri passi. Se il tentativo fallisce, l’ordine in corso resta valido.

**Cambia il percorso di un compagno mentre copri la strada.** In giocatore singolo con `--ambiente`, apri la guida di squadra con **Ctrl + F7**. Mantieni il controllo dell’agente 1 e premi **Ctrl + Maiusc + 3** per chiedere al 3 un’altra via verso la stessa meta. Usa il numero accanto alla destinazione, da **1 a 4** sulla fila superiore o sul tastierino numerico. Puoi inviare una richiesta distinta per ciascun agente. La squadra continua a condividere due ricerche per turno.

La selezione rimane invariata. Se il posto è vuoto, l’agente è incosciente o manca un percorso tattico attivo verso un punto, il comando non ha effetto. Rilascia il numero prima di ripetere la richiesta.

La prova di Londra simula i quattro comandi su ordini temporanei e ripristina lo stato prima di misurare i percorsi. Nel registro, `mask=f` indica quattro richieste accettate, `control_changed=0` e `planner_changed=0` confermano che il comando lascia invariati agente e turno di ricerca. La prova tattica verifica anche l’esecuzione di tre richieste in due turni.

### Esiti sul campo

**Leggi l’esito della richiesta.** Per entrambi i comandi guarda sotto i riquadri degli innesti e dell’arma. **IN CODA** indica che l’agente attende una ricerca. **ALTRO LATO** conferma il cambio di lato attorno al fuoco o a un ostacolo solido. **NUOVO VARCO** conferma il cambio di breccia. **VIA INVARIATA** indica che l’agente conserva il percorso attuale.

**Quanto tempo guadagni?** Quando l’agente cambia strada, **T** confronta il tempo stimato sul nuovo percorso con quello sul precedente. Le distanze in unità di mappa (**U**) partono dalla stessa posizione. L’agente 02 percorre ancora 1.168 unità, ma evita 256 unità di macerie. **T-7%** indica che dovrebbe impiegare circa il 7% in meno. L’agente 03 passa per un’altra breccia e aggiunge 55 unità al tragitto. **T+4%** indica che impiegherà un po’ di più.

La stima di un cambio di strada usa il terreno al momento della ricerca e presume un passo costante, ridotto a tre quarti sulle macerie. **T 0%** indica tempi equivalenti dopo l’arrotondamento. Ferite, code ai varchi e nuovi crolli possono cambiare il tempo effettivo. La barra si accorcia per 32 turni di simulazione. La guida di squadra mostra un esito per agente.

![Quattro esempi con richiesta in coda, cambio di lato più rapido del 7%, altra breccia più lenta del 4% e percorso invariato](grafica/dossier-esiti-percorso.png)

**Confronta due strade prima di dare l’ordine.** Premi **Ctrl + Maiusc + 9** sulla fila superiore o sul tastierino. Con **Maiusc + F7** confronti le vie dell’agente controllato. Con **Ctrl + F7** confronti quelle della squadra. Gli agenti proseguono sulla strada attuale. Le frecce continuano a indicare la via che stanno seguendo.

**STIMA LATO** confronta i due lati di un incendio o di un ostacolo solido. **STIMA V 0>1** confronta due varchi e conta gli altri agenti diretti verso ciascuno. Nell’esempio il 02 potrebbe risparmiare il 4% del tempo, ma raggiungerebbe il varco del primo agente. Il 03 potrebbe guadagnare il 7% aggirando il fuoco dall’altro lato.

La stima resta visibile fino a 32 turni di simulazione. Per cambiare strada puoi usare **Ctrl + Maiusc + F7** o, nella guida di squadra, **Ctrl + Maiusc + 1–4**. Il nuovo ordine ricalcola il tragitto dalla posizione raggiunta nel frattempo. Una richiesta di stima lascia in coda gli ordini già impartiti.

![Tre stime prima di cambiare strada. Due varchi con un compagno sul passaggio alternativo e un cambio di lato più rapido del 7%](grafica/dossier-esiti-stima.png)

**Segui i compagni diretti alle brecce.** Nell’anteprima con **Ctrl + Maiusc + 9** il numero a sinistra conta i compagni che devono ancora attraversare il tuo varco. Quello a destra conta chi è diretto al varco alternativo. I valori cambiano quando un compagno passa, cambia ordine o non può più proseguire. Contano solo gli ordini attivi. Puoi confrontare le due vie senza prenotare passaggi.

Segui l’agente 02 in tre momenti. **0>1** in arancione segnala che il varco più rapido è anche il più affollato. Quando il compagno passa, **0>0** in bianco indica che entrambi i varchi sono liberi da altri agenti della squadra. Un altro compagno si dirige verso il varco attuale del 02 e **1>0** in ciano favorisce l’alternativa. **T-4%** resta invariato perché misura il tempo di cammino ed esclude le attese.

![Tre letture per l’agente 02. Un compagno sul varco alternativo, entrambi liberi, poi un compagno sul varco attuale](grafica/dossier-esiti-flusso.png)

Nella guida di squadra prova **Ctrl + Maiusc + 1** mentre osservi il 02. Se il primo agente cambia varco, i numeri del secondo si aggiornano senza far ripartire il conto alla rovescia. Nella prova con due brecce, cambiando due volte la strada del primo agente, il 02 passa da **0>1** a **1>0** e poi di nuovo a **0>1**.

**Guarda la deviazione sulla strada.** Attiva la guida singola con **Maiusc + F7**, poi premi **Ctrl + Maiusc + 9**. Le frecce ciano indicano l’ordine attivo. I punti avorio tracciano l’alternativa dalla posizione in cui hai chiesto la stima. La destinazione è la stessa. Nella guida di squadra le stime compaiono inizialmente nei messaggi individuali.

I punti scompaiono alla scadenza della stima o se una delle due vie si blocca. Ripeti il confronto dopo esserti spostato per aggiornarlo. Le frecce, gli avvisi di macerie e la meta hanno la precedenza. Se gli effetti della scena occupano lo spazio rimasto, i punti possono diradarsi o mancare. L’[esercitazione a Londra](opengl/prove/percorso-stima.txt) mostra due vie attorno allo stesso punto.

![Le frecce ciano indicano il percorso attivo e i punti avorio mostrano una seconda via verso la stessa meta](grafica/percorso-stima.png)

**Prima di svoltare, controlla il fondo stradale.** Sulla via proposta un **anello ambra** avverte che incontrerai macerie nel tratto verso il prossimo punto o la meta. Un **disco ambra pieno** indica che proprio lì il passo scende a tre quarti. I simboli si aggiornano anche se il crollo avviene dopo il confronto.

![Un anello ambra precede i dischi pieni sulle macerie lungo la deviazione a sinistra. Le frecce ciano continuano sulla destra](grafica/percorso-stima-macerie.png)

**Esamina l’alternativa di un compagno senza prenderne il controllo.** Attiva i percorsi di squadra con **Ctrl + F7** e chiedi un confronto con **Ctrl + Maiusc + 9**. Quando compaiono le stime premi **Ctrl + Maiusc + 8** per tracciare una deviazione sulla strada. Una cornice bianca evidenzia il numero dell’agente nel messaggio. Ogni pressione passa al numero successivo saltando le stime in coda, quelle scadute e le vie bloccate. Dopo l’ultimo risultato premi ancora per nascondere i punti. Funziona anche sul tastierino.

![La cornice bianca attorno a 02 indica la proposta in esame. Le tre stime rimangono visibili](grafica/dossier-esiti-scelta.png)

**Ritrova lo stesso agente sulla strada.** Cerca il numero scuro su un disco avorio alla meta. Il bordo conserva il colore delle frecce dell’agente. Nell’esempio di Londra segui il bordo ciano attorno al numero **1**. Gli altri tre numeri restano bianchi su dischi scuri. L’evidenziazione segue la proposta in esame e si spegne alla fine del confronto.

La meta resta evidenziata anche quando mancano i punti. Se la destinazione è fuori schermo, la cornice nel messaggio identifica l’agente. Scorrere le proposte conserva la scadenza e le assegnazioni ai varchi senza avviare altre ricerche. **Ctrl + Maiusc + 9** ripete il confronto e nasconde la linea tratteggiata. Per chiedere un cambio di strada usa **Ctrl + Maiusc + 1–4** con il numero dell’agente desiderato.

![Il disco avorio con bordo ciano indica la meta 1. Le altre mete conservano il fondo scuro](grafica/percorso-stima-squadra.png)

Sui percorsi lunghi puoi seguire la deviazione anche quando la squadra usa tutti i 64 indicatori. La guida può aggiungere fino a 63 punti sotto le frecce. Nella prova di Londra qui sotto, segui la curva a sinistra dell’agente 1 oltre le macerie. Le frecce sono più ravvicinate solo in questa prova.

![Quattro percorsi con 64 indicatori attivi e una deviazione di 18 punti verso la meta 1](grafica/percorso-stima-densa.png)

**Trova il maggior risparmio di tempo.** Nella guida di squadra, dopo **Ctrl + Maiusc + 9**, premi **Ctrl + Maiusc + 6** sulla fila superiore o sul tastierino. La cornice passa alla proposta valida con il maggior risparmio percentuale. Il confronto include le deviazioni attorno agli ostacoli ed esclude i varchi dove si incontrerebbero più compagni. A parità di risparmio prevale il numero di agente più basso. Se nessuna via idonea fa guadagnare tempo alla precisione mostrata, la cornice e i punti scompaiono. Le stime restano visibili.

Qui il 03 risparmierebbe il 7% aggirando le macerie. Il 02 guadagnerebbe il 4% ma troverebbe un compagno in più al varco. Ripeti **Ctrl + Maiusc + 6** per confrontare i valori aggiornati. Fra due confronti la cornice rimane sullo stesso agente finché la proposta è valida. Per chiedere una nuova ricerca solo per lui premi **Ctrl + Maiusc + 7**.

![La cornice evidenzia il 03 con un risparmio del 7%. Il 02 troverebbe un varco più affollato](grafica/dossier-esiti-vantaggio.png)

**Cerca un varco meno affollato.** Se due agenti puntano alla stessa apertura, puoi separarli anche a costo di far camminare un po’ di più uno dei due. Nella guida di squadra (**Ctrl + F7**) chiedi le stime con **Ctrl + Maiusc + 9**, poi premi **Ctrl + Maiusc + 5** sulla fila numerica o sul tastierino. La cornice e la linea a punti indicano chi eviterebbe più compagni cambiando varco. A parità di compagni evitati prevale la variazione percentuale di tempo più bassa, poi il numero di agente inferiore.

Nell’esempio il 01 e il 02 potrebbero entrambi passare da un varco condiviso a uno libero (**1>0**), camminando il **4%** in più. La cornice sceglie il 01. La deviazione più veloce del 03 aggira un ostacolo e lascia invariata la coda. Per mandare il 01 dall’altra parte premi **Ctrl + Maiusc + 1**. L’ordine cerca di nuovo la via dalla posizione attuale. Prima di deviare anche un altro compagno ricontrolla il traffico.

**Ctrl + Maiusc + 5** seleziona solo una stima. Ripeti il comando per confrontare i conteggi aggiornati. Se nessuna proposta valida riduce l’affollamento, la cornice scompare. Restano invariati ordini, prenotazioni, agente controllato e scadenza delle stime.

![Il 01 e il 02 potrebbero evitare un compagno con il 4% di tempo in più. A parità di condizioni la cornice va al 01](grafica/dossier-esiti-coda.png)

**Separa gli agenti solo se il secondo varco è ancora meno affollato.** Nella guida di squadra incornicia una stima fra due varchi e premi **Ctrl + Maiusc + meno** sulla tastiera o sul tastierino. Il pianificatore cerca di nuovo la via per il solo agente in esame. Può accettare un tragitto più lungo, ma solo se al momento della ricerca ci sono meno compagni diretti alla seconda apertura. Con una stima di aggiramento, una previsione scaduta o nessuna cornice il comando non impartisce ordini.

Nell’esempio **VARCO 1>0** conferma che il 01 ha cambiato percorso. Il tempo di cammino aumenta del **4%**. Il 02 prosegue sulla strada iniziale. La sua stima ora indica **ORA V 0>1** perché cambiando lato tornerebbe dietro al 01. Se il compagno avesse già superato il varco prima del controllo, **CODA 0>0** avrebbe lasciato il 01 sulla strada iniziale. I numeri contano gli altri agenti in avvicinamento al varco. La stima del cammino esclude le attese.

Se chiedi due separazioni nello stesso turno, il secondo controllo tiene conto del nuovo tragitto del primo agente. Così due compagni possono dividersi senza finire entrambi all’altro varco. Durante l’attesa, una nuova stima o una ricerca per velocità lascia in coda la richiesta. Un ordine diretto con **Ctrl + Maiusc + 1–4** per lo stesso agente ha la precedenza.

![Il 01 cambia varco, il 02 vede invertirsi la coda e il 03 conserva la stima di aggiramento](grafica/dossier-esiti-separa.png)

**Quanta strada faresti sulle macerie?** Con una delle due guide attive chiedi una stima con **Ctrl + Maiusc + 9**. Premi **Ctrl + Maiusc + R** per alternare la distanza totale (**U**) e quella sulle macerie (**M**), entrambe in unità di mappa. A sinistra leggi la via attuale, a destra la proposta. Per il 03 **256 > 0 M** in ciano significa che la deviazione eviterebbe tutte le 256 unità sulle macerie. Il rosso segnala un aumento, il bianco la parità.

Le misure partono dal punto iniziale del confronto. Se cambia il terreno, la stima si aggiorna senza spostare la scadenza. Nella vista **M** compare **ORA** anche quando cambia una delle due distanze sulle macerie. **T** continua a confrontare il tempo di cammino sull’intero percorso, escluse le attese ai varchi. Chiudendo la guida si torna a **U**.

![Tre stime con più macerie, la stessa distanza sulle macerie e meno macerie. Il 03 potrebbe evitarne 256 unità](grafica/dossier-esiti-macerie.png)

**Trova il compagno che eviterebbe più macerie.** Premi **Ctrl + Maiusc + M** nella guida di squadra. La guida esclude i varchi più affollati e incornicia la stima valida con la maggiore riduzione di **M**. A parità prevale la percentuale **T** più bassa, poi il numero di agente inferiore. Se trova una proposta, la guida passa alla vista **M**. Se nessuna via soddisfa i criteri, la cornice scompare. Ripeti il comando per confrontare i dati aggiornati. Gli ordini restano invariati.

![La cornice bianca indica il 03, l’unico che percorrerebbe meno strada sulle macerie](grafica/dossier-esiti-filtro.png)

**Cambia strada solo se attraversi meno macerie.** Con una stima valida premi **Ctrl + Maiusc + più**. Con gli stessi modificatori funzionano anche il tasto **=** e il **+** del tastierino. Nella guida di squadra il comando riguarda solo l’agente incorniciato, nella guida singola quello controllato. Il pianificatore ripete la ricerca dalla posizione attuale. Accetta anche una via più lenta se la distanza arrotondata sulle macerie diminuisce e l’affollamento al varco non aumenta.

Qui il 03 vede **MENO DETRITI** e cambia lato. Per il 01 e il 02 **SCARTATA** indica che sulla nuova via la distanza sulle macerie sarebbe uguale o maggiore. Se la deviazione evitasse macerie ma portasse a un varco più affollato, **CODA 0>1** lascerebbe l’agente sulla sua strada. **VIA INVARIATA** indica che la ricerca non ha trovato alternative.

![Il 01 e il 02 mantengono la loro strada. Il 03 passa sul lato sgombro dalle macerie e risparmia il 7% del tempo di cammino](grafica/dossier-esiti-pulito.png)

**Controlla quale ricerca è in attesa.** Accanto a **IN CODA** leggi il tipo di richiesta. Per lo stesso agente prevale quella con priorità maggiore. In ordine decrescente trovi **ALTERNATIVA** (ordine diretto), **MENO CODA** (varco meno affollato), **MENO DETRITI** (meno macerie), **MENO TEMPO** (via più rapida) e **STIMA** (confronto).

![Quattro ricerche in attesa per una stima, una via più rapida, un varco meno affollato e un percorso con meno macerie](grafica/dossier-esiti-richieste.png)

**Ritira una ricerca in attesa.** Premi **Ctrl + Maiusc + Backspace** per annullare le richieste in coda dell’agente controllato nella guida singola o di tutti gli agenti nella guida di squadra. Vale per le stime, le vie più rapide, i percorsi con meno macerie, i varchi meno affollati e la richiesta diretta di un percorso alternativo. Gli agenti continuano a muoversi. Le stime pronte conservano la scadenza e i cambi di percorso già eseguiti restano validi. Se la coda è vuota, il comando non ha effetto.

Il gioco può eseguire due ricerche per turno. Qui il 01 e il 02 hanno già ricevuto le stime quando premi la combinazione. Solo il 03 mostra **RICERCA ANNULLATA**, con una barra bianca che si esaurisce in 32 turni di simulazione.

![Il 01 e il 02 conservano le stime mentre il 03 ritira la ricerca in attesa](grafica/dossier-esiti-annulla.png)

**Cerca una via più rapida solo per l’agente incorniciato.** Nella guida di squadra confronta le vie con **Ctrl + Maiusc + 9**, evidenzia un compagno con **Ctrl + Maiusc + 8** e premi **Ctrl + Maiusc + 7** per chiedere una nuova verifica solo per lui. Funzionano la fila superiore e il tastierino. Mantieni il controllo del tuo agente. Gli altri conservano gli ordini e le loro stime proseguono fino alla scadenza iniziale. Senza cornice o con una stima ormai scaduta o impraticabile il comando non impartisce ordini.

L’agente continua a camminare mentre la richiesta è in coda. La ricerca riparte dalla posizione attuale e verifica di nuovo fondo stradale e affollamento. Il percorso cambia solo se il tempo diminuisce alla precisione mostrata e i compagni diretti alla seconda breccia non superano quelli diretti alla prima. Nell’esempio il 02 risparmierebbe il 4%, ma **CODA 0>1** indica che raggiungerebbe un compagno all’altro varco. Il 02 resta sulla sua strada. Se il compagno libera il varco prima della verifica, lo stesso risparmio può far cambiare percorso. Per controllare tutta la squadra usa **Ctrl + Maiusc + 0**.

![Solo il secondo agente riceve l’avviso di coda. Il primo e il terzo mantengono le stime](grafica/dossier-esiti-mirato.png)

**Il vantaggio può cambiare mentre cammini.** Durante l’anteprima con **Ctrl + Maiusc + 9**, la guida singola e quella di squadra aggiornano **T** se compaiono o spariscono macerie su una delle due vie. **ORA LATO** e **ORA V** segnalano una variazione della percentuale arrotondata o del numero di compagni in coda. Se per aggirare un incendio si passa da un altro varco, la guida ricontrolla entrambe le code anche durante la stima di lato. Nella vista **M** anche il cambiamento di una delle due distanze sulle macerie attiva **ORA**. Quando i valori tornano quelli iniziali ricompare **STIMA**.

Nell’esempio segui l’agente 03 in tre momenti diversi. Le due vie misurano entrambe 1.168 unità. Con le macerie sulla strada attuale la deviazione fa risparmiare il 7%. A strade libere i tempi si equivalgono. Con le macerie solo sulla deviazione servirebbe il 7% in più.

![Tre istanti della stessa anteprima del 03. Il tempo passa da T−7% a T 0% e poi a T+7%, a parità di distanza](grafica/dossier-esiti-fondo.png)

La guida confronta sempre i due tragitti dal punto della richiesta. Ripeti il comando per partire dalla posizione attuale. Il confronto dura al massimo 32 turni e scompare se una via si blocca o se il tuo agente ha già attraversato la breccia attuale. Gli ordini eseguiti o scartati conservano i valori della decisione.

**Cambia strada solo se risparmi tempo.** Dopo un crollo, premi **Ctrl + Maiusc + 0** sulla fila superiore o sul tastierino. Con la guida singola (**Maiusc + F7**) il comando riguarda l’agente controllato. Con la guida di squadra (**Ctrl + F7**) ciascun agente con una deviazione attiva verso un punto confronta il proprio percorso con un’alternativa. La squadra conserva le destinazioni e la selezione attuale.

Un agente cambia lato o varco solo se **T** mostra un risparmio di almeno l’1% dopo l’arrotondamento. **SCARTATA** indica che ha tenuto la strada attuale. La seconda distanza e **T** descrivono l’alternativa scartata. Nell’esempio il 02 evita un cambio inutile e il 03 evita di allungare il tragitto. Il 04 prende il varco più vicino. Se preferisci una deviazione per evitare il tiro nemico, usa **Ctrl + Maiusc + F7** o **Ctrl + Maiusc + 1–4**. Una richiesta manuale in coda ha la precedenza.

![Confronto dei tempi per quattro agenti. Il primo e il quarto cambiano percorso, gli altri mantengono la via attuale](grafica/dossier-esiti-tempo.png)

**Tieni liberi i varchi.** Con **Ctrl + Maiusc + 0**, l’agente conserva la strada attuale se il varco più rapido è già sulla rotta di più compagni. **CODA 0>1** significa che nessun altro deve attraversare il suo varco e un compagno deve ancora passare da quello proposto. Nell’esempio il percorso alternativo del 02 richiederebbe il 4% di tempo in meno a strada libera. Il 02 resta sul proprio lato e lascia la breccia più vicina al primo agente.

A parità di compagni conta il tempo. Se due agenti puntano alla stessa breccia, riprova dopo che il primo è passato. Per usare comunque il passaggio condiviso puoi chiedere un cambio manuale, anche dalla guida di squadra con **Ctrl + Maiusc + 2** per il secondo agente.

![Due varchi distinti. Il primo agente rifiuta il percorso più lento, il secondo evita il passaggio già scelto dal primo](grafica/dossier-esiti-varchi.png)

La traccia temporanea usa i vertici della ricerca già eseguita. Il disegno verifica i tratti contro incendi, detriti solidi e chiusure dei varchi. Non prenota passaggi. Se scegli di cambiare strada, il pianificatore riparte dalla posizione corrente. La prova `./analysis/cattura-percorso.sh --stima` usa due vie attorno al centro dell’esercitazione. Il confronto grafico misura separatamente i pixel dei punti chiari ai fotogrammi 60 e 120 e verifica la loro scomparsa al 180. La prova tattica controlla l’ordine effettivo, l’incendio sulla sola alternativa e la scadenza dopo 32 turni.

La prova [Macerie sulla seconda via](opengl/prove/percorso-stima-macerie.txt) si riproduce con `./analysis/cattura-percorso.sh --stima-macerie`. L’esercitazione aggiunge le macerie dopo la ricerca e le rimuove al fotogramma 100. Il controllo confronta il terreno ai fotogrammi 60 e 120. Se occorre diradare la traccia, ogni punto rimasto controlla anche le curve intermedie fino al punto seguente. La meta resta unica per le due vie. La scena misura un aggravio iniziale del 12%, che sale al 15% con le macerie e torna al 12% a strada libera. Le tre righe del pannello del 03 illustrano invece la prova tattica con due vie di pari lunghezza.

La [prova del confronto di squadra](opengl/prove/percorso-stima-squadra.txt) verifica 16 combinazioni di posti disponibili e tasti della fila superiore o del tastierino. A Londra il fotogramma 60 mostra 35 indicatori attivi e 18 punti della proposta, fra cui un anello ambra e due dischi pieni. I quattro agenti compiono lo stesso numero di passi con e senza anteprima. La prova separata dei messaggi controlla i 54 pixel della cornice attorno al numero 02. La prova stradale verifica il bordo ciano e il contrasto delle 15 celle del numero durante la proposta e dopo la scadenza. Per riprodurre la vista stradale usa `./analysis/cattura-percorso.sh --stima-squadra`. Con `--stima-densa` la prova ravvicina le frecce per riempire tutti i 64 posti. Al fotogramma 60 della ripresa a 1280×720 il gioco disegna prima i 18 punti e poi i 64 indicatori attivi. A 960×540 il totale può variare di una freccia. Restano visibili tutte e quattro le mete. Al fotogramma 120 il gioco invia tutti i 51 indicatori alla GPU in un solo blocco. La selezione per risparmio copre 4.096 combinazioni, comprese le parità. Prove separate verificano la scadenza, il fuoco e un varco che si libera al passaggio di un compagno. La prova del varco meno affollato confronta altre 4.096 combinazioni. Segue il 02 mentre un compagno cambia due volte varco e verifica la cornice, i conteggi e i colori dei tempi alle tre risoluzioni. La prova di separazione controlla entrambi i tasti meno, le 27 distribuzioni di tre compagni su due fondi e un passaggio che si libera durante l’attesa. La prova di annullamento verifica 40 combinazioni di richieste in coda e la conservazione di due stime pronte quando si ritira la terza ricerca.

La [prova delle macerie](opengl/prove/percorso-stima-squadra.txt) misura 4.096 segmenti e verifica 4.096 combinazioni per la scelta dell’agente. Confronta i due lati di un incendio e controlla come le macerie e la coda al varco influiscono sulla decisione quando le condizioni cambiano durante l’attesa. La [prova grafica](opengl/prove/scala-clinica.txt) verifica distanze, colori, cornice, esiti e diciture delle richieste in coda a tre risoluzioni.

La prova della richiesta individuale controlla i quattro posti a Londra. In una prova separata su due brecce, il primo agente conserva la stima mentre il secondo mantiene il percorso se trova un compagno in più al varco alternativo e cambia strada se il passaggio si libera prima della ricerca.

Il confronto con il 9 usa una delle due ricerche disponibili per turno. Con tre ordini attivi la terza stima può quindi arrivare al turno successivo. Il varco proposto resta disponibile agli altri agenti. La guida conserva i vertici dei due percorsi dal punto della richiesta. Aggiornare il tempo sul fondo attuale non richiede una nuova ricerca e non prolunga il confronto. Il cambio manuale ha precedenza sullo zero e lo zero sulla stima. Se manca una seconda via praticabile, il messaggio riporta la sola distanza attuale.

Il conteggio riguarda i compagni della stessa fazione con un ordine valido verso un punto e una breccia ancora da attraversare. Ogni agente conta una volta. Un agente incosciente, un ordine scaduto, una via bloccata dal fuoco o da detriti solidi e un attraversamento già concluso liberano il posto. La seconda ricerca del turno tiene conto del percorso appena scelto dal primo agente. Nell’anteprima il conteggio viene aggiornato senza ripetere la ricerca. Nell’esito di un ordine di cambio resta quello del momento della decisione. Le attese effettive dipendono anche dagli altri passanti. Il normale ordine di movimento continua a permettere il passaggio condiviso quando resta aperta una sola breccia.

La distanza somma i segmenti che restano da percorrere sul piano della mappa e arrotonda il totale all’unità più vicina. Sono esclusi i pesi usati dal pianificatore per valutare macerie e affollamento. Quando manca una seconda via praticabile, **VIA INVARIATA** riporta una sola distanza. L’indicazione in coda può durare meno di un fotogramma se la ricerca avviene subito.

Per stimare il tempo, la guida misura la parte di ogni segmento sulle macerie e aggiunge un terzo di quella distanza al totale. Attraversare 256 unità a tre quarti del passo richiede lo stesso tempo di circa 341 unità su strada libera. Il confronto usa le misure prima dell’arrotondamento. Per gli ordini manuali e per quelli con lo zero la guida conserva la stima anche se il terreno cambia. La scorciatoia con lo zero chiede un solo confronto per agente. Per ripeterlo rilascia lo zero e premilo di nuovo con i modificatori. Le ricerche condividono il limite di due per turno. Un’alternativa scartata conserva la posizione nella coda al varco, la scadenza del percorso e la prossima tappa. La stima tiene conto della superficie, mentre un ingorgo al varco può allungare il tempo reale. In gioco conta il terreno sotto i piedi all’inizio di ogni passo, quindi ai margini di una cella il tempo può variare.

La prova `./analysis/verifica-tattica.sh` confronta 4.096 segmenti con un calcolo indipendente delle intersezioni. Include diagonali, vertici, confini e inversioni di direzione. La verifica `./analysis/verifica-clinica.sh all` legge i tempi e gli esiti di scarto dal pannello e confronta le due serie di quattro righe e il confronto tra i due varchi a tre risoluzioni. La prova tattica verifica nove combinazioni e due richieste nello stesso turno per la scelta automatica. Per una singola anteprima prova le 27 combinazioni di tre compagni tra nessun ordine, prima breccia e seconda breccia, sia a strada libera sia con le macerie. Gli esempi combinano i casi misurati sul fuoco e sulle due brecce. Nella prova di Londra `GL squad preview mask=f mismatches=0` conferma che la stima raggiunge i quattro posti. Il controllo `GL squad speed mask=f manual=f mismatches=0` conferma che il comando collettivo raggiunge tutti i posti e che i comandi individuali possono ancora sostituirlo prima della ricerca.

Nella vista singola compare soltanto il messaggio dell’agente controllato. In quella di squadra i messaggi sono ordinati per posto. Se l’ordine scade, cambia la meta o la strada diventa pericolosa, il vecchio esito scompare. Spegnere la guida nasconde gli esiti e lascia l’ordine in corso. L’immagine riunisce quattro stati simulati con distanze e stime misurate nelle due prove dello schema. Per rigenerarla usa `./analysis/cattura-dossier.sh`.

## Cambiare strada dopo un crollo

**Supera un crollo.** Con `--ambiente`, indica un punto sicuro oltre una lastra caduta o un oggetto pesante che si è fermato in strada. Un agente a piedi può imboccare una via laterale anche senza incendi o brecce. Se un secondo oggetto cade più avanti sul percorso, la guida nasconde la traccia bloccata e l’agente può cambiare strada prima di raggiungere l’ostacolo. La meta resta la stessa.

![Due percorsi registrati da A a B. Il primo aggira una lastra. Il secondo evita anche un oggetto pesante caduto sulla prima deviazione.](grafica/deviazione-detriti.svg)

Le macerie sparse rallentano il passo. Solo un ostacolo solido sul tragitto può attivare questa deviazione. Funziona anche a guida spenta e condivide il limite di due ricerche per turno. Vale lo stesso intervallo di 160–3.072 unità. Se la meta è ostruita, indica un punto libero nelle vicinanze.

La lastra ostruisce il passaggio dal momento dell’impatto fino alla scadenza del gruppo di detriti, 420 turni dalla sua creazione. Un arredo pesante diventa solido quando si ferma su una cella percorribile. La simulazione lo rimuove 300 turni dopo il lancio. La ricerca controlla anche la quota. Un frammento in volo o un impatto lontano dalla linea diretta non bastano a far partire una deviazione.

Per gli ordini in corso il controllo segue ogni tratto ancora da percorrere. Un ostacolo appena caduto ha precedenza su una richiesta di cambio di lato. Se la ricerca fallisce, il movimento torna al sistema originale. Un nuovo impatto sulla linea diretta può anticipare il tentativo successivo, mentre lo stesso ostacolo rispetta l’attesa di 18 turni.

La [prova dei detriti solidi](opengl/prove/deviazione-detriti.txt) registra i due percorsi dello schema. Sulla mappa isolata sono serviti 50 passi per ciascuno. A Londra la prova usa ostacoli temporanei e agenti simulati. In otto direzioni il pianificatore ha trovato una via attorno alla lastra e poi una seconda via dopo il blocco della svolta. Esegui `./analysis/verifica-tattica.sh` e `SWFX_VGA_TEST=1 ./analysis/verifica-gl.sh 960x540 ambiente`.

Nello schema A è a (3712, 4224) e B a (4736, 4224). La lastra si trova a (4224, 4224). Il secondo ingombro compare a (4288, 4416) prima che l’agente inizi a camminare. Il percorso aggiornato passa a Z 4032. I due tragitti sono stati percorsi separatamente a parità di punto di partenza. La prova londinese controlla separatamente il cambio di lato manuale prima della seconda caduta e il ricalcolo automatico dopo la caduta. Ripristina gli ostacoli prima della simulazione degli incendi. Nel registro, `GL debris flanks` conta i cambi di lato e `GL debris detours` conta le deviazioni automatiche.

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

## Civili in pericolo

Prima di aprire un varco con una raffica, guarda dove possono ripararsi i passanti. Un tratto di muro rimasto in piedi può offrire riparo. Una fessura attraversabile dai proiettili può togliere quella protezione anche se è troppo stretta per un pedone. La fuga si attiva automaticamente in singolo con `--ambiente`, anche quando il monitor incendi è spento. Non richiede nuovi comandi e non cambia il formato dei salvataggi.

![Civili in fuga in strada](grafica/evacuazione-civili.png)

### Che cosa fa scattare la fuga

| Pericolo | Che cosa controlla il gioco |
| --- | --- |
| Colpo di Uzi, minigun o fucile di precisione | Il punto più vicino del primo tratto della traiettoria deve essere visibile, a meno di 224 unità di mappa in orizzontale e con uno scarto di quota di al massimo 192 unità. |
| Incendio stradale | Conta il centro della cella in fiamme visibile più vicina, a meno di 416 unità. Il fumo residuo da solo non provoca la fuga. |
| Crollo, impatto di detriti o esplosione di un veicolo surriscaldato | Ogni evento conserva il suo raggio di azione. Una parete interposta può schermare i passanti. |
| Altro civile in fuga | Quattro turni dopo una reazione diretta, chi sta ancora correndo può avvertire una sola volta fino a due passanti che lo vedono e possono reagire, a meno di 384 unità. Hanno la precedenza i compagni del gruppo. Per il solidale i feriti vengono prima dei compagni illesi. A parità di priorità viene avvisato chi è più vicino. |
| Morte di un compagno | Un passante che assiste da vicino alla morte di un membro del proprio gruppo può ricordarne il luogo e fuggire. Questa fuga non allerta altri passanti. Perdere di vista il compagno o vederlo privo di sensi non basta. |

Il gioco conserva fino a 16 traiettorie tra due aggiornamenti dei civili, anche per tiri fuori campo. Il controllo si ferma al primo contatto ed esclude rimbalzi e schegge. Se un passante vede sia un focolaio vicino sia un colpo di passaggio, dà la precedenza al focolaio. I testimoni si orientano rispetto al pericolo segnalato da chi fugge e non rilanciano l’allarme. Prima di una nuova reazione dello stesso civile devono passare almeno 80 turni dall’inizio della precedente.

### Come viene scelta la direzione

Il civile valuta fino a otto direzioni a distanze di 384, 192 e 96 unità. Esclude i tratti impraticabili, penalizza le macerie e dà più valore ai ripari. Tra le vie che allontanano dal pericolo preferisce quelle senza rischio d’incendio previsto, se dispone della previsione. Se è già nella cella in fiamme, può uscirne anche tornando indietro come ultima risorsa.

La direzione viene riesaminata ogni otto turni o dopo un passo bloccato, finché dura la fuga e per un massimo di 50 turni. Il motore gestisce le animazioni e la durata della corsa. Il temperamento può modificare il singolo passo. La scelta è locale e non garantisce una via d’uscita da un cortile chiuso. Se manca una direzione praticabile al primo controllo, la nuova reazione non parte.

### Memoria del pericolo e temperamento

Ogni passante ricorda fino a due zone di pericolo. Una raffica nello stesso punto rinnova il ricordo senza occupare il secondo posto. La [memoria del pericolo](opengl/civilian_memory.inc) influisce sui passi che riavvicinano il civile alla minaccia, sia in fuga sia quando riprende a passeggiare. Per esempio, un civile può aggirare un incrocio anche quando il fuoco si è già spento. Col tempo l’area che cerca di evitare si restringe. Se resta un solo passaggio praticabile, il ricordo da solo non lo chiude.

Due segnalazioni entro 192 unità aggiornano lo stesso ricordo. La zona da evitare ha un raggio iniziale di 1.024 unità che si riduce fino a zero. Quando il passante riprende a passeggiare, controlla il tratto di 192 unità davanti a sé. Se si sta avvicinando alla zona ricordata, valuta svolte di 45° e 90° in entrambe le direzioni, tenendo conto di ostacoli, macerie e incendi previsti. Se non trova una deviazione migliore, conserva il passo originale.

Il temperamento resta stabile durante la missione. La durata del ricordo si conta dall’ultima percezione del pericolo in quella zona. Anche negli 80 turni che separano due reazioni, il passante può ricordare una nuova minaccia senza ricominciare la fuga.

| Temperamento | Durata in turni | Effetto sulla fuga |
| --- | ---: | --- |
| Prudente | 224 | Dà più valore a un angolo che lo nasconda alla vista della minaccia. |
| Impulsivo | 112 | Privilegia la distanza guadagnata dal pericolo. |
| Esitante | 160 | Può fermarsi per i primi tre turni se vede un altro civile scappare o se un colpo passa nelle vicinanze. Riparte subito se il pericolo è imminente. Non esita in mezzo alle fiamme. |
| Solidale | 192 | Tra i passanti da allertare preferisce chi ha perso salute. Può adeguare il passo a uno dei feriti avvisati. |

La pausa dell’esitante si applica ai testimoni e a chi vede passare un colpo ad almeno 128 unità di distanza. Un impatto, un incendio vicino o un colpo più ravvicinato la interrompono. Il [civile solidale](opengl/civilian_aid.inc) può rallentare al 75% del passo nei primi 24 turni della propria fuga, quando si trova ad almeno 416 unità dalla minaccia e il ferito lo segue a più di 96 e meno di 384 unità di distanza, con una differenza di direzione di al massimo 45°. Riprende il passo normale se perde di vista il compagno o se si avvicina al fuoco. Il ferito continua a muoversi con le proprie forze, senza ricevere cure o essere trasportato.

### Gruppi spontanei e ricongiungimento

Due o tre passanti liberi di muoversi possono formare un gruppo se continuano a camminare vicini in direzioni compatibili e restano in vista per più controlli consecutivi. Incrociarsi per un istante non basta. Il legame riguarda il modo in cui si muovono e si avvertono a vicenda. La fazione di ciascuno e il controllo del giocatore restano invariati.

I compagni cercano di mantenere il contatto, ma durante la fuga ha la precedenza la sicurezza individuale. Quando tornano a camminare, possono riavvicinarsi. Se un muro nasconde il compagno, il passante può cercarlo per breve tempo dove lo ha visto l’ultima volta. Il passante ignora gli spostamenti del compagno dietro il muro. Evita le deviazioni che lo avvicinerebbero a un pericolo ricordato o lo porterebbero fra le macerie, nelle fiamme o su un tratto a rischio d’incendio.

Il [controllo dei gruppi](opengl/civilian_groups.inc) confronta gli spostamenti ogni quattro turni. Per formare una coppia servono tre intervalli consecutivi con passi di 24–256 unità, distanza entro 320 e direzioni che differiscono al massimo di 45°. Chi si aggiunge alla coppia deve vedere entrambi i membri ed essere vicino a tutti e due.

| Situazione | Comportamento |
| --- | --- |
| Un compagno esce dalla visuale o dista più di 384 unità | Inizia la separazione. Chi lo seguiva può dirigersi per 24 turni verso il punto dell’ultimo avvistamento. |
| Chi è davanti si sta allontanando e vede il compagno | Se il compagno può riavvicinarsi in sicurezza, chi è davanti può rallentare al 75% del passo per i primi 24 turni di separazione. |
| Entrambi sono in vista entro 240 unità e hanno smesso di fuggire | Il gruppo riprende il cammino normale. Il [controllo del percorso](opengl/civilian_meet.inc) valuta otto direzioni senza imporre una destinazione al motore. |
| Passano 96 turni senza vedersi oppure 144 turni di separazione | Il legame si scioglie. Chi resta solo attende 48 turni prima di cercare altri compagni. |
| Un civile vede [morire un compagno](opengl/civilian_loss.inc) entro 640 unità su un tratto alla stessa quota | Ricorda il luogo e può fuggire. La reazione avviene una sola volta e non si propaga. Chi perde i sensi o viene persuaso non viene considerato morto. |

La persuasione e gli ordini di missione hanno la precedenza sul gruppo. I legami si azzerano al riavvio della missione e non vengono scritti nei salvataggi.

![La coppia prima del colpo, dopo la separazione e durante il ricongiungimento](grafica/gruppi-civili.png)

Nel [filmato della missione 3](grafica/gruppi-civili.mp4) segui il verde e il beige. I passanti 215 e 220 formano una coppia al turno 48. Al turno 136 il testimone 111 è con loro. Al turno 152 solo il 220 percepisce un colpo simulato. Quattro turni dopo avvisa entrambi i compagni. Tra i turni 220 e 236 le distanze fra 215 e 220 misurano 390, 343, 306, 280 e 156 unità. Il 111 rimane lontano. Puoi ripetere la prova a tre risoluzioni con [`./analysis/cattura-gruppi.sh`](cattura-gruppi.sh) e confrontare il [registro dei gruppi](opengl/prove/gruppi-civili.txt). Lo script usa gli stessi fotogrammi temporanei di `cattura-civili.sh`. Esegui i due script uno alla volta. La perdita di un compagno viene simulata solo nelle prove isolate.

### Ordini e obiettivi di missione

Il controllo riguarda i comuni passanti a terra. Esclude fra gli altri i persuasi, chi ha perso i sensi, chi è in un veicolo e chi segue comandi di missione. Il motore usa anche una passeggiata a tempo (`PerSt_WANDER` con `PCmd_WAND_TIME`) per il normale traffico pedonale. Si può interrompere senza riscrivere la coda dei comandi. Restano esclusi i passanti con un perimetro imposto da `Within` o in attesa di una condizione di missione. All’avvio il gioco esclude dalle reazioni le persone e i gruppi identificati nelle condizioni di successo e di fallimento della missione, anche nascoste. Controlla anche gli obiettivi di livello richiamati dai comandi `WAIT_OBJV`, `WAND_OBJV` e `UNTIL_OBJV`. Le fughe già avviate dal gioco originale restano sotto il suo controllo. La simulazione aggiuntiva è esclusa dalle partite in rete e dai replay.

Dopo la compilazione esegui [`./analysis/verifica-civili.sh`](verifica-civili.sh) dalla radice del progetto per la prova su mappa isolata. Con [`./analysis/cattura-civili.sh`](cattura-civili.sh) puoi ripetere le tre prove della missione 3. Sotto la pioggia il passante vicino all’auto reagisce all’impatto. Sull’asciutto la prova aggiunge un focolaio in un’altra strada. Due persone si allontanano al turno 64, un terzo passante le vede al turno 68 e resta fermo per tre turni. Lo script confronta la posizione iniziale e la prima posizione ad almeno 64 unità di distanza per ognuno dei tre. Non sposta i passanti per preparare la scena.

![Senza segnalazione e con il ricordo di un colpo ravvicinato, turno 152](grafica/memoria-civili.png)

La terza prova ripete la seconda aggiungendo al turno 127 la percezione di un colpo vicino al passante 286, senza infliggere danni. Questi ricorda sia l’area dell’auto sia quella del colpo. Al turno 135 le coordinate delle due prove coincidono. Al turno 136 il passante devia di 45° solo nella terza prova. Al turno 152 cammina di nuovo nella stessa direzione, su un tratto di strada diverso. Il confronto usa la stessa inquadratura. La prova di accompagnamento del ferito si svolge separatamente sulla mappa isolata.

Consulta il [registro dell’evacuazione](opengl/prove/evacuazione-civili.txt) e le regole per [le minacce](opengl/civilians.inc), [la direzione di fuga](opengl/civilian_escape.inc) e [gli obiettivi di missione](opengl/civilian_objectives.inc).

## Incendi e passaggi a terra

Un muro può proteggere un percorso di ritirata. Se la cella accanto prende fuoco, considera anche l’effetto di una breccia prima di sfondare. Al dodicesimo turno del focolaio, il gioco controlla le quattro direzioni cardinali a partire da quella del vento. Il fuoco può raggiungere due celle vicine, una con la pioggia, fino a due generazioni. Un ostacolo lascia disponibile il tentativo per la direzione successiva. Una breccia aperta dopo quel turno non riattiva il focolaio.

Per ogni coppia di celle il controllo segue la linea tra i centri e usa la quota del terreno al confine. Verifica le pareti con la stessa geometria dei percorsi A*. Una barriera attraversabile o un’apertura già libera a livello stradale lascia passare una scintilla, a meno che intervenga un secondo muro. Il margine per le spalle serve soltanto agli agenti. Restano validi i vincoli sulla superficie stradale e sul dislivello. Questo modello riguarda il contagio tra celle. Incendi interni, danni diretti e detriti incandescenti possono accendere focolai indipendenti.

![Fiamme e fumo nella prova guidata su una strada di Londra](grafica/vga-incendio-strada.png)

Da `analysis` esegui `./verifica-macerie.sh` per simulare una parete con un impianto carico dall’altro lato e verificare la propagazione prima e dopo il distacco del pannello. Con `SWFX_VGA_TEST=1 SWFX_VGA_CAPTURE=1 ./verifica-gl.sh 960x540 ambiente` puoi controllare le coppie di celle in entrambe le direzioni sulla mappa di Londra. La scena guidata mostra un incendio all’aperto. Il fotogramma 120 è in `work/gl/960x540/vga-sprite.bmp`. [Prove registrate](opengl/prove/incendi.txt).

### Prevedere la propagazione sulla strada

**Controlla la strada prima di muoverti.** In una missione in singolo con `--ambiente`, premi **Ctrl + Maiusc + F** per attivare **FUOCO**. Premi di nuovo per passare a **URGENZE**, che nasconde solo i dischi degli incendi con più di 12 turni residui. Alla terza pressione il monitor si spegne. La scelta si azzera a ogni missione e non entra nei salvataggi. Il monitor è disattivato in rete e nei replay.

**12T** indica i prossimi 12 turni di simulazione. A guide spente la riga sotto i monitor mostra la legenda dei segni sulla strada.

| Segno | Come leggerlo |
| --- | --- |
| **FIAMMA** · Bordo corallo | Il numero nel disco indica quanti turni mancano allo spegnimento. |
| **RISCHIO** · Targhetta ambra con angoli smussati | Il numero indica tra quanti turni la cella potrebbe prendere fuoco. Due barre chiare ai lati segnalano un impianto carico che potrebbe esplodere. |
| **SPENTO** · Spunta turchese | Per 12 turni dopo lo spegnimento la spunta indica il tratto anche se resta del fumo. Un trattino ambra in basso segnala che le macerie rallentano ancora il passo. Gli ostacoli solidi possono ancora bloccare il passaggio. |

![Previsione degli incendi stradali a Londra con conti alla rovescia e segni sui focolai appena spenti](grafica/vga-previsione-incendi.png)

Leggi ogni riga da sinistra a destra. Al turno 14 le due celle con impianti carichi potrebbero incendiarsi dopo sei turni. Al 60 bruciano sette celle. Al 90 **URGENZE** mostra solo il focolaio a cui restano dieci turni. La riga in basso segue la stessa strada ai turni 100, 116 e 124. La prima spunta compare nel fumo. Gli ultimi quattro focolai si spengono insieme e su due delle quattro celle restano macerie.

**Confronta le vie prima di cambiare ordine.** Premi **Maiusc + F7** per l’agente controllato o **Ctrl + F7** per la squadra. Premi **Ctrl + Maiusc + 9** per chiedere le stime. **ORDINI** controlla il percorso residuo dalla posizione di ciascun agente. **STIME** controlla ogni alternativa valida dal punto di partenza della stima, anche senza cornice bianca. La cifra identifica un agente il cui percorso attraversa una cella a rischio. Il trattino indica che per quel posto non ci sono avvisi.

![Quattro esempi del monitor incendi con la legenda o gli avvisi distinti per ordini e stime](grafica/dossier-esiti-fuoco.png)

Sono quattro esempi distinti della stessa riga. Nel terzo, `ORDINI -2-4` segnala i percorsi attuali degli agenti 2 e 4, mentre `STIME 1-3-` segnala le alternative di 1 e 3. Nella guida di squadra premi **Ctrl + Maiusc + 8** per esaminare le alternative disponibili una alla volta. Il monitor verifica dove passano i percorsi senza stimare quando gli agenti arriveranno sul posto. Gli ordini di movimento e le prenotazioni ai varchi restano invariati.

La previsione segue gli incendi stradali già in corso. Tiene conto di raffiche, meteo, dislivelli, muri, aperture previste delle brecce e limite di 32 focolai simultanei. Nuove esplosioni o incendi provenienti dagli edifici possono cambiare la situazione.

La [previsione](opengl/street_forecast.inc) segue l’ordine in cui il gioco esamina le celle a ogni turno. Tiene conto dell’età di ciascun focolaio, della scadenza delle tracce che impediscono una nuova accensione e dei posti che si liberano quando un incendio si spegne. Se due focolai possono raggiungere la stessa cella, la prima accensione prevista ha precedenza. Per ogni tentativo conta la direzione del vento al turno della propagazione.

Dalla cartella principale esegui `./analysis/cattura-previsione-incendi.sh` per riprodurre la [prova a Londra](opengl/prove/previsione-incendi.txt) con la palette VGA. Il monitor funziona anche senza `--vga`. La [verifica grafica](opengl/prove/scala-clinica.txt) controlla la legenda e i numeri degli agenti per ordini attivi e stime.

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
