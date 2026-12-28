# Officina · Armi individuali

[Preventivo di revisione](grafica/dossier-revisione.png) · [Animazione del banco](grafica/dossier-officina.mp4) · [Impatti in VGA](grafica/officina-impatti.mp4) · [Clinica aggiornata](grafica/dossier-innesti.mp4) · [Galleria](grafica/dossier.html)

Avvia `./avvia-gl.sh --vga --ambiente 1280x720` dalla radice. In partita singola apri **Equipaggiamento** alla base, premi **Maiusc + F9** e seleziona **05 Officina**. Da Traguardi puoi arrivarci direttamente con **Maiusc + Tab**. Seleziona un’arma con le frecce verticali, la rotellina o il mouse. I clic fra le righe delle armi conservano il preventivo. Le frecce orizzontali cambiano agente.

**Arma in mano.** Dopo aver confrontato più armi in missione, premi **U** in Officina o fai clic su **IN MANO** in alto a destra per tornare alla scheda dell’arma impugnata dall’agente selezionato. Funziona anche durante una ricarica o un inceppamento. Il comando sposta solo il cursore. Se l’agente è disarmato o impugna un’arma non gestita dall’Officina, il pulsante mostra tre trattini e la selezione resta invariata. Alla base rimangono visibili i crediti.

- **A** cambia accessorio e **M** cambia munizione o carica. Le scelte sono gratuite e immediate per le armi possedute. L'anteprima mostra anche le armi ancora da acquistare.
- L’elenco mostra l’usura di ogni arma in dotazione. Il colore cambia oltre il 55% (70% per il fucile di precisione di un Tiratore veterano), quando inizia ad accumularsi il rischio di inceppamento.
- **R** prepara la revisione dell’arma selezionata. **T** include tutte le armi usurate in dotazione all’agente corrente, anche se il cursore si trova su un’arma da acquistare. Le righe marcate **REV** sono incluse nel preventivo. Il costo è di 2 crediti per ogni punto di usura su 1000.
- Controlla il numero di armi e il totale, poi premi **Invio** per confermare oppure una freccia per annullare. Se i crediti non bastano, nessuna arma viene riparata e il saldo rimane invariato. Accessori e cariche restano installati.
- Salva la campagna per conservare le modifiche. Configurazione e usura seguono la coppia agente e tipo di arma, anche in riserva e dopo una vendita. Il file complementare SWID005 accetta le versioni da SWID001 a SWID004. I vecchi profili partono con armi standard e senza usura.
- Durante un'interruzione compare un indicatore con numero dell'agente, arma, motivo e tempo residuo. Se si sblocca un traguardo, gli indicatori delle armi si dispongono sotto la notifica. La barra segue la fase in corso. Il conto alla rovescia in **T** comprende anche l’eventuale ricarica successiva. Nella [dimostrazione](grafica/dossier-notifica.mp4) la Uzi simulata impiega 20 passi per raffreddarsi e 18 per ricaricarsi. La ricarica entra in coda dopo sei passi di raffreddamento. Quando comincia, la barra riparte da 18 T.

**Quanti colpi restano prima di una pausa?** In missione singola premi **Maiusc + F4** per mostrare o nascondere il riquadro dell’arma. Segue l’agente che controlli anche se il monitor degli innesti è fissato su un compagno. Ogni segmento vale un colpo o una carica. La tacca bianca sulla barra del calore indica il 60%. I comandi disponibili si accendono in azzurro. Durante il raffreddamento **+** permette di accodare la ricarica e **−** di annullarla.

Con 14 colpi su 16 e il 69% di calore, l’Uzi indica **RAFFICA 4**. Il quarto colpo porta al blocco se spari senza lasciare raffreddare l’arma. **DOPO 11 COLPI** è la raffica prevista alla fine della manutenzione in coda, a parità di bonus di raffreddamento. Durante un tiro in carica appare invece **CARICA** su 15. Il riquadro si nasconde se impugni un’arma che l’Officina non gestisce e riparte spento a ogni missione.

![Uzi con 14 colpi, raffica prevista di quattro e previsione di undici dopo la manutenzione](grafica/dossier-arma.png)

