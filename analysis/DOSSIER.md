# Dossier · Squadra e traguardi
[Officina, accessori e manutenzione](OFFICINA.md)

[Innesti modulari, recupero e diagnostica](INNESTI.md)


[Anteprima con catture di prova](grafica/dossier.html) · [Notifica animata](grafica/dossier-notifica.mp4) · [Risultati di verifica](opengl/prove/dossier.txt)

Dalla radice del progetto avvia `./avvia-gl.sh --vga --ambiente 1280x720`. L'opzione ambiente attiva le conseguenze fisiche necessarie per la categoria Metropoli. In partita singola premi **Maiusc + F9** alla base o durante una missione. Il Dossier sospende il ciclo del gioco. **Tab** passa alla pagina successiva, **Maiusc + Tab** alla precedente e **Esc** chiude. Da Traguardi puoi così raggiungere Officina con un solo comando. Rete e registrazione o riproduzione di pacchetti sono escluse.

**Puntamento e conferme.** Fai clic sinistro sulla scheda da aprire. Se è già attiva, il preventivo rimane disponibile. Il passaggio a un’altra scheda annulla le conferme in attesa, conservando le bozze di Squadra. Durante la modifica del nome in codice, prima conferma con Invio o annulla con Esc. Le bande nere, gli intervalli fra i pulsanti e lo scorrimento solo orizzontale non cambiano la selezione.

## Selezione e diagnosi rapida

![Selettore con trauma e convalescenza per il primo agente](grafica/dossier-agenti.png)

Nelle quattro schede personali fai clic sinistro sul numero del posto, oppure usa ← e →. I pulsanti **01–04** rimangono nella stessa posizione. Il bordo chiaro indica il posto attivo. Un casco nel colore della divisa lascia il posto a una croce per un trauma locale, a una clessidra per la convalescenza o a entrambi i simboli. Un posto vuoto mostra un trattino. Puoi selezionarlo per preparare una bozza.

Con il clic destro sul numero di un agente apri la diagnosi in Innesti anche da Officina o dal laboratorio. Il gioco seleziona il trauma di grado più alto. A parità segue l’ordine gambe, braccia, torace, neurale e pelle. Senza traumi seleziona il torace. Il clic destro su un posto vuoto è ignorato. Con **G** continui la visita dei traumi della squadra. Per tornare ai moduli premi **L**.

Il clic sinistro sul numero già attivo mantiene il preventivo. Il passaggio a un altro agente e la diagnosi rapida annullano il preventivo e mantengono bozze e cronologia. Per cambiare agente durante la modifica del nome devi prima confermare o annullare il testo. In missione la selezione del Dossier lascia il controllo sul campo invariato.

## Traguardi

Le undici categorie contengono otto medaglie ciascuna. Q ed E, Pagina su e Pagina giù o la rotellina scorrono le categorie. Seleziona un riquadro con le frecce o il mouse. Fino alla conquista vedi solo numero e lucchetto. Dopo lo sblocco compaiono icona, titolo, condizione e data locale. La notifica dura 3,2 secondi. Se più condizioni scattano insieme le notifiche si accodano.

**Avvisi in coda.** Se più medaglie si sbloccano durante uno scontro, apri Traguardi e premi **D** per chiudere insieme l’avviso visibile e quelli in attesa. Il contatore in basso indica quanti ne restano. In missione gli indicatori di ricarica, raffreddamento e inceppamento restano visibili sotto la notifica. Quando la coda si svuota tornano in alto. Il numero in **T** indica quanti passi di simulazione mancano prima di poter sparare, compresa l’eventuale ricarica in coda. La barra segue la fase in corso. Le medaglie restano consultabili con **N** e gli sblocchi successivi generano nuovi avvisi.

**Medaglie della sessione.** In Traguardi una **N** gialla identifica gli sblocchi ottenuti da quando hai avviato il gioco. Il contatore in basso li include anche dopo la scomparsa delle notifiche. Premi **N** per scorrerli a ritroso in ordine di notifica, tornando al più recente dopo il primo. Se parti da una medaglia di una sessione precedente o da un riquadro riservato, inizi dal più recente. Al riavvio il contatore riparte da zero e le medaglie restano nel profilo.

**Cronologia degli sblocchi.** In Traguardi premi **U** per ritrovare l’ultima medaglia dopo una notifica. **J** torna alla precedente e **K** passa alla successiva, anche tra categorie diverse. Da un riquadro riservato entrambi partono dall’ultimo sblocco. La voce SBLOCCO indica la posizione tra le medaglie ottenute, dalla più vecchia alla più recente. A parità di secondo vale il numero della medaglia. La navigazione si ferma agli estremi e usa le date già registrate nel profilo locale.

