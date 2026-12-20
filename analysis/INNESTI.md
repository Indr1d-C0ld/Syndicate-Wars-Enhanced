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

La colonna ON mostra la richiesta del giocatore. La condizione a destra mostra se il circuito è effettivamente alimentato. Tutti i circuiti pronti vengono alimentati insieme. Se il costo porterebbe l'energia sotto il 10% della capacità, entrano in attesa senza addebito e riprovano dopo 16 passi. Puoi spegnere i circuiti meno importanti per alleggerire il carico. Il totale indicato è la richiesta a regime.

I tempi T sono passi della simulazione in missione. Aprire il Dossier sospende il conteggio. Dopo l'operazione servono 64 più 32 passi per livello. Un agente può partire subito, con i bonus opzionali della zona temporaneamente sospesi. Il recupero residuo segue la persona anche in riserva. La rigenerazione dei circuiti guasti richiede da 48 a 160 passi e si azzera a inizio missione.

Quando il danno raggiunge la salute, il motore fornisce direzione, intensità e tipo di colpo. La zona è una stima. Scariche elettriche interessano il circuito neurale, laser e fasci la pelle. Per gli altri colpi la direzione suggerisce gambe, braccia o torace. Ogni zona installata accumula stress separatamente. La soglia aumenta con il livello. Al superamento della soglia il solo circuito interessato si spegne e lampeggia in rosso. Il recupero postoperatorio ha priorità nella visualizzazione.

Il modello diagnostico usa pixel interi, giunti, piastre, pistoni, contatti e una linea di scansione. In missione il renderer usa le maschere corporee delle singole pose. Le nervature aumentano con il livello e gli impulsi luminosi seguono il circuito. L'impermeabile e la sagoma originale restano visibili. Il video di esempio usa una dotazione simulata e tempi accelerati.

## Dati e verifiche

Il salvataggio della campagna mantiene il formato del gioco. Il formato SWID002 ha aggiunto alla versione SWID001 le cinque durate di recupero e le richieste di alimentazione per ciascun agente. Il formato SWID003 estende questi dati con le configurazioni delle armi. Le vecchie carriere SWID001 si caricano con i potenziamenti spenti. Stress, guasti e alimentazione istantanea sono transitori.

[Simulazione](opengl/cyber.inc) · [Disegno e interfaccia](opengl/cyber_ui.inc) · [Shader](opengl/cyber_shader.inc) · [Prove](opengl/cyber_test.inc) · [Risultati](opengl/prove/dossier.txt) · [Confronti degli sprite](opengl/prove/cyber.txt)

Per ripetere la verifica usa `./analysis/cattura-dossier.sh`. Le prove usano un deposito isolato, un profilo temporaneo e una missione a finestra nascosta. Per verificare i confini delle maschere usa `SWFX_VGA_TEST=1 ./analysis/verifica-gl.sh 1280x720 innesti`.