La previsione usa copie dell’arma e dei suoi accessori. Considera anche usura, inceppamento e caricatore esteso. Il numero dei colpi rimane quello effettivo fino a ricarica conclusa. Nel riquadro **Maiusc + F6** in grigio durante il raffreddamento di un’arma vuota ricorda che la ricarica è obbligatoria. La preferenza non viene salvata. **Ctrl + F4** continua a gestire le luci avanzate.

**Manutenzione senza pausa.** In missione singola **Maiusc + F5** avvia il raffreddamento anticipato dal 60% di calore. **Maiusc + F6** ricarica un caricatore o una cella parzialmente consumati. Durante il raffreddamento premi **Maiusc + F6** per accodare la ricarica e ripeti il comando per annullarla se ti serve l’arma prima. A caricatore vuoto la ricarica resta automatica. I comandi seguono l’agente che controlli anche se nel Dossier hai selezionato un compagno.

Il contatore indica l’attesa totale. Nell’esercitazione di Londra l’Uzi comincia a raffreddarsi per 20 passi. Dopo sei passi, aggiungendo i 18 della ricarica, l’attesa residua sale a 32. **RAFFR. + RIC.** indica che seguirà la ricarica. La barra segue la fase in corso.

![Contatore dell’Uzi a inizio raffreddamento, dopo aver accodato la ricarica e durante la ricarica](grafica/dossier-manutenzione.png)

Le scorciatoie usano le stesse regole dei comandi V, F e Q dell’Officina per Uzi, minigun, fucile di precisione, laser, elettrolaser e fascio. Sono disponibili durante l’azione, a piedi e con l’arma impugnata. Un agente privo di sensi o fuori mappa non può avviare un intervento. Un colpo in carica e un inceppamento mantengono il proprio corso. Tenere premuto il tasto non aggiunge o rimuove interventi ripetutamente. **Ctrl + F6** rimane al radar di profondità. La selezione del Dossier e il monitor degli innesti non cambiano.

**Manutenzione con il mouse.** In missione fai clic su **IN MANO** e confronta i tempi sui pulsanti sotto il pannello dell’arma. **F** avvia la ricarica, **V** il raffreddamento e **C** entrambi in sequenza. Il tempo in **T** indica la durata totale dell’operazione in passi di simulazione. La seconda riga di ogni pulsante mostra i colpi stimati della prossima raffica (**RAFFICA**) e il calore residuo (**CAL.**) alla ripresa. Confronta i valori prima di impegnare l’arma per capire se una sosta più lunga permette di sparare più colpi. Appaiono solo le azioni disponibili. Un clic sinistro avvia subito l’operazione e i pulsanti scompaiono fino alla fine del blocco.

Nell’esempio della minigun al 69% di calore, il raffreddamento richiede 20 passi e permette una raffica stimata di otto colpi. Con la sola ricarica bastano 30 passi per nove colpi. Combinando le due operazioni servono 50 passi per dieci colpi. La stima presuppone che i bonus di raffreddamento restino attivi durante la manutenzione e che tra i colpi non ci sia dissipazione.

**Officina in sola consultazione.** Se l’agente è privo di sensi o fuori mappa, puoi ancora ispezionare le armi e premere **U** per trovare quella in mano. La riga sotto il pannello spiega perché i comandi **F**, **V**, **C** e **Q** sono sospesi. Il calore continua a scendere e gli interventi già avviati, compresa una ricarica in coda, proseguono senza mostrare gesti di manutenzione. Quando l’agente torna operativo a piedi, puoi di nuovo intervenire sull’arma impugnata.

![Raffreddamento della minigun con ricarica in coda e agente privo di sensi](grafica/dossier-consultazione.png)

**Colpo in carica.** Quando un laser, un elettrolaser o un fascio sta caricando un colpo, premi **U** in **05 Officina** per leggere la carica su una barra di 15 segmenti e controllare l’energia rimasta all’agente. Il Dossier mette in pausa l’azione. Premi **Esc** per tornare in missione e completare il tiro. **F**, **V** e **C** restano sospesi finché il gioco non ha elaborato lo sparo, anche se hai già rilasciato il grilletto. Consultare la barra conserva la carica e non costa energia. Sulle armi automatiche puoi ancora avviare la manutenzione tenendo premuto il grilletto.