La verifica usa lo stato corrente ogni otto fotogrammi e gli eventi di salvataggio o acquisto. Può riconoscere subito dotazioni, missioni completate e tecnologie iniziali o presenti in un vecchio salvataggio. La data indica la prima rilevazione. I contatori di combattimento e persuasione si riferiscono alla singola missione. Gli eventi urbani descrivono ciò che avviene sulla mappa, anche per effetto di una reazione a catena. Il gioco non ricostruisce eventi passati privi di contatori. Ogni ID è registrato una volta per profilo locale.

Le medaglie sono composte a 32 × 32 pixel con cornice, motivo di categoria, simbolo individuale e riflesso mobile. La pagina usa un reticolo 640 × 360 ingrandito a passi interi, font 5 × 7 e gli stessi 256 colori del renderer VGA. Il ritratto di squadra è separato dalle medaglie e mostra i contatti neurali.

## Squadra

| Comando | Funzione |
|---|---|
| ← → e 1, 2, 3 | Seleziona uno dei quattro posti della squadra e una delle sue tre configurazioni |
| Clic sinistro su un profilo | Seleziona la sua bozza senza perdere le altre |
| L | Ripristina il piano salvato o la dotazione di partenza del profilo libero |
| R e P | Cambia piano e genera una proposta modificabile per il piano scelto |
| C | Copia la dotazione attuale nella bozza |
| Clic sinistro / destro su una riga del catalogo | Aggiunge / rimuove un pezzo nella bozza e annulla una conferma di acquisto in sospeso |
| Z / Y | Annulla o ripete una modifica della bozza |
| F | Adatta la bozza a crediti, disponibilità e spazio da Equipaggiamento |
| B / V | Copia o incolla una bozza tra agenti e profili |
| ↑ ↓ e + − | Seleziona l'arma e varia la quantità desiderata |
| S | Registra la bozza, anche in missione |
| Invio due volte | Conferma l'acquisto delle mancanze solo dalla schermata Equipaggiamento della base |

La rotellina scorre il catalogo. I clic mantengono ferma la riga selezionata, così puoi impostare più pezzi dello stesso tipo fino al limite consentito. Per acquistare usa Invio due volte.

I profili di equipaggiamento seguono il posto in squadra, anche quando cambi agente o campagna. La proposta può includere tecnologie future. Il preventivo somma i pezzi mancanti. Peso ed energia sommano i valori di catalogo per tipo di arma e non stimano la durata in combattimento. Gli oggetti in eccesso rimangono in inventario. Per liberare spazio usa le funzioni del gioco. I piani Libero, Assalto, Infiltrazione, Supporto, Tiratore e Sabotaggio guidano la scelta del kit. La specializzazione attiva si sceglie separatamente in Carriera. Gli innesti si installano dal criolaboratorio, anche attraverso la scheda Innesti.

**Confrontare dotazioni alternative.** In Squadra scegli l’agente con ← o →. Premi 1, 2 o 3 oppure fai clic sinistro su un profilo. Finché il Dossier resta aperto, ciascuno dei 12 profili conserva la propria bozza e la cronologia delle modifiche, anche se cambi agente da un’altra scheda. **BOZZA** in giallo indica un piano modificato. **BOZZE 01/12** segnala una sola bozza da salvare in tutta la squadra. Cambiare profilo annulla una conferma di acquisto in sospeso. Un clic sul profilo attivo o fra i pulsanti lascia intatta la bozza.

Premi **L** per ripristinare il piano salvato o, per un profilo libero, la dotazione di partenza. Z annulla anche il ripristino. **S** salva solo il profilo attivo. Salva ogni bozza che vuoi conservare prima di chiudere il Dossier. Alla chiusura perdi le modifiche non salvate e le cronologie.

**Condividere una bozza.** In Squadra premi B per copiare il piano e le quantità, comprese le modifiche non salvate. Scegli la destinazione con ← o → e 1, 2 o 3, poi premi V per sostituire la bozza. Puoi incollarla su altri agenti finché il Dossier resta aperto. Il preventivo tiene conto della dotazione del destinatario. Incollare annulla un acquisto in attesa di conferma e lascia invariati profili salvati, armi e crediti. Premi S per salvare il profilo di destinazione. Alla chiusura del Dossier la copia viene cancellata.

