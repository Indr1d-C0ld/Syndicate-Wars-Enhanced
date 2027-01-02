# Innesti · Clinica e diagnostica

[Animazione](grafica/dossier-innesti.mp4) · [Anteprima del Dossier](grafica/dossier.html) · [Carriera](DOSSIER.md)

Avvia `./avvia-gl.sh --vga --ambiente 1280x720` dalla radice. In partita singola usa **Maiusc + F9**, poi scegli **04 Innesti**. Puoi raggiungerla con tre pressioni di Tab da Traguardi.

## Primo intervento

1. Apri il criolaboratorio del gioco. Nel Dossier seleziona un agente con ← e → e una zona con ↑ e ↓, la rotellina o un clic.
2. Parti dal torace, scegli il livello con + e − e leggi costo e recupero. Il preventivo mostra il bonus del livello proposto.
3. Premi Invio due volte per acquistare. Il gioco controlla ricerca, crediti e compatibilità. La clinica offre avanzamenti di livello. La schermata originale resta utilizzabile.
4. Premi Spazio per richiedere o disattivare il potenziamento della zona. Puoi farlo anche durante la missione. L'intervento da solo mantiene inizialmente la modalità standard.
5. Salva la campagna per conservare configurazione e tempi residui nel file complementare della carriera.

Il grado di carriera non è un requisito. Ogni impianto conserva i propri effetti originali. I bonus sottostanti richiedono un circuito alimentato.

| Zona | Effetto aggiuntivo per livello | Costo ogni 16 passi |
|---|---|---:|
| Gambe | +5% allo spostamento a piedi prima delle collisioni | 4 + livello |
| Braccia | +3% ai danni da colpo sulle persone | 5 + livello |
| Torace | −3% ai danni da colpo ricevuti | 7 + livello |
| Neurale | −6% al costo effettivo della persuasione | 3 + livello |
| Pelle | −4% ai danni da laser, fascio, elettrolaser e scarica elettrica | 6 + livello |

Gli effetti sui colpi si sommano ai modificatori di carriera dopo le resistenze native e prima dello scudo. Restano esclusi colpi senza autore, autolesioni e colpi tra membri della squadra. Il costo di persuasione cambia al momento dell'addebito. La soglia iniziale rimane quella originale.

## Come leggere la diagnostica

**Traumi della squadra.** In Innesti premi **G** per scorrere le zone ferite dal grado 3 al grado 1, anche in missione. A parità di grado contano prima il numero dell’agente e poi l’ordine delle zone sullo schermo. Dal pannello Moduli o da una zona sana parti dal trauma più grave. Da una zona ferita passi al trauma successivo e dopo l’ultimo riparti dal primo. Il comando annulla il preventivo aperto senza spendere crediti. Se la squadra non ha traumi locali la selezione resta invariata. Per curare la zona selezionata torna al criolaboratorio e usa **T** per un grado o **H** per la terapia completa, poi conferma con **Invio**.

**Triage della squadra.** Nel criolaboratorio apri **Innesti** o **Moduli** e premi **D**. Puoi anche fare clic su **Triage** accanto al nome quando non hai un preventivo aperto. Le cinque colonne mostrano il grado del trauma in ciascuna zona. **FISIO** indica le sedute necessarie per completare la convalescenza. Il costo di ogni agente comprende tutte le zone a 600 crediti per grado e 900 per seduta. La fisioterapia si conta una volta sola per agente. La stima esclude riparazioni e impianti. Nell’esempio servono 9.300 crediti per tutte le cure e ne mancano 4.800.

Premi **1–4** o fai clic su un nome per aprire il piano della zona più colpita. A parità di grado prevale la prima zona da sinistra. Per trattare un trauma diverso fai clic sul suo grado. Se resta solo la convalescenza, scegli il nome per aprire la fisioterapia dal torace. I posti vuoti e gli agenti sani restano inattivi.

Con **D** torni al piano conservando quantità, limite, previsione e cronologia. Scegliendo un altro paziente o un’altra zona tramite nome, numero o grado del trauma apri un piano vuoto. Il triage annulla le richieste di conferma degli interventi singoli e blocca **Invio**. Per pagare devi prima uscire dalla tabella e confermare la cura.

![Triage di quattro agenti con traumi in più zone, sola convalescenza e un agente in salute](grafica/dossier-triage.png)

**A chi conviene dare la precedenza?** Nella tabella dei traumi del triage premi **5** per il passo o **6** per il danno contro le persone. I pulsanti indicano agente, guadagno immediato in punti percentuali e costo. La clinica confronta tutti i posti occupati rispettando i crediti disponibili e il limite dell’eventuale piano aperto. Sceglie il miglior recupero per un singolo agente. A parità di risultato preferisce la spesa minore, poi più gradi di cura locale e infine il numero di posto più basso. Per il passo considera gambe e fisioterapia, compresa la penalità ridotta degli Infiltratori veterani. Per il danno valuta i traumi alle braccia.

Con un limite di 1.500 crediti, l’agente 01 può recuperare otto punti di passo per 1.500 crediti. L’agente 02 può recuperare quattro punti di danno per 1.200. Fai clic su una proposta o premi il suo tasto per aprire un piano modificabile. Se cambi paziente o zona tramite una proposta, il nuovo piano conserva il limite e inizia una cronologia propria. **8** annulla le quantità suggerite. Solo **Invio** nel piano autorizza il pagamento. Lì **5** e **6** regolano il limite. Se stai confrontando le vittorie, premi prima **7** per rivedere le proposte.

![Due proposte di cura per gli agenti 01 e 02 con un limite di 1.500 crediti](grafica/dossier-triage-priorita.png)

**Scegli chi curare.** Nel triage premi **8** o fai clic su **Confronta**. Il primo agente può recuperare otto punti di passo con 1.500 crediti. Se nella prossima missione è l’agente 03 a dover tenere il passo, con una seduta di fisioterapia gli restituisci sei punti per 900 crediti. Scegliendo il terzo agente ti restano 600 crediti in più. Ogni proposta è un piano separato con lo stesso limite di spesa.

Fai clic su una proposta oppure usa **Sinistra** per il passo o **Destra** per il danno, poi **1–4** per scegliere l’agente. Le barre hanno una scala di 18 punti percentuali per il passo e sei per il danno. **GRADI** indica quanti gradi di trauma curi alle gambe o alle braccia. **FISIO** conta le sedute. Con **MAX**, **5** e **6** scelgono il recupero maggiore nella rispettiva colonna. Con **8** torni ai traumi, con **D** riprendi la bozza invariata. Conferma con **Invio** solo dopo aver controllato il piano individuale.

![L’agente 03 può recuperare sei punti di passo per 900 crediti, accanto alle proposte per 01 e 02](grafica/dossier-triage-confronto.png)

**Quanti crediti vuoi tenere per la missione?** Nel confronto dell’esempio precedente premi **−** due volte per passare da 1.500 a 1.200 e poi a 900 crediti. La clinica salta gli importi intermedi che lascerebbero invariate tutte le proposte. L’agente 01 ora recupera sei punti di passo con una seduta di fisioterapia, contro gli otto del trattamento combinato. L’agente 02 può recuperare due punti di danno per 600. Con 4.500 crediti disponibili, **RISERVA 3600 CR** indica il saldo minimo dopo una delle cure proposte. Se scegli 02 te ne restano 3.900.

Con **+** rialzi il limite, con **B** ripristini quello iniziale. I tre pulsanti funzionano anche con il mouse. Puoi provare diversi importi anche senza una bozza. Il confronto rispetta sia i fondi disponibili sia il limite del piano aperto. Scegliendo una proposta trasferisci il limite mostrato al piano. Se esci dal confronto senza scegliere, il limite di prova si azzera. Sulla stessa bozza, **8** annulla insieme il nuovo limite e le quantità. Su una nuova bozza, annullando azzeri le quantità e conservi il limite. Consultare la tabella non comporta spese.