![Laser a 11 segmenti su 15 con 480 unità di energia su 1000 e interventi sospesi](grafica/dossier-carica.png)

**Ricarica tattica.** Prima di lasciare un riparo, apri **05 Officina** in missione, seleziona l’arma contrassegnata da **USO** e premi **F**. Il caricatore o la cella si riempie dopo il normale tempo di ricarica indicato in passi di simulazione. Il caricatore maggiorato aggiunge sette passi. Il conto alla rovescia parte alla ripresa del gioco e nel frattempo l’arma resta bloccata. L’agente deve essere a piedi e aver già sparato con quell’arma. La ricarica non interrompe il raffreddamento e non risolve gli inceppamenti. La ricarica automatica resta disponibile.

**Raffreddamento anticipato.** Dal 60% di calore, se l’agente è a piedi, seleziona l’arma contrassegnata da **USO** in Officina e premi **V**. L’arma resta bloccata per 20 passi di simulazione e alla fine il calore scende al 17,5% o meno. Puoi così sfruttare una pausa nel combattimento per evitare il blocco automatico di 32 passi al 100%. Restano invariati munizioni, usura e rischio di inceppamento accumulato. Il comando non interrompe altre operazioni sull’arma.

**Raffreddamento con ricarica.** Se hai tempo al riparo, premi **C** in Officina con l’arma in uso, a piedi, dal 60% di calore e con almeno un colpo o una cella consumata. Il pannello mostra la durata complessiva prima del comando. Dopo 20 passi di raffreddamento parte la ricarica normale. Una minigun standard richiede 50 passi in tutto, 57 con il caricatore maggiorato. L’arma rimane bloccata fino alla fine di entrambe le fasi. Usura e rischio di inceppamento accumulato restano invariati.

**Ricarica in coda.** Durante il raffreddamento manuale o automatico, a piedi e con l’arma in mano, premi **Q** o fai clic sul pulsante nel disegno dell’arma per aggiungere o annullare la ricarica successiva. Il pulsante indica quanti passi aggiungi o risparmi. Se devi tornare a sparare, puoi così terminare il raffreddamento e usare subito i colpi rimasti. Il comando richiede un caricatore o una cella parzialmente consumati. Non interrompe il raffreddamento, la ricarica obbligatoria ad arma scarica o una ricarica già iniziata.

**Confronto delle armi in missione.** In Officina, accanto all’usura di ogni arma in dotazione, leggi la raffica stimata senza dissipazione. `1 COLPO` in giallo indica che il prossimo tiro provocherebbe un blocco. Per le armi già bloccate, `42 T` in rosso indica 42 passi residui, compresa la ricarica successiva se prevista. Puoi così confrontare le alternative senza scorrere tutte le schede. La selezione in Officina non cambia l’arma in mano.

**Stima della raffica.** In missione seleziona un’arma in dotazione in Officina. L’ultima riga stima quanti colpi puoi sparare prima del primo blocco se l’arma non ha tempo di dissipare calore tra un tiro e l’altro. Il conteggio include il colpo che provoca il blocco. Il pannello indica la causa e la durata totale in passi di simulazione, compresa l’eventuale ricarica successiva. Se l’arma è già bloccata mostra il tempo residuo. La cadenza effettiva e il raffreddamento possono cambiare il risultato.

**Ripresa del fuoco.** Durante un blocco, l’ultima riga dell’Officina mostra [come sarà l’arma alla ripresa](grafica/dossier-ripresa.png). Dopo il tempo residuo leggi i colpi o le celle disponibili, il calore previsto, la lunghezza della prossima raffica e la causa del blocco successivo. La stima mantiene costanti i bonus di raffreddamento durante il blocco e suppone che non ci sia dissipazione tra i colpi della raffica. Durante il raffreddamento puoi premere **Q** per confrontare la previsione con e senza ricarica.