**Annullare le modifiche alla bozza.** In Squadra premi Z per annullare fino a 16 modifiche e Y per ripeterle. Puoi recuperare la bozza precedente dopo aver incollato un piano, applicato un suggerimento o cambiato le quantità. Una nuova modifica elimina i passaggi da ripetere. Z annulla una conferma in sospeso, ma non revoca un acquisto né sovrascrive un profilo salvato.

**Controllare il piano prima dell’acquisto.** In Squadra un + giallo indica che manca almeno un pezzo. Il numero accanto è la quantità desiderata. SLOT conta tutti i tipi di arma che l’agente porterebbe, inclusi quelli conservati fuori dalla bozza (EXTRA). Un 7/6 in rosso avverte che devi prima liberare un posto. RESIDUO indica i crediti che resterebbero dopo l’acquisto delle mancanze. MANCANO indica quanti crediti servono ancora. Restano validi i vincoli di ricerca e i limiti delle scorte.

**Adattare il piano al budget.** In Equipaggiamento apri Squadra, evidenzia un’arma della bozza e premi F. Il sistema riserva crediti e spazio prima per quell’arma, poi per le altre richieste in ordine di catalogo. Riduce le quantità impossibili da acquistare, anche per ricerca incompleta, e conserva gli oggetti richiesti già in dotazione. Non vende né acquista nulla. Premi Z per annullare, S per salvare il profilo adattato o Invio due volte per acquistare le mancanze.

Il file SDL è normalmente `~/.local/share/Melchior/SyndWars/dossier.dat` su Linux, oppure sotto `$XDG_DATA_HOME`. Contiene firma SWAR002, 88 date e 12 configurazioni. La scrittura usa un temporaneo e rinomina. Un file di formato inatteso fa comparire un avviso e blocca la sovrascrittura. Per salvare gli acquisti nella campagna usa anche il salvataggio normale del gioco.

## Carriera

[Ritratto animato](grafica/dossier-carriera.mp4) · [Quattro esempi](grafica/dossier-ritratti.png) · [Logica](opengl/career.inc) · [Disegno e comandi](opengl/career_ui.inc)

Premi due volte Tab da Traguardi. Le frecce orizzontali cambiano agente. **N** modifica il nome in codice di massimo 12 caratteri, con lettere latine senza accenti, cifre, spazi e trattini. Invio conferma, Esc annulla, un nome vuoto riattiva quello originale. **V** scorre otto volti, **T** sei colori. Gli occhiali riflettono la luce, le spalle seguono il respiro, le mostrine corrispondono al grado. Tempie, pelle e torace si aggiornano con gli innesti originali. I dettagli colorati seguono le maschere animate del modello in missione. Il volto personalizzato appare nel Dossier.

**R e M nella pagina Carriera sono disponibili alla base.** La specializzazione e il modulo appartengono alla persona. Il piano nell'altra scheda propone soltanto una lista di acquisti. Puoi quindi scegliere un tiratore e dargli una dotazione da supporto.

Ogni missione vinta dà 100 XP ai superstiti presenti. Ciascuno riceve anche 8 XP per ogni nemico delle fazioni principali eliminato direttamente e 10 per ogni persuasione riuscita, fino a cinque di ciascun tipo. Le statistiche registrano anche le azioni oltre il limite. Le eliminazioni di civili non danno XP. Il Dossier in missione mostra una stima condizionata alla vittoria. Una sconfitta non consolida le azioni. La morte rimuove la carriera dell'agente. I traguardi globali già ottenuti restano.

**Promozione prevista.** In Carriera la barra piena indica gli XP acquisiti nel grado attuale. Le strisce gialle mostrano quanto avanzerebbe l’agente in caso di vittoria, fino al bordo della barra. La riga **SE VINCI ORA** riporta il totale previsto anche se supera la soglia, il grado che raggiungeresti o quanti XP mancherebbero ancora. A Leggenda resta visibile il totale, fino al limite di 10.000.000 XP. La previsione usa lo stesso calcolo del rientro e lascia invariati i bonus della missione in corso. Per esempio, un agente di Supporto che diventa Veterano al rientro potrà raddoppiare le cure dalla missione successiva.

Ogni vittoria assegna un componente alla squadra. Ogni agente schierato può ottenerne fino a quattro in più con eliminazioni valide o persuadendo membri di fazioni provenienti da altri gruppi. Contano agenti, zeloti, alti sacerdoti e punk. I civili non forniscono componenti. La pagina **Carriera** mostra la quota prevista per ciascun agente. Per esempio, se persuadi tre bersagli validi senza sparare e gli altri agenti non contribuiscono, alla vittoria ottieni quattro componenti. La scorta del laboratorio arriva a 9.999 componenti.