![Con un limite di 900 crediti ne restano almeno 3.600 in riserva. Per il secondo agente ne bastano 600](grafica/dossier-triage-riserva.png)

**Chi può tornare al passo normale?** Nel triage premi **8** e leggi **PENALITÀ** da sinistra a destra. Il primo valore indica la penalità di oggi, il secondo quella che resterebbe dopo la cura. La parte ciano della barra mostra i punti recuperabili, quella arancione la perdita residua. Il calcolo considera i traumi e la convalescenza, compresa la penalità ridotta degli Infiltratori veterani. I bonus di armi e innesti si applicano separatamente.

Con un limite di 900 crediti, sia il primo sia il terzo agente recupererebbero sei punti di passo. Il primo resterebbe più lento del 12%. Il terzo tornerebbe a camminare senza penalità. Per aiutare il 03 a tenere il passo, premi **Sinistra** e poi **3** e controlla il piano prima di pagare.

Abbassa il limite a 600 crediti. **MINIMO 900 CR** indica il prezzo della prima cura utile per il passo del 03. Con **+** puoi tornare a 900 se lo consentono i fondi e il piano iniziale. **NESSUNA PENALITA** significa che in quella colonna l’agente non subisce penalità. Nessuna delle due caselle apre un piano. Se appare **PIANO CAMBIATO**, la bozza non corrisponde più al paziente o alla diagnosi. Torna indietro con **D** e verifica il paziente prima di preparare un altro piano.

![Con 600 crediti il primo agente può ridurre la penalità al passo dal 18% al 16%. Per la fisioterapia del terzo servono almeno 900 crediti](grafica/dossier-triage-soglia.png)

**Ripristinare il passo o il danno di un agente.** Nel triage premi **8**, poi **9** o fai clic su **OBIETTIVO MAX** per passare a **ZERO**. Con lo stesso limite di 1.500 crediti, **5** propone ora l’agente 03. Bastano 900 crediti per eliminare la penalità al passo. Per il primo agente ne servono 3.600. **MANCANO 2100 CR** indica quanto manca rispetto al limite, anche se la squadra ha più fondi. Per ripristinare il danno contro le persone dell’agente 02 servirebbero 1.800 crediti, quindi **6** resta inattivo.

**ZERO** mantiene solo le offerte che annullano la penalità scelta. Per il passo possono servire sia cure alle gambe sia fisioterapia. Per il danno basta curare le braccia. **5** e **6** propongono la cura meno costosa. A parità di prezzo prevale il recupero maggiore, poi il maggior numero di gradi curati localmente, infine l’ordine in squadra. Puoi sempre scegliere un altro agente idoneo. **−** e **+** scorrono i prezzi delle cure complete. Premi di nuovo **9** per confrontare anche i recuperi parziali mantenendo limite e colonna. Riaprendo il confronto riparti da **MAX**. Nel piano individuale **9** continua a ripetere una modifica annullata.

![Con un limite di 1.500 crediti solo l’agente 03 può azzerare una penalità. Al primo mancano 2.100 crediti e al secondo 300](grafica/dossier-triage-zero.png)

**Conviene aspettare la prossima vittoria?** Nel confronto aperto con **8**, premi **V** o fai clic su **Attesa**. A sinistra trovi il costo per eliminare la penalità al passo, a destra quella al danno. Leggi ogni gruppo da sinistra a destra. **OGGI** indica il costo attuale, **VITTORIA** la spesa dopo una vittoria normale, **SUPPORTO** quella dopo una vittoria con un veterano di Supporto schierato e sopravvissuto. Le barre mostrano la frazione della spesa di oggi ancora da pagare. Il prezzo in bianco rientra nel budget, quello arancione lo supera. **0 CR** in ciano indica che basterebbe il recupero naturale.

Con un limite di 1.500 crediti, la cura per il passo dell’agente 01 scende da 3.600 a 2.100 dopo una vittoria normale. Con il veterano ne basterebbero 600. All’agente 02 basterebbero 1.200 crediti dopo una vittoria normale per recuperare tutto il danno. L’agente 03 tornerebbe al passo normale senza spese. Ogni stima è indipendente e presuppone fondi invariati, nessuna cura prima della partenza, nessuna nuova ferita e salute sufficiente per recuperare. Sono escluse le lesioni che non incidono sulla voce scelta. La previsione non verifica lo schieramento del veterano.

Premi di nuovo **V** per ritrovare colonna, obiettivo e limite di spesa. Durante la consultazione non puoi acquistare cure o modificare il piano. Con **7** puoi vedere la spesa di tutta la squadra per tutte le zone del corpo.

![Dopo una vittoria la cura alle braccia del secondo agente rientra nel budget e il terzo recupera il passo senza spese](grafica/dossier-triage-attesa.png)

**Il budget basta per recuperare la stessa capacità in tutta la squadra?** In **Attesa** leggi una colonna dall’alto in basso. **SQUADRA CR** somma le cure per eliminare quella penalità per tutti gli agenti inclusi. **SALDO BUDGET** sottrae il totale ai crediti disponibili per le cure, tenendo conto dei limiti del piano e del confronto. Il ciano indica quanto avanzerebbe, l’arancione quanto mancherebbe. La previsione non spende crediti.

Dopo una vittoria normale, con un limite di 1.500 crediti ne mancherebbero 600 per restituire il passo normale a tutti. Ripristinando invece il danno contro persone ne avanzerebbero 300. Per provare un limite più stretto, torna con **V**, seleziona **MAX** con **9** se necessario, scendi a 600 con **−** e premi ancora **V**. Sotto **SUPPORTO** entrambi i saldi indicano **+0**. Ciascun obiettivo consumerebbe tutti i 600 crediti.

**Puoi permetterti entrambi gli obiettivi?** Leggi **PASSO + DANNO** in fondo ad **Attesa**. Per ogni scenario trovi il costo complessivo in oro seguito dal saldo con segno. Le cure alle gambe, la fisioterapia e le cure alle braccia attingono allo stesso budget. Ogni seduta conta una volta sola. Con il veterano di Supporto, **1200 −600** indica che per recuperare entrambe le capacità mancherebbero ancora 600 crediti. Le altre lesioni restano fuori dal calcolo.

![Con 600 crediti e il veterano ciascun obiettivo è raggiungibile da solo. Per entrambi mancano 600 crediti](grafica/dossier-triage-saldo.png)

**Pianifica le cure per un gruppo.** In **Attesa** premi **1–4** sulla fila numerica o sul tastierino, oppure fai clic su un nome. Ogni pressione o clic alterna **INCLUSO** ed **ESCLUSO** per quell’agente. Restano visibili tutti i prezzi individuali. Solo gli agenti inclusi contribuiscono ai totali separati e congiunti. Premi **0** o fai clic su **Tutti** per includere di nuovo l’intera squadra. I posti vacanti vengono ignorati.

Per esempio, con 1.500 crediti premi **1** e **4** per valutare insieme il 02 e il 03. **2 SU 4** indica che il preventivo comprende due agenti su quattro. Ripristinare il passo di entrambi oggi costerebbe 900 crediti e ne lascerebbe 600. Per azzerare la penalità al danno servirebbero 1.800 crediti oggi oppure 1.200 dopo una vittoria normale. La cura congiunta costerebbe 2.700 crediti oggi, 1.200 dopo una vittoria normale o 600 con il veterano di Supporto.

Premi **V** per regolare il limite fra le proposte e ancora **V** per ritrovare lo stesso gruppo. Il filtro riguarda solo la previsione. Conserva le offerte di cura, la bozza aperta e le assegnazioni di missione. Uscendo dal confronto si torna alla squadra completa.

![Previsione per il 02 e il 03. Per il passo avanzano 600 crediti oggi, per il danno ne mancano 300](grafica/dossier-triage-gruppo.png)

**Mantieni le esclusioni quando il gruppo costa troppo.** In **Attesa** scegli gli agenti, l’obiettivo e lo scenario da confrontare. **G** considera solo gli agenti contrassegnati come **INCLUSO**. Premi **G** o fai clic su **RIDUCI** per tenere il maggior numero di agenti entro il limite. A parità di numero la clinica preferisce il costo minore, poi i numeri di agente più bassi. **M** continua a cercare fra tutti i membri della squadra.