**Revisione parziale.** In Equipaggiamento apri Officina, seleziona un’arma in dotazione e premi **S**. Il [preventivo](grafica/dossier-parziale.png) include solo l’usura oltre la soglia di inceppamento. Per riportare una minigun dal 60% al 55% spendi 100 crediti. Per il fucile di precisione di un Tiratore veterano la soglia sale al 70%. Conferma con **Invio** o annulla con le frecce. Già dal prossimo colpo l’usura può superare di nuovo la soglia. Con **R** puoi ancora azzerarla.

**Più armi con pochi crediti.** In Equipaggiamento apri Officina e premi **B** o fai clic su **RIDUCI ENTRO BUDGET**. L’officina propone di riportare alla soglia di inceppamento il maggior numero possibile di armi dell’agente. Parte dagli interventi meno costosi. A parità di prezzo preferisce l’arma evidenziata, poi segue l’ordine della lista. Nel preventivo vedi il prezzo parziale di ogni arma oltre soglia. **LIM** indica quelle incluse.

Con 110 crediti puoi scegliere fra la sola minigun da 100 e due interventi da 40 e 60. La proposta iniziale include l’Uzi e il fucile di precisione del Tiratore veterano, con 10 crediti residui. Se preferisci la minigun, premi **1**, **3** e **2** o fai clic destro sulle stesse righe. Anche con la selezione vuota resti in modalità parziale. **B** ricalcola, una freccia annulla e **Invio** paga solo se il saldo copre tutte le righe LIM. Un preventivo troppo caro resta modificabile.

![Due armi su tre alla soglia per 100 crediti, con 10 residui](grafica/dossier-budget.png)

**Preventivo personalizzato.** Apri Officina da Equipaggiamento. Ogni arma usurata mostra il prezzo della revisione. Con il **tasto destro** sulla riga o i numeri **1–6** puoi aggiungerla o toglierla dalla revisione completa senza spostare la selezione. Il clic sinistro seleziona la riga e annulla il preventivo. Puoi anche partire da **R**, **G** o **T**. Per esempio, premi **T** e poi **2** per escludere la minigun se è marcata REV. Il preventivo mostra il saldo residuo o i crediti mancanti. **Invio** conferma le righe REV e una freccia annulla tutto. Entrambi i comandi ignorano le armi assenti o integre e lasciano invariato un preventivo parziale aperto con **S**.

**Revisione prioritaria.** In Equipaggiamento apri Officina e premi **G** per includere nel preventivo solo le armi dell’agente selezionato che superano la soglia di usura per gli inceppamenti. La soglia è del 55%, oppure del 70% per il fucile di precisione di un Tiratore veterano. Un’arma esattamente alla soglia resta esclusa. Controlla le righe REV e il totale prima di premere Invio. Una freccia annulla il preventivo. Se i crediti non bastano, l’intero intervento viene annullato.

**Verifica del preventivo.** Con `./analysis/verifica-clinica.sh all` la riga `GL workshop budget` documenta il confronto con le 64 combinazioni di sei armi per ciascun saldo da 0 a 303 crediti. La prova controlla anche parità di prezzo, tasto destro, selezione vuota, saldo insufficiente, annullamento, cambio di dotazione, spesa unica e soglia del Tiratore veterano. Le modifiche confermate usano gli stessi dati di usura delle revisioni singole.

## Bilanciamento iniziale

| Arma | Colpi o celle | Calore per tiro | Ricarica in passi |
|---|---:|---:|---:|
| Uzi | 16 | 9,4% | 18 |
| Minigun | 30 | 8,4% | 30 |
| Fucile di precisione | 5 | 29% | 96 |
| Laser | 8 | 23,2% | 22 |
| Elettrolaser | 7 | 24,2% | 24 |
| Fascio | 6 | 28,5% | 28 |

La ricarica è automatica, senza scorte aggiuntive da acquistare. Restano i costi in energia del gioco. Il calore cala di un punto percentuale a passo anche con l'arma riposta. Al 100% si attiva un blocco di 32 passi. Se il caricatore è vuoto, la ricarica segue il raffreddamento. Con un'usura oltre il 55% si accumula il rischio di inceppamento. La soglia è deterministica e indipendente da zoom e frequenza dei fotogrammi. Il blocco dura 26 passi, 106 per il fucile di precisione. Il tempo di riarmo nativo può sovrapporsi a questi intervalli. A inizio missione si ripristinano caricatori, temperatura e contatori temporanei.