| Grado | XP | Effetto |
|---|---:|---|
| 0 · Recluta | 0 | Personalizzazione |
| 1 · Operativo | 100 | Specializzazione |
| 2 · Specialista | 300 | Modulo |
| 3 · Veterano | 650 | Mostrina e crescita dei bonus scalabili |
| 4 · Elite | 1100 | Mostrina e crescita dei bonus scalabili |
| 5 · Leggenda | 1800 | Grado massimo |

| Specializzazione | Effetto sulle persone |
|---|---|
| Libero | Nessuna variazione |
| Assalto | Uzi e minigun +8% più un punto per grado, danni subiti +4% |
| Infiltrazione | Costo energetico addebitato per persuasione −15%, danni subiti −6%, inflitti −4% |
| Supporto | Danni subiti −10%, inflitti −6% |
| Tiratore | Fucile di precisione +12% più un punto per grado, danni subiti da Uzi e minigun +5% |
| Sabotaggio | RAP +15%, altre armi −3%, danni subiti da RAP −12% |

I moduli sono regolazioni personali applicate ai tipi di colpo. Alimentatore dà +8% a Uzi e minigun, Ottica +10% al fucile di precisione, Condensatore +9% a laser, elettrolaser e fascio. Ogni modulo specializzato penalizza gli altri colpi del 4%. Standard è neutro. I modificatori si sommano dopo le resistenze native e prima dello scudo, con arrotondamento agli interi. Si applicano ai colpi contro persone attribuiti dal motore, esclusi i colpi fra membri della squadra. Veicoli, edifici e danni ambientali senza autore conservano le regole originali. La soglia energetica per iniziare una persuasione rimane invariata.

**Danni per tipo di arma.** In Carriera premi **D** per alternare i contatori e la [tabella dei danni](grafica/dossier-danni.png). Ogni colonna somma gli effetti attivi di ruolo e modulo al grado attuale. AUTOM. comprende Uzi e minigun, FUCILE indica il fucile di precisione, LASER comprende anche elettrolaser e fascio. RAP ha una colonna dedicata. ALTRO raggruppa i restanti tipi di colpo. Per INFLITTI conviene un valore positivo, per SUBITI uno negativo. Le due righe isolano gli effetti di Carriera ed escludono innesti, traumi e regolazioni dell’Officina.

Usa ← e → per passare da un agente all’altro mantenendo la tabella aperta. Alla base i valori si aggiornano con **R** e **M**. Un Tiratore di grado 3 con Ottica riceve +15% dal ruolo e +10% dal modulo sul fucile, per un totale di +25%. Le altre armi infliggono il 4% in meno. Chiudi e riapri il Dossier per ripartire dai contatori.

### Convalescenza e veterani

**Previsione di convalescenza.** In missione, Carriera mostra la salute dell’agente e quante vittorie servirebbero ancora per recuperare se vincessi adesso. Un veterano di Supporto superstite riduce di due passi anziché uno la convalescenza già in corso. Le nuove ferite vengono considerate dopo le cure. Concludere al 25% di salute lascia quindi due passi di recupero anche con il veterano. La previsione non modifica le condizioni dell’agente.

La pagina Carriera indica quante vittorie servono per recuperare e la penalità al passo. Alla fine di una missione vinta, chi torna con il 50% di salute o meno ha bisogno di una vittoria per guarire. Al 25% o meno ne servono due. Ogni vittoria successiva riduce il tempo residuo di un’unità anche in riserva, prima di registrare le nuove ferite. Una sconfitta non avanza il recupero. Si può comunque schierare l’agente, che perde 6 punti percentuali di velocità a piedi per ogni vittoria residua.

Dal grado 3 (650 XP) il ruolo selezionato concede un vantaggio aggiuntivo.

| Ruolo | Vantaggio da Veterano |
| --- | --- |
| Assalto | Uzi e minigun dissipano altri 0,4 punti percentuali di calore per passo. |
| Infiltrazione | La penalità di movimento scende a 3 punti per vittoria residua. |
| Supporto | Se sopravvive sul campo, tutta la squadra recupera due unità per vittoria. Più specialisti non sommano il bonus. |
| Tiratore | Per il fucile di precisione il rischio di inceppamento si accumula oltre il 70% di usura. |
| Sabotaggio | Le cariche speciali non aggiungono il punto di usura extra. |

