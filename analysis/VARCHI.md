# Varchi e reazioni dei difensori

Avvia una partita singola dalla cartella principale con `./avvia-gl.sh --vga --ambiente 1280x720`.

## Aprire un passaggio

1. Scegli Uzi, minigun o fucile a lunga gittata. Nell'[Officina](OFFICINA.md) puoi scegliere la carica perforante.
2. Mira alla parte bassa di una parete abbastanza lunga. Insisti finché il primo punto cede. Sposta il tiro lateralmente di circa mezzo agente e perfora il punto vicino.
3. Attendi che il pannello ceda. Guida l'agente al centro del varco con un ordine ravvicinato sull'altro lato. Un tiro troppo alto lascia soltanto un foro balistico.

Il sistema confronta due perforazioni sullo stesso vettore a distanza laterale fra 54 e 144 unità. La differenza di quota massima è 85 unità. Il bordo inferiore deve trovarsi vicino al suolo. La larghezza utile dipende dai punti colpiti e dalla distanza dagli estremi della parete. Un agente ha normalmente raggio 80, uno zelota 100. Il passaggio richiede anche quattro unità di margine per lato.

Il vetro si libera dopo tre turni di simulazione, il metallo dopo otto e gli altri materiali dopo cinque. La camera può spostarsi durante il cedimento. La simulazione conserva fino a 128 aperture per missione. Il bordo animato sulle facciate compatibili dipende dal registro grafico dei segni, che può rinnovarsi prima della fine della missione.

## Come reagiscono i difensori

I combattenti ostili armati sul lato esposto entro 395 unità controllano i fianchi rimasti in piedi. Per sei turni arretrano e sospendono il tiro balistico. Poi cercano di spostarsi sul fianco più vicino. Se trovano macerie, un personaggio, un vincolo di movimento o un incendio, il percorso può interrompersi. Dopo la manovra tornano agli ordini originali. Una breve pausa impedisce che una raffica li blocchi in una reazione continua.

Il tiro di risposta richiede un bersaglio della squadra già selezionato dall'IA, entro gittata. Due verifiche della traiettoria controllano prima il varco e poi il bersaglio. Un altro ostacolo impedisce alla mod di richiedere il tiro. I colpi ordinari restano soggetti alle normali regole di danno e possono colpire chi si interpone.

## Limiti e verifiche

Il varco modifica le collisioni locali dei pedoni e la balistica. La [navigazione tattica](NAVIGAZIONE.md) può deviare i percorsi attraverso il varco. Sugli itinerari oltre la sua portata il gioco può ancora aggirare il muro. Terreni vietati, cancelli, porte intelligenti, veicoli e passaggi su quote differenti mantengono le regole originali. La mod non assegna nuovi bersagli e non sostituisce la percezione generale dell'IA. Rete e replay sono esclusi.

Da `analysis` usa `./compila-gl.sh`, poi `./verifica-tattica.sh`, `./verifica-spari.sh`, `./verifica-macerie.sh` e `./cattura-tattica.sh`.

Il test isolato compila la scansione degli ostacoli del gioco con una primitiva d'intersezione per pareti orizzontali e simula i risultati dei raggi di tiro. Verifica anche due muri nella stessa cella, l'ingresso e il ritorno, le tregue, i personaggi persuasi e la presenza di un terzo personaggio sulla linea di tiro.

[Prova video rallentata](grafica/tattica.mp4) · [Registro VGA](opengl/prove/tattica.txt) · [Balistica](COPERTURE.md)

La sequenza è una dimostrazione guidata in modalità nascosta. Due agenti della squadra eseguono il movimento di ritirata su strada usando il sistema di collisioni del gioco. Il filmato permette di osservare reazione, passi laterali, frammenti di vetro e polvere. La verifica delle decisioni dell'IA avviene separatamente.

Nella prova nascosta di Londra il programma prepara due punti perforati su ciascuno di 12 vettori reali, uno alla volta. Verifica la collisione su una copia dell'agente prima e dopo l'apertura. La scansione ha restituito nove passaggi liberi e tre ulteriori ostacoli distinti dal muro aperto. Il controllo geometrico del fianco è riuscito su tutti i dodici vettori. Questa prova non simula la scelta di un itinerario lungo da parte dell'IA.