| Accessorio | Vantaggio e costo |
|---|---|
| Standard | Parametri di base |
| Dissipatore | Raffreddamento di 2,1 punti percentuali a passo |
| Serbatoio | Capacità aumentata del 50%, arrotondata per eccesso. Ricarica più lunga di 7 passi |
| Amplificatore | +10% di danni, +4,2 punti di calore e +3 punti di usura per colpo |

| Munizione o carica | Persone | Veicoli ed edifici |
|---|---:|---:|
| Standard | Invariato | Invariato |
| Perforante o concentrata | −12% | +35% |
| Frangibile o diffusa | +18% | −22% |

Le varianti speciali aggiungono 2,3 punti di calore e un punto di usura a colpo. L'usura base cresce di 2 punti per le automatiche e 6 per le altre armi. Il bonus dell'amplificatore si somma alla carica. I modificatori della tabella riguardano i colpi diretti riconosciuti dal motore, esclusi i compagni controllati. Restano separate le specializzazioni e i moduli della Carriera. Le armi balistiche modificano anche l'intensità dell'urto sulle superfici di collisione. La variante perforante aumenta il danno contro bersagli rigidi. Con `--ambiente` può anche [perforare le coperture](COPERTURE.md) e proseguire con energia ridotta.

I vantaggi da [Veterano](DOSSIER.md#convalescenza-e-veterani) modificano il raffreddamento delle automatiche, la soglia del fucile o il costo in usura delle cariche speciali secondo il ruolo scelto.

## Disegno e verifiche

Per ripetere l’[esercitazione con l’Uzi](opengl/prove/dossier.txt) esegui `./analysis/cattura-dossier.sh` dalla radice. La scena nascosta usa una configurazione temporanea, con il 69% di calore e due colpi già consumati. Il gioco riceve gli eventi di tastiera simulati e calcola i tempi con la stessa routine dell’Officina. Un fotogramma della dimostrazione corrisponde a un passo di manutenzione. Alla fine di ogni fotogramma vengono ripristinati arma, accessori, controllo e contatori della partita.

Il [confronto alle tre risoluzioni](opengl/prove/scala-clinica.txt) si ripete con `./analysis/verifica-clinica.sh all` dopo la compilazione. Oltre al controllo delle sei armi, verifica i pixel del contatore quando inizia il raffreddamento, quando si accoda la ricarica e quando la ricarica comincia. La velocità del filmato serve a mostrare le fasi. I numeri indicano passi di simulazione.

I traccianti balistici usano gli estremi restituiti dal gioco. Le cariche speciali distinguono scie, lampi e dispersione dei frammenti. Il materiale visibile guida la risposta grafica, mentre i danni usano i dati della simulazione. La maschera delle armi in combattimento mostra accenti metallici, calore e usura. A riposo il ciclo di servizio riusa le pose di manipolazione e, per Uzi e fucile, il caricatore espulso. Le configurazioni illustrate nei filmati sono dimostrative.

La clinica applica un secondo passaggio di disegno a 192 × 240 pixel al modello diagnostico. Aggiunge profili delle piastre, ottiche, fibre, pistoni, giunti, costole e rotore toracico nella palette VGA.

- [Simulazione e manutenzione](opengl/workshop.inc) · [Agganci al port](opengl/movement.py) · [Banco animato](opengl/workshop_ui.inc) · [Dettagli della clinica](opengl/clinic_detail.inc)
- [Prove sui sei modelli](opengl/workshop_test.inc) · [Controlli del Dossier](opengl/prove/dossier.txt) · [Prove degli impatti](opengl/prove/officina.txt)

Esegui `./analysis/cattura-dossier.sh` e poi `./analysis/cattura-officina.sh` per ricostruire le anteprime. La prima prova usa un profilo temporaneo e dati di squadra simulati. La seconda presenta cinque esempi di impatto sullo scenario della missione, alternando le due cariche speciali.