Nell’esempio sopra, curare oggi entrambe le penalità per il 02 e il 03 costerebbe 2.700 crediti. Con un limite di 1.500, **G RIDUCI A 1/2** mantiene il 03 per 900 crediti e ne lascia 600. Il 04 resta escluso anche se non richiede cure.

**GRUPPO OK** indica che il gruppo rientra nel limite. **FUORI BUDGET** significa che il limite è insufficiente per ciascuno degli agenti scelti. **GRUPPO VUOTO** indica che hai escluso tutti. In questi tre casi **G** lascia invariata la selezione. Il comando interviene solo sulla previsione. Puoi sempre modificare il gruppo con **1–4** o ripristinare tutti con **0**.

![Dopo G resta solo il 03 per 900 crediti. Il pulsante M propone ancora due agenti sull’intera squadra](grafica/dossier-triage-ridotto.png)

**Rivaluta un gruppo in un altro scenario.** In **Attesa** premi **Z** o fai clic su **ANNULLA** per tornare alla selezione precedente. Con **Y** o **RIPETI** ripristini quella successiva. I numeri sui pulsanti indicano quanti passi hai a disposizione in ciascuna direzione. La clinica ricorda le ultime 16 modifiche apportate con **1–4**, un clic sui nomi, **0**, **G** o **M**. Un comando che lascia invariato il gruppo non consuma un passo.

Dopo aver tenuto solo il 03 con **G**, scegli **VITTORIA** e premi **Z**. La previsione riporta il 02 accanto al 03 e mantiene selezionata **VITTORIA**. Le cure per entrambi costerebbero 1.200 crediti e ne avanzerebbero 300 sul limite di 1.500. Con **Y** puoi confrontare di nuovo il solo 03.

La clinica ricalcola il preventivo con l’obiettivo, lo scenario e il limite attuali. Puoi tornare alle proposte con **V**, cambiare il limite e riaprire la previsione senza perdere i passi. Se dopo un annullamento scegli un gruppo diverso, cancelli i passi ripetibili. La cronologia del gruppo si azzera quando esci dal confronto. La bozza delle cure, la sua cronologia e i crediti restano invariati.

![Annulla ripristina il 02 e il 03 nello scenario Vittoria, con 300 crediti residui, due passi annullabili e uno ripetibile](grafica/dossier-triage-annulla.png)

**Quanti agenti possono recuperare entrambe le capacità prima di partire?** In **Attesa**, con **OGGI** selezionato nella riga **PASSO + DANNO**, premi **M** o fai clic su **MAX OGGI**. Il pulsante indica quanti agenti al massimo potrebbero avere passo e danno contro persone senza penalità con il budget di oggi. Il calcolo considera tutta la squadra, anche chi avevi escluso. Chi ha già raggiunto entrambi gli obiettivi conta a costo zero. A parità di numero la clinica sceglie il gruppo meno costoso e, in caso di ulteriore parità, preferisce i numeri di agente più bassi.

Con 1.500 crediti, **2 SU 4** seleziona il 03 e il 04. Il 04 ha già raggiunto entrambi gli obiettivi. Una seduta di fisioterapia da 900 crediti restituirebbe il passo normale al 03 e lascerebbe 600 crediti. Con il limite a 600 rientra solo il 04. Il pulsante si illumina quando il gruppo coincide con la proposta. Dopo aver modificato il limite, premi ancora **M** per applicare la nuova proposta. Usa **1–4** per ritoccare il gruppo o **0** per includere tutti. La previsione non spende crediti e non assegna agenti alla missione.

![Max oggi include il 03 e il 04. Le cure congiunte oggi costano 900 crediti e ne lasciano 600](grafica/dossier-triage-massimo.png)

**Aspettando, ci sarebbe posto per un terzo agente?** In **Attesa** usa **← / →** o fai clic su uno scenario nella riga **PASSO + DANNO**. Il bordo si sposta e il pulsante **M** anticipa quanti agenti rientrerebbero nel limite. Il gruppo attuale rimane selezionato, così puoi leggerne il costo nelle tre colonne prima di decidere. Premi **M** o fai clic sul pulsante per applicare la proposta. Con **V** puoi tornare alle offerte e riaprire la previsione conservando scenario e gruppo. Quando esci dal confronto, la clinica ripristina **OGGI** e include di nuovo tutti.

Con gli stessi 1.500 crediti, **VITTORIA** aggiunge il 02 al gruppo. Il 03 recupererebbe naturalmente e al 02 servirebbero 1.200 crediti per le braccia. Con **SUPPORTO** rientra anche il 01. Al 01 e al 02 basterebbero 600 crediti ciascuno, lasciandone 300 per altre spese. Entrambe le stime presuppongono una vittoria senza nuove ferite. Per il Supporto occorre anche che il veterano schierato sopravviva.

![Dopo una vittoria normale il gruppo comprende il 02, il 03 e il 04. Le cure costano 1.200 crediti](grafica/dossier-triage-vittoria-max.png)

![Con il veterano di Supporto rientrano tutti e quattro gli agenti e restano 300 crediti](grafica/dossier-triage-supporto-max.png)

**Se per la prossima missione conta soprattutto la velocità?** In **Attesa**, partendo da **PASSO + DANNO**, premi **↑** per il passo o **↓** per il danno contro persone. I due tasti scorrono i tre obiettivi. Usa **← / →** per cambiare scenario. Un clic su uno dei nove totali o sul suo saldo sceglie insieme obiettivo e scenario. La cornice indica quale spesa considera la clinica. Il pulsante **M** anticipa quanti agenti possono raggiungere l’obiettivo. Premi **M** o fai clic sul pulsante per includerli.

Con 1.500 crediti, **M PASSO OGGI 3/4** seleziona il 02, il 03 e il 04. Il 02 può muoversi a velocità piena anche con le braccia ferite. Solo il 03 ha bisogno di cure per il passo. Il totale incorniciato è di 900 crediti e ne restano 600. Il preventivo congiunto mostra ancora 2.700 crediti perché comprende anche le braccia del 02.

![Passo di oggi per il 02, il 03 e il 04. Il totale evidenziato lascia 600 crediti, mentre la cura congiunta supera il limite](grafica/dossier-triage-passo-max.png)

Per **DANNO** prova **VITTORIA**. Dopo una vittoria normale senza nuove ferite, tutti e quattro potrebbero infliggere danno pieno alle persone. Curare il 02 costerebbe 1.200 crediti e ne resterebbero 300. Il 01 potrebbe ancora muoversi più lentamente. Torna a **PASSO + DANNO** per includere entrambe le penalità nel calcolo. Con **V** puoi cambiare il limite e ritrovare obiettivo, scenario e gruppo. Uscendo dal confronto si riparte dall’obiettivo congiunto. La previsione non acquista cure.

![Dopo una vittoria tutti e quattro potrebbero recuperare il danno pieno con 300 crediti residui. Il passo ha un costo separato](grafica/dossier-triage-danno-max.png)

**Quanto risparmia la squadra dopo una vittoria?** Nel triage premi **7** o fai clic su **Previsione squadra**. Leggi ogni riga da sinistra a destra per confrontare le cure complete oggi, dopo una vittoria normale e dopo una vittoria con un veterano di Supporto schierato e sopravvissuto. **GRADI** somma i gradi di trauma residui nelle cinque zone. Ogni zona guarisce separatamente. **FISIO** conta le sedute residue. La barra indica quale frazione della spesa di oggi resterebbe da pagare per quell’agente.

Con 4.500 crediti alla squadra dell’esempio ne mancano 4.800 per curare tutti oggi. Dopo una vittoria normale le cure costerebbero 5.100 crediti e ne mancherebbero 600. Con il veterano costerebbero 1.800 crediti e ne resterebbero 2.700. Le previsioni suppongono di rinviare tutte le cure, evitare nuove ferite e mantenere invariati i fondi. La colonna del Supporto è sempre ipotetica e non controlla chi partirà in missione. Un nuovo colpo può impedire il recupero della zona colpita e la salute bassa può prolungare la convalescenza.