### Salvataggi e identità

SWID004 aggiunge 32 valori di recupero in coda ai dati delle armi. SWID005 estende il file con il laboratorio e le condizioni anatomiche. La lettura di SWID004 conserva la convalescenza. Le versioni SWID001, SWID002 e SWID003 si caricano con tutti gli agenti ristabiliti. Il salvataggio nativo resta invariato. Prima di risalvare conserva una copia della campagna e dei file complementari se vuoi tornare alla build precedente, che non legge SWID005.


Salva la campagna per conservare la carriera. Ogni slot ha un file complementare nella stessa directory del Dossier, denominato `dossier.dat.agents-N`. Lo slot zero corrisponde alla modalità mortale. Trasferisci anche questo file se copi una partita. Al caricamento vengono controllati firma, fazione, numero di agenti e tabella dei nomi. Un vecchio salvataggio senza carriera parte da zero. L'archivio SWAR001 è migrato alla prima nuova scrittura, mantenendo le date e i dodici kit.

**Avvisi sotto le schede.** La [fascia di stato](grafica/dossier-avviso-carriera.png) distingue gli errori sul file di carriera da quelli sul profilo generale. Il numero di slot identifica il file complementare. Dopo un errore di lettura compare `DATI CARRIERA NON DISPONIBILI`, dopo un errore di scrittura `CARRIERA NON SALVATA`. Se il profilo generale è illeggibile il Dossier blocca la scrittura di traguardi e kit. Il testo giallo indica invece modifiche ancora da scrivere. I due messaggi possono coesistere senza coprire lo scanner o i comandi e senza impedire l’uso dei pulsanti nella clinica.

**Recupero dei file rifiutati.** Quando il Dossier trova un file complementare incompatibile, protegge quel numero di slot per la sessione in corso. Puoi salvare altrove senza perdere la protezione. Se poi salvi nello slot interessato, il Dossier prepara il nuovo file, crea un collegamento fisico al precedente con il primo suffisso libero da `.rejected-1` a `.rejected-999` e sostituisce il file attivo. Un errore di conservazione interrompe la sostituzione. Un caricamento valido o un salvataggio riuscito nello slot rimuove la protezione. I salvataggi ordinari non generano copie aggiuntive.

La campagna nativa viene scritta prima del file complementare. Conserva una copia abbinata dei due file. A gioco chiuso, ripristina la campagna corrispondente e copia il file recuperabile nel nome originale, per esempio da `dossier.dat.agents-6.rejected-1` a `dossier.dat.agents-6`. La copia mantiene esattamente i dati precedenti, anche se danneggiati. Il gioco li verifica di nuovo al caricamento.

