# Balistica e coperture

Dalla cartella principale avvia `./avvia-gl.sh --vga --ambiente 1280x720`. In partita singola usa un agente della squadra con Uzi, minigun o fucile a lunga gittata. Punta oltre la copertura per lasciare al colpo spazio di corsa. Confronta una raffica concentrata con una distribuita lungo la facciata. Il punto già perforato lascia passare il tiro successivo con una perdita minima.

| Superficie | Risposta |
| --- | --- |
| Vetro e neon | Cedono presto e proiettano schegge in avanti |
| Cemento | Le lesioni si accumulano nello stesso punto, con deviazioni agli angoli più radenti |
| Metallo e cancelli identificati | Maggiore resistenza e rimbalzi più energici |
| Pannelli elettronici | Resistenza intermedia e scintille |
| Veicoli | Quattro settori solidali alla rotazione del mezzo. L'usura aumenta il danno dei colpi successivi nello stesso settore |

La carica perforante aumenta l'energia disponibile. La frammentante produce schegge verso il lato d'ingresso e rinuncia al rimbalzo. L'amplificatore dell'[Officina](OFFICINA.md) aggiunge energia prima del calcolo della distanza. Le armi a energia conservano la gestione precedente.

## Simulazione e limiti

Il motore originale decide la prima collisione. La mod usa la direzione del vettore e cerca il materiale sulla geometria dell'edificio nella mappa. In assenza di una faccia identificabile assume cemento. Le aperture sono locali al vettore e alla quota, con raggio di 48 unità di mappa. La simulazione conserva le ultime 2048 zone create nella missione. Il registro grafico conserva separatamente 96 segni di proiettile. Su facciate compatibili la rottura attiva il distacco di un pannello.

Ogni colpo può generare una sola prosecuzione per perforazione o rimbalzo e fino a due schegge con collisione. La seconda superficie può indebolirsi. La corsa termina lì anche se è già aperta. Le schegge decorative aggiuntive sono solo visive. Le nuove traiettorie usano il controllo nativo e possono danneggiare anche altri personaggi sulla linea di tiro. La perdita di energia si applica al lavoro sulla copertura e ai danni secondari. I colpi diretti contro persone seguono le regole originali e dell'Officina.

Due perforazioni basse possono aprire [un varco attraversabile dai pedoni](VARCHI.md) che permette anche il tiro di risposta dei difensori. Le auto accumulano danno per settore e arrestano il proiettile. La mod esclude rete e replay. Le lesioni locali si azzerano con la missione e non vengono scritte nel salvataggio.

## Verifiche

Da `analysis` eseguire `./compila-gl.sh`, `./verifica-spari.sh`, `./verifica-macerie.sh` e `./cattura-coperture.sh`. L'ultimo comando interroga i vettori della prima missione in modalità nascosta, poi registra una [dimostrazione rallentata degli effetti](grafica/coperture.mp4) con traiettorie di prova. Il [resoconto](opengl/prove/coperture.txt) riporta i controlli sulla palette prima della compressione video.

Nella prova sulla prima missione il motore ha restituito 32 collisioni sui vettori selezionati. Tutte sono state associate a un oggetto. In 31 casi la seconda interrogazione è avanzata oltre il contatto. Il test conta come prosecuzione solo un avanzamento superiore a quattro unità che non restituisca lo stesso vettore. Sul vettore 112 il motore restituisce ancora la stessa parete alla partenza, anche riprovando con distacchi di 8 e 16 unità. Qui il tiro si arresta per evitare di saltare eventuali ostacoli vicini. La prova non danneggia personaggi e non misura il bilanciamento di una partita completa.