Premi ancora **7** per tornare alle singole zone. I nomi e i tasti **1–4** aprono sempre il piano di oggi per il trauma più grave. Un clic sulle cifre lascia inattive le zone coperte dalla tabella. **D** riporta alla bozza con la sua previsione individuale, se era aperta.

![Tre colonne confrontano il costo delle cure oggi con i due possibili saldi dopo la vittoria](grafica/dossier-triage-vittoria.png)

La colonna ON mostra la richiesta del giocatore. La condizione a destra mostra se il circuito è effettivamente alimentato. Tutti i circuiti pronti vengono alimentati insieme. Per impostazione predefinita, se il costo porterebbe l’energia sotto il 10% della capacità, i circuiti entrano in attesa senza addebito e riprovano dopo 16 passi. Puoi spegnere i circuiti meno importanti per alleggerire il carico. Durante un guasto il pannello indica zero per il contributo effettivo della zona.

**Riserva regolabile.** In missione premi **B** in Innesti per passare dal 10% al 25%, poi al 50% e di nuovo al 10%. La scelta vale per il singolo agente e si azzera a fine missione. Alza la soglia per conservare energia per le armi. Anche il circuito prioritario rispetta la soglia. Con capacità 1.000, energia 270 e riserva al 25%, restano 20 unità per gli innesti. Il margine cambia subito, il consumo dal prossimo impulso. La riserva limita solo gli innesti.

**Come leggere il minimo.** In missione, sotto l’energia, **MIN** indica quante unità intere gli innesti devono lasciare disponibili. Il gioco arrotonda la riserva per eccesso. Con una capacità di 1.536, il 10% protegge 154 unità. A 161 il circuito toracico di livello 1, che ne richiede 8, resta in attesa. A 162 può attivarsi e lasciarne esattamente 154. Il limite vale anche per priorità, isolamento e impulso singolo. Se un altro dispositivo porta l’energia sotto questo minimo, la riserva diventa arancione e gli innesti restano in attesa.

![Torace in attesa con 161 unità di energia, 154 riservate e 7 disponibili per un impulso da 8](grafica/dossier-riserva.png)

**Alimentazione con il mouse.** In missione seleziona con un clic sinistro una zona in Innesti o un ramo in Moduli, poi usa i pulsanti sotto il pannello diagnostico. **P** assegna la priorità, **I** isola il circuito, **B** cambia la riserva e **S** sospende o riattiva l’alimentazione. **U** diventa disponibile durante la sospensione. I pulsanti evidenziati indicano le impostazioni attive. I pulsanti rimangono utilizzabili anche quando compare un avviso di salvataggio.

**Commutazione diretta.** In missione fai clic destro su una riga di Innesti o Moduli per selezionarla e commutare il circuito, come con **Spazio**. I rami che condividono il circuito cambiano insieme. Per esempio, spegnere Occhi toglie corrente anche al ramo neurale. Lo spegnimento è immediato e annulla priorità e isolamento della zona. La riaccensione richiede corrente al prossimo impulso utile. Il clic destro sulla figura anatomica seleziona soltanto la zona. Nel criolaboratorio il clic destro sulla riga continua ad aprire il confronto delle cure.

**Sospensione dei circuiti.** In missione apri Innesti e premi **S** per sospendere tutti i circuiti opzionali dell’agente selezionato al prossimo impulso. Puoi così risparmiare energia durante uno spostamento, rinunciando temporaneamente anche ai moduli oculari e ai bonus di movimento. Le richieste ON restano memorizzate. Puoi modificare la riserva, la priorità e l’isolamento durante la pausa. Premi di nuovo **S** per riprendere al prossimo impulso con le impostazioni correnti, nei limiti dell’energia disponibile e dello stato dei circuiti. La sospensione termina a fine missione.

**Anteprima della riattivazione.** Durante la sospensione, nell’elenco delle zone di Innesti la riga **SE RIATTIVI** mostra cosa accadrebbe premendo **S** ora. Leggi il consumo previsto rispetto alla richiesta al prossimo impulso, l’energia residua e se la zona selezionata riceverebbe corrente. Puoi provare riserve e priorità diverse prima di riattivare i circuiti. La stima usa l’energia attuale e tiene conto di guasti e recuperi in scadenza entro l’impulso. Consultarla non consuma energia.

![Circuiti sospesi con anteprima della riattivazione](grafica/dossier-sospensione.png)

**Impulso singolo.** Durante la sospensione premi **U** in Innesti per autorizzare solo il prossimo impulso. Ripeti **U** per annullarlo o premi **S** per tornare all’alimentazione continua. Per una breve occhiata al buio, isola il circuito neurale con visione notturna e prenota un impulso. I circuiti disponibili ricevono corrente per un massimo di 16 passi di simulazione. Restano valide le regole su riserva, priorità, isolamento e guasti. Se nessun circuito può essere alimentato, la richiesta scade senza addebiti né nuovi tentativi automatici.

**Isolamento temporaneo.** In missione seleziona un circuito ON in Innesti e premi **I**. Dal prossimo impulso solo quella zona e i moduli collegati potranno consumare energia. Per esempio, durante una ricognizione puoi tenere la visione notturna senza alimentare le gambe. Se il circuito è guasto o il margine è insufficiente, tutti i circuiti opzionali restano spenti. Premi **I** su un’altra zona ON per trasferire l’isolamento o sulla stessa per tornare al gruppo. Anche spegnere la zona isolata con Spazio annulla l’isolamento. Le richieste ON e la priorità restano memorizzate durante l’isolamento. Ogni agente inizia la missione in modalità gruppo.

**Anteprima energetica.** In missione apri Innesti e prova diverse combinazioni a gioco sospeso. **IMPULSO TRA** indica quanti passi mancano al prossimo controllo. Accanto a ON, `+` indica che il circuito dovrebbe ricevere energia a quel controllo, `-` che resterà spento. Se mancano 5 passi, la previsione include un circuito che termina il recupero fra 5 passi ed esclude quello che ne richiede 6. Dopo il conto alla rovescia leggi il consumo previsto e la richiesta totale, incluso lo sconto della batteria. Con 109 unità di energia e 100 di riserva, `9 / 44` indica che funzionerebbe solo il circuito prioritario e resterebbero 100 unità. L’anteprima non consuma energia. Le condizioni possono cambiare prima del prossimo impulso.

### Monitor sul campo

**Gestisci gli innesti di un compagno senza pausa.** Prendi il controllo dell’esploratore e premi **Maiusc + F1** per fissare il suo monitor. Passa a un altro agente per coprirlo. **Maiusc + F2** ora sospende o riattiva i circuiti dell’esploratore dal prossimo impulso. Quando leggi **SOSPESO**, premi **Maiusc + F3** per prenotare un solo impulso. Ripeti il comando prima della fine del conto alla rovescia per annullarlo. Se riattivi il funzionamento continuo, la prenotazione viene annullata.

Controlla il numero sul monitor. **Maiusc + F2** e **Maiusc + F3** agiscono solo sull’agente indicato. A monitor nascosto non hanno effetto. **Maiusc + F1** sullo stesso agente nasconde il monitor, su un altro lo trasferisce. Spostare o nascondere il monitor conserva gli ordini di ciascuno. I comandi delle armi continuano a seguire l’agente che controlli.

Le quattro immagini della [prova a Londra](grafica/dossier-notifica.mp4) mostrano il funzionamento normale, la sospensione, l’impulso prenotato e il ritorno in sospensione. Con 119 unità di energia e 100 di riserva, batteria toracica e circuito neurale si dividono le 19 disponibili. L’energia scende solo al momento dell’impulso. Se la riserva impedisce l’attivazione, la prenotazione scade.

![Monitor degli innesti in funzione, sospeso, con impulso prenotato e di nuovo sospeso con 100 unità residue](grafica/dossier-impulso.png)