[La gestione del criolaboratorio](https://github.com/swfans/syndwarsfx/blob/bb499d836c8b0ed463a8df9eb1e047033b2c9f43/src/fecryo.c#L1160) scambia RandomName con l'agente. La [routine di inizializzazione](https://github.com/swfans/syndwarsfx/blob/bb499d836c8b0ed463a8df9eb1e047033b2c9f43/src/player.c#L66) genera nomi distinti. La carriera usa questi valori anche quando un membro passa in riserva. Se la tabella manca o contiene duplicati, come nel lancio diretto di una missione, il sistema ripiega sul posto per le identità ambigue. La versione GL corregge anche il secondo indice di rimozione in caso di perdite multiple, mediante [generazione della copia locale](opengl/movement.py). Il gioco DOS e il codice del port di riferimento restano invariati.

## Riscontri sul gioco originale e sul port

- [Script Ghidra](SquadLayout.java). Nell'immagine DOS LE estratta in `work/MAIN_LE32.bin`, caricata come x86 little endian a 32 bit con base esadecimale 10000, a 0x34281 compare una copia di 0x185 byte. Seguono 0x55C a 0x3429C e l'avanzamento di 0x185 a 0x342A7. L'identificazione dei blocchi deriva dal confronto con il port. La sequenza DOS da sola ne conferma ordine e dimensioni, non il significato di ogni campo. REA ha rifiutato il provider Ghidra 12.2 perché supporta la serie 12.1.x. Analisi eseguita direttamente in Ghidra headless.
- [Salvataggio](https://github.com/swfans/syndwarsfx/blob/bb499d836c8b0ed463a8df9eb1e047033b2c9f43/src/game_save.c#L426). Nel port, formato 12, i primi quattro byte contengono i crediti. Seguono 389 byte per il deposito, 1372 per la ricerca, 426 per il giocatore e tre date da cinque byte. Si arriva a 2206 byte prima della posta. Il Dossier lascia intatto lo schema.
- [Agenti](https://github.com/swfans/syndwarsfx/blob/bb499d836c8b0ed463a8df9eb1e047033b2c9f43/src/player.c#L119) e [armi](https://github.com/swfans/syndwarsfx/blob/bb499d836c8b0ed463a8df9eb1e047033b2c9f43/src/weapon.c#L570). Alla base il deposito alimenta il giocatore locale. Sul campo si leggono le entità attive e le scorte del giocatore. Come al rientro, il kit esclude lo scudo energetico. Sono ammessi sei tipi di arma. Granate nucleari, mine elettriche ed esplosive, gas KO e gas psicotropo hanno scorte fino a quattro unità per tipo.
- [Negozio](https://github.com/swfans/syndwarsfx/blob/bb499d836c8b0ed463a8df9eb1e047033b2c9f43/src/feequip.c#L213). Ogni arma costa 100 volte il valore interno. La disponibilità richiede tecnologia completata e contrassegno di vendita. Prima della conferma si simula l'intero ordine con le funzioni native. Un errore durante l'inserimento ripristina deposito e giocatore. La spesa viene contabilizzata alla fine.
- [Ricerca](https://github.com/swfans/syndwarsfx/blob/bb499d836c8b0ed463a8df9eb1e047033b2c9f43/src/research.c#L306). La campagna separa tecnologie standard già disponibili e tecnologie ammesse alla ricerca. Le linee armi e innesti hanno finanziamenti, progetto corrente e storico distinti. La funzione giornaliera parte dalla percentuale base moltiplicata per 256. Gruppi successivi di scienziati e finanziamenti oltre la soglia prevista danno rendimenti decrescenti. La soglia di completamento è 25600.
- [Innesti](https://github.com/swfans/syndwarsfx/blob/bb499d836c8b0ed463a8df9eb1e047033b2c9f43/src/cybmod.c#L415) e [costi](https://github.com/swfans/syndwarsfx/blob/bb499d836c8b0ed463a8df9eb1e047033b2c9f43/src/fecryo.c#L310). Gambe, braccia, torace e cervello hanno tre livelli, l'epidermide quattro. Arti e cervello richiedono un torace installato e possono superarlo al massimo di un livello. Anche il cambio del torace è vincolato dai moduli presenti. Prezzo pari a dieci volte il valore interno.
- [Campagna](https://github.com/swfans/syndwarsfx/blob/bb499d836c8b0ed463a8df9eb1e047033b2c9f43/src/game.c#L3472). La risoluzione di una missione è distinta dall'apertura delle missioni successive. I traguardi di avanzamento contano i record completati, senza sommare le ripetizioni dello stesso record.

## Riproduzione

Esegui `./analysis/cattura-dossier.sh` dalla radice. Il test usa una missione vera con finestra nascosta, prova il comando di apertura e confronta le icone con il riflesso fuori campo. Gli acquisti sono verificati in uno stato base isolato in memoria. La persistenza usa una cartella temporanea. Le anteprime mostrano 30 sblocchi simulati, [un profilo salvato e una bozza](grafica/dossier-squadra.png) e carriere di esempio. La prova prepara 12 bozze distinte e verifica i bordi dei pulsanti, la cronologia fra schede, il ripristino, il salvataggio singolo e il blocco della scrittura dopo un errore di lettura. Le [prove specifiche](opengl/career_test.inc) coprono scambio di posto, progressione, sconfitta, due perdite, modificatori, migrazione e salvataggio complementare isolato. Nessun progresso di prova è scritto nel profilo personale. Il test non percorre tutta la campagna né verifica manualmente ogni singola condizione.

Per confrontare la grafica esegui `./analysis/verifica-clinica.sh all`. La [verifica di scala](verifica-scala-clinica.py) controlla anche le medaglie ai fotogrammi 114 e 125. Solo nelle catture di prova, gli sblocchi di esempio hanno la stessa data locale e il riflesso si muove in funzione del fotogramma. In partita il Dossier conserva la data effettiva di ogni sblocco.

Il codice è suddiviso tra [profilo e acquisti](opengl/dossier.inc), [condizioni](opengl/distinctions.inc), [pixel art](opengl/dossier_pixels.inc), [comandi](opengl/dossier_ui.inc), [renderer e input](opengl/dossier_gl.inc) e [prove](opengl/dossier_test.inc).