I tasti rapidi sono attivi durante l’azione in partita singola. Come **S** e **U** nel Dossier, i comandi rispettano priorità, isolamento, convalescenza e guasti. Se l’agente muore il monitor scompare e i comandi non vengono trasferiti a un compagno. Le combinazioni con Ctrl restano al gioco originale.

Apri Innesti o Moduli in missione, scegli un agente e premi **M** o fai clic sinistro sul riquadro dell’energia in alto a destra. La lettera M si illumina. Chiudi il Dossier per vedere la previsione sul campo. Il riquadro segue un solo posto della squadra, anche se cambi l’agente controllato o consulti un altro profilo nel Dossier. Ripeti il comando sullo stesso posto per nasconderlo o su un altro per spostarlo. Scompare se l’agente manca o ha esaurito la salute. La scelta si azzera a fine missione.

![Previsione sotto una notifica e sotto il raffreddamento dell’arma](grafica/dossier-monitor.png)

- **INNESTI** indica il funzionamento normale, **SOSPESO** la sospensione e **SINGOLO** l’impulso prenotato. Il tempo in T e la barra sottile seguono i 16 passi del ciclo.
- Il rapporto confronta consumo previsto e richiesta dei circuiti pronti. **DOPO** indica l’energia che rimarrebbe. Un valore ambra segnala alimentazione parziale. Se il margine è insufficiente anche per le priorità, il consumo previsto è zero.
- **GAM, BRA, TOR, NEU, PEL** corrispondono alle cinque zone anatomiche. Il segno `+` indica alimentazione prevista e `-` una richiesta non soddisfatta. Le sigle grigie senza segno indicano zone spente o prive di innesto.
- Il monitor applica le stesse regole del prossimo impulso. Mostrare la previsione lascia invariati i comandi e l’energia. Se l’agente spara o subisce un guasto, la stima può cambiare prima dell’impulso.

### Due priorità per agente

In missione scegli un circuito ON con **P** e, se vuoi, un secondo con **2**. In alternativa seleziona la riga, poi usa il pulsante della priorità sotto la diagnostica con il clic sinistro per il primo posto e il destro per il secondo. Funziona anche in Moduli. Due rami collegati allo stesso circuito condividono il posto. La prima scelta porta il numero **1**, la seconda il **2**.

Al prossimo impulso il sistema prova prima tutti i circuiti ON pronti. Se non c’è abbastanza energia, prova la coppia, poi il primo da solo, infine il secondo da solo. Un guasto, un intervento in recupero o un circuito usurato al 100% escludono quella zona dal calcolo. Se rimane energia, viene conservata per gli altri usi. La sospensione e l’isolamento restano validi anche con due priorità. Un impulso singolo rispetta lo stesso ordine.

![Torace e neurale alimentati insieme con una riserva di 100](grafica/dossier-priorita.png)

Nell’esempio tutti i circuiti sono richiesti. Il torace di livello 3 con batteria assorbe 11 unità, il neurale di livello 3 con visione notturna ne richiede 9. La batteria risparmia un’unità sulla coppia e sei sul gruppo completo. Con capacità 1.000 e riserva al 10%, il margine è l’energia che supera 100.

| Margine | Circuiti alimentati | Consumo |
| --- | --- | ---: |
| 0–8 | Nessuno | 0 |
| 9–10 | Neurale | 9 |
| 11–18 | Torace | 11 |
| 19–38 | Torace e neurale | 19 |
| Da 39 | Tutto il gruppo | 39 |

Se vuoi mantenere il visore anche con un margine di 11, seleziona il neurale e premi **P** per scambiare le due priorità. Premi **2** sulla seconda per rimuoverla. **P** sulla prima cancella entrambe. Spegnere il primo circuito cancella entrambe le scelte, spegnere il secondo conserva la prima. Le priorità valgono per la sola missione corrente.

### Recupero e stress

I tempi T sono passi della simulazione in missione. Aprire il Dossier sospende il conteggio. Dopo l'operazione servono 64 più 32 passi per livello. Un agente può partire subito, con i bonus opzionali della zona temporaneamente sospesi. Il recupero residuo segue la persona anche in riserva. La rigenerazione dei circuiti guasti richiede da 48 a 160 passi e si azzera a inizio missione.

**Stress dei circuiti.** In missione ogni segmento sotto il livello di un innesto vale un punto di stress. La barra diventa ambra al 50% e arancione al 75%. Seleziona una zona per leggere il valore esatto. Ai livelli da 1 a 4 la soglia è rispettivamente di 12, 15, 18 e 21 punti. Quando la raggiungi, il circuito si guasta temporaneamente, aumenta l’usura e lo stress si azzera. Con 15/18 sul circuito neurale, altri tre punti disattiverebbero le ottiche alimentate. A fine missione lo stress si azzera e l’usura rimane.

Quando il danno raggiunge la salute, il motore fornisce direzione, intensità e tipo di colpo. La zona è una stima. Scariche elettriche interessano il circuito neurale, laser e fasci la pelle. Per gli altri colpi la direzione suggerisce gambe, braccia o torace. Ogni zona installata accumula stress separatamente, anche quando il potenziamento è spento. Un colpo aggiunge un punto più la gravità del danno nella zona. Un colpo elettrico sul circuito neurale installato interrompe per 16 passi anche gli altri circuiti alimentati. Il recupero postoperatorio ha priorità nella visualizzazione.

Il modello diagnostico usa pixel interi, giunti, piastre, pistoni, contatti e una linea di scansione. In missione il renderer usa le maschere corporee delle singole pose. Le nervature aumentano con il livello e gli impulsi luminosi seguono il circuito. L'impermeabile e la sagoma originale restano visibili. Il video di esempio usa una dotazione simulata e tempi accelerati.

## Anatomia e laboratorio

**V** alterna fronte, dorso e profilo. **C** passa da corazza a scheletro, muscoli e circuiti. **Z** o un clic sinistro sul modello ingrandisce la zona selezionata. Il punto di osservazione segue la selezione. Il modello si anima durante l’intervento. I riquadri colorati segnalano usura e traumi. Le cicatrici rimangono visibili anche dopo le cure.

Con il **clic destro** vicino a un punto diagnostico selezioni la zona corrispondente. In vista frontale e dorsale puoi scegliere entrambi i lati del corpo. La selezione funziona anche a 2× e annulla eventuali preventivi in attesa di conferma. In laboratorio, se la zona cambia, si apre il ramo principale della nuova zona. Se stai esaminando un ramo secondario come la colonna, un clic destro sul torace lo mantiene selezionato. I clic lontani dai punti diagnostici lasciano invariata la selezione.

**L** alterna la clinica standard e il laboratorio. Seleziona un ramo con ↑ e ↓ oppure con un clic. Usa + e − per passare tra i progetti. La posizione 0 rimuove il modulo senza rimborso. Ogni ramo ospita un solo modulo, ogni agente ha la propria configurazione. Il laboratorio è consultabile in missione. Gli acquisti e le cure richiedono il criolaboratorio alla base.

**Confronto tra moduli.** Nel laboratorio usa + o − per confrontare il consumo dell’intero circuito ogni 16 passi. Con torace di livello 1 e Cuore, selezionando Nanoriparazione vedrai `12 > 17` perché i due moduli condividono il circuito toracico. Se serve un potenziamento, l’anteprima presume il livello minimo richiesto. Il prezzo riguarda il solo modulo. Consultare l’anteprima non consuma crediti o componenti.

**Pianificare la ricerca.** Seleziona un progetto incompleto per vedere il primo prerequisito mancante, il costo totale degli stadi ancora da sviluppare fino al progetto scelto e quanti componenti mancano. Se hai già sviluppato Termografia, per ottenere Ingranditore servono ancora Notturna (3) e il progetto finale (5). Con cinque componenti in deposito ne mancano tre. Nel criolaboratorio seleziona ogni stadio separatamente e premi E, poi Invio. Per i prototipi esclusivi di un’altra fazione compare la restrizione al posto del costo di ricerca.

1. Completa la ricerca nativa di livello 1 per il circuito richiesto. Una vittoria fornisce un componente alla squadra. Ogni agente può aggiungerne fino a quattro in totale tra eliminazioni e persuasioni di membri delle fazioni principali di altri gruppi. Controlla la stima in [Carriera](DOSSIER.md).
2. Premi **E**, controlla il preventivo e conferma con **Invio**. I tre stadi costano rispettivamente 1, 3 e 5 componenti. Ogni stadio richiede il precedente. I progetti appartengono alla campagna e sono condivisi.
3. Il primo modulo di ogni ramo richiede l’innesto di livello 1, i successivi richiedono almeno il livello 2. Usa **Invio** due volte per installare o sostituire. La spesa in crediti è indicata sul pannello. Un cambio di selezione annulla il preventivo. Il circuito viene richiesto automaticamente, con almeno 32 passi di recupero.
4. **Spazio** commuta il circuito comune. Occhi e neurale condividono l’alimentazione. Torace, colonna e sangue condividono quella toracica. Gli effetti opzionali richiedono corrente. Salva la campagna per mantenere le modifiche.

| Ramo | Primo progetto | Secondo progetto | Prototipo |
| --- | --- | --- | --- |
| Gambe | Ammortizzatori, gravità del trauma dimezzata | Scatto, +12% al passo sopra metà energia | Passo felpato, sopprime le tracce grafiche |
| Braccia | Stabilizzatori, animazione del rinculo più breve | Servomotori, +8% alle automatiche contro persone | — |
| Torace | Cuore, +1 PV ogni 32 passi fino al 60% | Batteria, −20% sulla richiesta degli altri circuiti | Reattore EuroCorp, raffreddamento aggiuntivo di 0,5 punti per passo |
| Neurale | Coprocessore, −10% al costo di persuasione | Riflessi, −25% alla durata dei guasti da stress | — |
| Pelle | Piastre, −18% ai danni RAP | Isolante, −10% ai danni da fasci | Mimetismo della Chiesa, attenua la luminosità della tuta |
| Occhi | Termografia delle sagome visibili | Visione notturna | Lente centrale 2× |
| Colonna | Interfaccia, stress neurale dimezzato | Coordinazione, +5% al passo con gambe alimentate | — |
| Sangue | Nanoriparazione, −1% di usura ogni 64 passi sui circuiti recuperabili | Filtro ionico, interferenza elettrica ridotta a 8 passi | — |

La visione segue l’agente controllato direttamente e usa gli effetti OpenGL con `--vga`. La termografia evidenzia le sagome disegnate, senza rivelare unità nascoste. Passo felpato e mimetismo modificano l’aspetto visivo. Non cambiano le regole di percezione dell’IA. Il filtro ionico agisce sulle interferenze elettriche, non sui gas.

**Visore sul campo.** In missione premi **Maiusc + F10** per alternare il modulo Occhi dell’agente che controlli e la vista normale senza aprire il Dossier. Per esempio, con la lente 2× puoi controllare i fianchi e poi tornare sul bersaglio. Il monitor degli innesti può restare su un compagno. Serve un modulo Occhi installato. Tieni premuto il tasto e la visuale cambia una sola volta. F10 da solo cambia il colore degli impermeabili e Ctrl + F10 mostra o nasconde il pannello di gioco.

**Preparare un compagno.** In Innesti o Moduli seleziona l’agente e premi **O** oppure fai clic sul pulsante accanto al nome. **VISTA BASE** nasconde il filtro termico, la visione notturna o la lente 2×. Premi di nuovo O per ripristinare il visore. **IN ATTESA** indica che hai scelto il visore ma il circuito neurale non è alimentato. **VISORE ON** indica che è pronto. La visuale segue l’agente controllato. Ogni agente ricorda la propria scelta fino alla fine della missione. Il comando lascia invariati i consumi e gli altri effetti neurali.

![Tre stati del visore con il pulsante accanto al nome dell’agente](grafica/dossier-visore.png)

**Termografia e coperture.** Il visore riconosce anche le persone vive a piedi prive di una tenuta personalizzata, fra cui mercenari e poliziotti. Usa la porzione visibile dello sprite originale. Un’ombra può scurire la strada senza cancellare il calore, mentre un muro può nascondere la sagoma. Veicoli, ragni meccanici e occupanti dei mezzi restano esclusi da questo rilevamento. Il visore lascia intatti i comandi e gli indicatori del gioco.

La [prova termografica](opengl/thermal_test.inc) confronta quattro render dello stesso fotogramma prima del retino VGA. La riga `GL thermal` conta i pixel delle persone senza tenuta, compresi quelli di mercenari e polizia. Controlla che il visore li evidenzi, che i pixel esterni e l’interfaccia restino intatti e che a visore spento i segnali non cambino l’immagine.

**Ingranditore 2×.** Installa il terzo progetto del ramo Occhi su un innesto neurale di livello 2 o 3. Con il circuito alimentato, porta il dettaglio da esaminare al centro dello schermo. La [lente circolare](grafica/dossier-scope.png) raddoppia la scena visibile in entrambe le direzioni. Le quattro tacche segnano gli assi della lente. Il cursore e gli indicatori dell’interfaccia restano alla scala originale. Il retino VGA viene applicato dopo l’ingrandimento, quindi i quattro pixel di un blocco possono avere colori diversi.

Per ripetere la prova esegui `./analysis/verifica-clinica.sh all` dalla radice dopo la compilazione. Al fotogramma 180 il test legge la scena prima e dopo il passaggio ottico. In [scala-clinica.txt](opengl/prove/scala-clinica.txt) la riga `GL scope` riporta il numero di pixel ingranditi, quelli della cornice e delle tacche, quelli protetti dell’interfaccia e i campioni esclusi perché avrebbero duplicato l’interfaccia. La prova richiede zero differenze rispetto alla mappatura attesa. La cattura finale a 960 × 540 si trova in `analysis/work/scope-960x540.png`.

## Manutenzione e riabilitazione

Ogni guasto da stress aggiunge 2 punti di usura più un quarto della gravità del colpo, arrotondato per difetto. A 100 il circuito opzionale resta fuori servizio. La riparazione con **R** costa 12 crediti per punto. La nanoriparazione non riattiva un circuito arrivato a 100. Un nuovo livello nativo acquistato nel Dossier azzera l’usura della zona.

Un colpo che sottrae almeno il 15% della salute massima, dopo le riduzioni locali, aggiunge un trauma fino a tre per zona. Ogni grado alle gambe riduce il passo di 2 punti percentuali, ogni grado alle braccia riduce di 2 punti il danno contro persone. Le altre zone conservano il segno diagnostico. La guarigione dopo una vittoria segue il recupero della squadra. Una zona appena ferita non recupera in quella missione. **H** cura i traumi della zona e la convalescenza generale dell’agente per 600 crediti a grado locale e 900 per vittoria residua. Conferma con **Invio**.

**Gravità e conseguenze.** Nella lista di Innesti, una croce e da una a tre tacche sotto il nome della zona indicano il grado del trauma, anche senza un impianto. Seleziona le gambe per leggere la penalità al passo o le braccia per quella ai danni contro persone. Ogni tacca vale due punti percentuali. La penalità locale è separata dai bonus dei circuiti e dalla convalescenza. I traumi a torace, neurale e pelle hanno solo valore diagnostico.

**Confronto delle cure.** Nel criolaboratorio apri Innesti e premi **Q** per confrontare un grado di terapia locale (**T**), una seduta di fisioterapia (**F**) e la cura completa della zona selezionata e della convalescenza (**H**). Ogni riga indica il costo, i punti percentuali recuperati sul passo e sui danni e i crediti residui o mancanti. Con un trauma di grado 3 alle gambe e due vittorie di convalescenza, un agente senza specializzazioni può recuperare 2 punti per 600 crediti, 6 per 900 o tutti e 18 per 3.600. Aprire il confronto annulla il preventivo in corso. **Invio** è disabilitato durante il confronto. Scegli una cura per aprire il preventivo o premi di nuovo **Q** per tornare indietro.

**Comandi con il mouse.** Fai clic destro su una zona nell’elenco Innesti o su un ramo in Moduli per confrontare le cure di quella parte del corpo. Un clic sinistro su una riga evidenziata apre il preventivo. Gli spazi fra le righe delle cure, delle zone e dei moduli lasciano invariati la selezione e il preventivo. Se la cura è superflua o mancano i crediti, il confronto resta aperto. Solo **Invio** sul preventivo autorizza il pagamento.

![Confronto delle cure per un agente con trauma alle gambe](grafica/dossier-confronto-cure.png)

**Piano di cura personalizzato.** Nel criolaboratorio scegli una zona in Innesti o un ramo in Moduli. Premi **P** oppure fai clic su **Piano cure** nel confronto. Il preventivo parte vuoto. Con **1** scegli quanti gradi di trauma locale trattare e con **2** quante sedute di fisioterapia fare. Superato il massimo, ciascun tasto riparte da zero. Puoi anche fare clic sui pulsanti **−** e **+** di ogni riga.

Con 2.400 crediti puoi curare due gradi di trauma alle gambe e fare una seduta per 2.100. Un agente ordinario recupera 10 punti percentuali di velocità e restano 300 crediti. **Invio** paga entrambe le voci in una sola operazione. Se il piano è vuoto o mancano i fondi, puoi continuare a modificarlo. Premi ancora **P** o cambia agente o zona per annullare. In missione **P** mantiene la priorità energetica.

![Preventivo combinato per due gradi di trauma alle gambe e una seduta di fisioterapia](grafica/dossier-piano-cure.png)

**Scegli l’obiettivo delle cure.** Con il piano aperto, premi **3** per recuperare velocità di movimento oppure **4** per ripristinare il danno inflitto alle persone. Puoi anche fare clic su **PASSO** o **DANNO**. Il numero sul pulsante è il massimo recuperabile con i crediti disponibili per la zona selezionata. Il pulsante viola indica che il preventivo coincide con la proposta. Se vedi due trattini, nessuna cura entro il budget migliora quel valore. In questo caso il piano resta invariato.

Con 1.500 crediti, un trauma di grado 3 alle braccia e due vittorie di convalescenza residue, un agente ordinario può recuperare 6 punti di velocità con una seduta da 900 crediti oppure 4 punti di danno curando due gradi per 1.200 crediti. Ogni proposta sostituisce le due quantità. Puoi ancora modificarle con **1** e **2** prima di pagare con **Invio**.

![Con 1.500 crediti, in alto la proposta per il passo e in basso quella per il danno](grafica/dossier-obiettivi-cure.png)

**Conserva crediti per il resto della squadra.** Premi **5** per abbassare il limite di spesa, **6** per alzarlo o **B** per rimuoverlo. Puoi anche fare clic con il tasto sinistro sui tre pulsanti accanto a **LIMITE**. A ogni pressione scorri solo i totali raggiungibili con le cure disponibili. **RISERVA** indica quanti crediti ti resteranno come minimo dopo l’acquisto. Il limite si azzera quando apri un nuovo piano, salvo quando lo trasferisci tramite una proposta del triage. In missione **B** mantiene la sua funzione di gestione dell’energia.

Quando cambi il limite, le proposte si aggiornano e le quantità che hai scelto restano invariate. Se superi il limite, la clinica indica di quanto e blocca il pagamento. Con 2.400 crediti, abbassa il limite a 1.500 e premi **3**. Il nuovo piano restituisce 8 punti di velocità e lascia 900 crediti per altre necessità. Premi **Invio** per pagare.

![In alto il piano da 2.100 crediti supera il limite di 600. In basso il piano aggiornato lascia 900 crediti](grafica/dossier-limite-cure.png)

A parità di recupero il piano preferisce la spesa minore. Se anche il prezzo coincide, privilegia la cura locale perché un nuovo trauma può interrompere la guarigione di quella zona. Per un Infiltratore veterano con tre gradi alle gambe e due vittorie residue, due sedute e tre gradi di cura locale danno entrambi 6 punti di passo e costano entrambi 1.800 crediti. In questo caso **3** propone di curare le gambe.

La terapia locale migliora il passo solo sulle gambe e il danno solo sulle braccia. La fisioterapia può migliorare il passo da ogni zona. Un obiettivo non aggiunge una spesa per l’altro. Per combinare le due cure puoi rifinire la proposta a mano. Il piano si chiude con **P** e non modifica i comandi di alimentazione in missione.

**Curare subito o aspettare una vittoria?** Premi **7** o fai clic su **Previsione** nel piano di cura. La tabella confronta l’attesa (**ATTENDI**) con il pagamento delle cure selezionate (**PIANO**). L’ipotesi è una vittoria senza nuove ferite. L’ultima colonna indica quanto costerebbe completare le cure della zona selezionata e la convalescenza dopo quella vittoria. La spesa di oggi resta separata, in basso. Modifica le quantità per aggiornare il confronto. Premi di nuovo **7** per tornare all’elenco delle zone o dei moduli.

Una vittoria normale riduce di un grado i traumi preesistenti e di un passo la convalescenza. Con un veterano di Supporto schierato e sopravvissuto, la riduzione sale a due per entrambi. Un nuovo trauma impedisce alla zona colpita di guarire in quella vittoria. Concludere la missione a metà salute o meno può prolungare la convalescenza. Con trauma di grado 3 alle gambe e due passi residui, se aspetti restano 2.100 crediti di cure dopo una vittoria normale. Spendendo oggi 1.500 crediti recuperi otto punti di velocità per la prossima missione. Resterebbero da spendere 600 crediti dopo una vittoria normale o zero con il veterano di Supporto.

![La clinica confronta l’attesa e il piano da 1.500 crediti dopo una vittoria con e senza un veterano di Supporto superstite](grafica/dossier-previsione-cure.png)

**Annullare una modifica al piano.** Premi **8** per tornare alla scelta precedente o **9** per ripeterla. Puoi usare anche il tastierino numerico o i pulsanti in basso a sinistra. I numeri accanto a **ANNULLA** e **RIPETI** indicano quanti passi hai a disposizione. La clinica conserva le ultime 16 modifiche a quantità e limite. Se scegli **Passo** o **Danno**, puoi annullare in un solo passo tutte le variazioni della proposta.

La previsione resta aperta e si aggiorna mentre torni sui tuoi passi. Se ripristini un totale di 2.100 crediti con un limite di 1.500, il pagamento resta bloccato. Una modifica diversa cancella i passi che potevi ripetere. **P** scarta tutto il piano. La cronologia termina alla chiusura del piano o al pagamento con **Invio**. Non viene salvata e non permette di annullare una cura già pagata.

![Piano ripristinato con due modifiche ripetibili e 600 crediti oltre il limite](grafica/dossier-cronologia-cure.png)

Ogni grado selezionato costa 600 crediti e ogni seduta 900. Le quantità massime corrispondono al trauma della zona e alle vittorie di convalescenza residue. Con **Q** puoi tornare al confronto e scartare la selezione. I pulsanti del mouse si fermano agli estremi e non autorizzano la spesa. Al momento del pagamento il gioco ricontrolla agente, zona, diagnosi e fondi. Usura, cicatrici, moduli e altre zone restano invariati. Solo gli effetti delle cure confermate entrano nel normale salvataggio della carriera.

La [prova del Dossier](opengl/prove/dossier.txt) combina cinque zone, due profili di esperienza e tutte le quantità ammesse per traumi da zero a tre e convalescenze da zero a due vittorie. Verifica anche 6.000 combinazioni dei due obiettivi e di 25 saldi, da 0 a 3.600 crediti, comprese le soglie di prezzo e il credito immediatamente inferiore. Altri 2.640 casi incrociano i due obiettivi con i limiti di spesa. I tasti saltano le soglie irraggiungibili, per esempio da 3.600 a 3.000 se mancano combinazioni da 3.300. Per ciascuno dei 600 preventivi la prova controlla le quattro righe della previsione, per un totale di 2.400 casi. Verifica il recupero ordinario e quello con il veterano anche a fine missione, compresa la riserva. Inoltre simula clic ai bordi, annullamento, diagnosi modificata e pagamento. Lo stesso piano da 2.100 crediti resta aperto con 2.099 e viene eseguito una sola volta con il saldo esatto.

Con `./analysis/verifica-clinica.sh all` la [verifica grafica](opengl/prove/scala-clinica.txt) confronta anche nove pannelli delle cure a 640 × 360 prima dell’ingrandimento. Controlla i dodici pulsanti, le selezioni in viola e i confini della tabella. Verifica che la modifica di una quantità aggiorni le due righe PIANO lasciando intatte le righe ATTENDI e che la guida resti visibile. Dopo due annullamenti confronta il preventivo ripristinato con il precedente al singolo pixel e controlla che entrambi i pulsanti della cronologia siano attivi. Per il triage verifica 3.072 combinazioni di lesioni e convalescenza, comprese le cinque zone al grado massimo. Controlla le 60 tacche dei traumi, i posti vuoti, la parità fra due zone e il blocco della spesa. Per entrambe le ipotesi di vittoria verifica tutte le diagnosi, per un totale di 6.144 proiezioni. Confronta i risultati con il recupero a fine missione, anche per gli agenti in riserva, e legge cifre, segni e barre di costo dai fotogrammi del gioco. Altri 300 confronti verificano le priorità su quattro posti, le parità e le differenze fra Infiltratori e altri agenti. Il controllo grafico legge le proposte con e senza limite. Su 1.200 proposte il confronto verifica le penalità prima e dopo la cura e la spesa minima utile. Controlla anche che una casella disattivata lasci intatti bozza e saldo. La prova grafica legge quantità, prezzi, penalità e barre bicolori delle otto caselle alle tre risoluzioni con limiti di 1.500, 900 e 600 crediti. Altre 1.950 combinazioni verificano le soglie del limite di prova in entrambe le direzioni, con e senza il vantaggio degli Infiltratori veterani.

La prova di **ZERO** confronta 300 scelte di squadra con un calcolo indipendente. Quella di **Attesa** verifica 144 prezzi per le singole penalità, legge nove cifre di spesa con le relative barre nel gioco e controlla che la previsione conservi bozza, limite e selezione. Altri 900 controlli riguardano totali e limiti di squadra. La prova confronta la previsione con il recupero effettivo dopo entrambi i tipi di vittoria. Alle tre risoluzioni legge i dodici saldi con segno dei due esempi, compresi quelli a zero. La prova del filtro esamina i 16 gruppi possibili con fila numerica, tastierino e mouse. Verifica 288 totali e controlla che i prezzi individuali restino invariati. Per il preventivo congiunto la prova confronta 864 calcoli indipendenti, comprese le spese a saldo zero e il massimo dei crediti. Il controllo a video legge tre prezzi e tre saldi con segno in ciascuna delle tre immagini. Per **MAX OGGI** la prova confronta la proposta con tutti i sottoinsiemi di 625 squadre a nove limiti di spesa. Comprende posti vacanti, parità, agenti che non richiedono cure, tastiera e mouse. La prova degli scenari verifica 15 limiti di spesa per ciascuna delle tre ipotesi. Legge il bordo evidenziato, il gruppo, i prezzi e i saldi alle tre risoluzioni. La prova di un solo obiettivo confronta 11.250 combinazioni di squadra, limite e obiettivo con tutti i sottoinsiemi possibili. Controlla i sei totali separati con il mouse, il cambio di obiettivo con la tastiera e i nove riquadri con prezzi e saldi a tre risoluzioni. La prova di **G** confronta 2.160 casi su 16 selezioni, 15 limiti di spesa, tre obiettivi e tre scenari. Verifica i quattro stati del pulsante, compresi il gruppo vuoto e quello in cui nessun agente rientra nel limite.

La prova della cronologia del gruppo esegue 41 modifiche, verifica i due estremi della cronologia di 16 passi e ripristina una coppia con un limite di spesa diverso. Controlla testi, colori, contatori e bordi dei pulsanti alle tre risoluzioni.

**Fisioterapia.** Nel criolaboratorio apri Innesti e premi **F**. Il preventivo mostra le vittorie di convalescenza prima e dopo la seduta e il guadagno sul passo. **Invio** sottrae una vittoria per 900 crediti. Recuperi sei punti percentuali di passo, tre per un veterano di Infiltrazione. I traumi locali restano invariati. Puoi così curare la convalescenza anche se vuoi rimandare la terapia della zona selezionata.

![Preventivo della fisioterapia nel criolaboratorio](grafica/dossier-fisioterapia.png)

**Terapia mirata.** Nel criolaboratorio, apri Innesti e seleziona la zona. **T** mostra il grado di trauma prima e dopo il trattamento. **Invio** rimuove un solo grado per 600 crediti. Puoi così recuperare due punti percentuali di passo alle gambe o di danno alle braccia, lasciando invariati convalescenza generale, cicatrici e usura. Le frecce annullano il preventivo. Con **H** resta disponibile la terapia completa della zona e della convalescenza.

## Dati e verifiche

Il salvataggio della campagna mantiene il formato del gioco. Il formato SWID002 ha aggiunto alla versione SWID001 le cinque durate di recupero e le richieste di alimentazione per ciascun agente. Il formato SWID003 estende questi dati con le configurazioni delle armi. SWID004 aggiunge la convalescenza e SWID005 conserva laboratorio, moduli, traumi, cicatrici e usura. Prima del primo salvataggio conserva una copia per le versioni precedenti. Le vecchie carriere SWID001 si caricano con i potenziamenti spenti. Stress, guasti e alimentazione istantanea sono transitori.

Se dopo il caricamento il Dossier segnala `DATI CARRIERA NON DISPONIBILI`, conserva lo slot originale. La campagna base può caricarsi anche quando il file complementare non supera i controlli. Progetti sconosciuti, ricerche prive di prerequisiti o più di 9.999 componenti invalidano il file. In questo caso il Dossier parte con i dati di carriera azzerati. Prima di sovrascrivere lo slot, ripristina la campagna e il relativo file `.agents-<slot>` dalla stessa copia di sicurezza.

[Simulazione](opengl/cyber.inc) · [Disegno e interfaccia](opengl/cyber_ui.inc) · [Shader](opengl/cyber_shader.inc) · [Prove](opengl/cyber_test.inc) · [Risultati](opengl/prove/dossier.txt) · [Confronti degli sprite](opengl/prove/cyber.txt)

La prova delle priorità usa le 20 coppie ordinate dei cinque circuiti e 46 margini da 0 a 45, con e senza batteria. Per ciascuno dei 1.840 casi confronta previsione, circuiti effettivamente alimentati e addebito. Prova anche guasti, recupero, isolamento, sospensione e impulso singolo.

La riga `GL cyber quick visor` documenta la prova degli eventi di tastiera simulati per tutti e tre i moduli Occhi, anche con un compagno selezionato nel Dossier e con il neurale senza alimentazione. Per provare laboratorio, visori, migrazione e resa VGA usa `./analysis/verifica-clinica.sh 1280x720`. Usa `./analysis/verifica-clinica.sh all` per confrontare la clinica e l’officina a tutte e tre le risoluzioni. Il [controllo della scala](verifica-scala-clinica.py) esclude il bordo nero della finestra più piccola e verifica che ogni pixel del pannello si ripeta esattamente in blocchi da 2 × 2 e 3 × 3. Per rigenerare la galleria usa `./analysis/cattura-dossier.sh`. Le prove usano un deposito isolato, un profilo temporaneo e una missione a finestra nascosta. Per verificare i confini delle maschere usa `SWFX_VGA_TEST=1 ./analysis/verifica-gl.sh 1280x720 innesti`.
