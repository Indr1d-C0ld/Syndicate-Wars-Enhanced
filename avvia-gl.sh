#!/bin/bash
set -eu
cd "$(dirname "$0")"
export SWFX_RENDERER=gl
unset SWFX_GL_VGA SWFX_GL_BUILDINGS SWFX_GL_AA SWFX_GL_SSAA SWFX_GL_PACK SWFX_GL_AF SWFX_GL_LIGHTING SWFX_GL_ACTORS SWFX_GL_SHAPES SWFX_GL_CARS SWFX_GL_FX SWFX_CITY
args=()
while (($#)); do
    case "$1" in
        --vga) export SWFX_GL_VGA=1; shift; set -- --effetti --hd --aa "$@"; continue ;;
        --ambiente) export SWFX_CITY=1; shift; set -- --effetti --hd "$@"; continue ;;
        --terreno) export SWFX_RENDERER=terrain ;;
        --edifici) export SWFX_RENDERER=terrain SWFX_GL_BUILDINGS=1 ;;
        --hd|--texture=*)
            export SWFX_RENDERER=terrain SWFX_GL_BUILDINGS=1 SWFX_GL_SSAA=1
            name=neon; if [[ $1 != --hd ]]; then name=${1#*=}; fi
            [[ $name =~ ^[a-zA-Z0-9_-]+$ ]] || { echo "Nome mod non valido" >&2; exit 2; }
            export SWFX_GL_PACK="$PWD/mods/$name"
            [[ -f $SWFX_GL_PACK/materiali.txt ]] || { echo "Mod mancante in $SWFX_GL_PACK" >&2; exit 2; } ;;
        --af=1|--af=2|--af=4|--af=8|--af=16) export SWFX_GL_AF=${1#*=} ;;
        --af=*) echo "Valori AF ammessi 1, 2, 4, 8, 16" >&2; exit 2 ;;
        --effetti|--veicoli|--sagome|--sprite|--sprite=*)
            if [[ $1 == --effetti ]]; then export SWFX_GL_FX=1 SWFX_GL_LIGHTING=1; fi
            if [[ $1 == --veicoli || $1 == --effetti ]]; then export SWFX_GL_CARS=1; fi
            if [[ $1 == --sagome || $1 == --veicoli || $1 == --effetti ]]; then export SWFX_GL_SHAPES=1; fi
            name=metro; if [[ $1 == --sprite=* ]]; then name=${1#*=}; fi
            [[ $name =~ ^[a-zA-Z0-9_-]+$ ]] || { echo "Nome mod non valido" >&2; exit 2; }
            export SWFX_GL_ACTORS="$PWD/mods/$name" SWFX_RENDERER=terrain SWFX_GL_SSAA=1 SWFX_GL_BUILDINGS=1
            [[ -f $SWFX_GL_ACTORS/sprite.txt ]] || { echo "Manca $SWFX_GL_ACTORS/sprite.txt" >&2; exit 2; } ;;
        --illuminazione) export SWFX_RENDERER=terrain SWFX_GL_BUILDINGS=1 SWFX_GL_SSAA=1 SWFX_GL_LIGHTING=1 ;;
        --ssaa) export SWFX_RENDERER=terrain SWFX_GL_BUILDINGS=1 SWFX_GL_SSAA=1 ;;
        --aa) export SWFX_GL_AA=1 ;;
        --help)
            echo "Uso: ./avvia-gl.sh [--verifica] [--terreno|--edifici|--ssaa|--hd|--texture=nome] [--sprite[=nome]|--sagome|--veicoli|--effetti|--ambiente|--vga] [--illuminazione] [--af=8] [--aa] [opzioni panoramiche]"
            echo "Con --verifica --vga --ambiente controlli anche le immagini dei pacchetti selezionati."
            echo "Maiusc + F9 apre il Dossier in partita singola. Tab avanza di una scheda e Maiusc + Tab torna indietro."
            echo "In missione Maiusc + F1 fissa o sposta il monitor degli innesti. Ripeti sullo stesso agente per nasconderlo."
            echo "Per l'agente sul monitor Maiusc + F2 sospende o riattiva i circuiti. In sospensione Maiusc + F3 prenota o annulla un impulso."
            echo "Maiusc + F4 mostra o nasconde colpi, calore e raffica prevista dell'arma in mano."
            echo "In missione Maiusc + F5 raffredda l'arma in mano dal 60%. Maiusc + F6 ricarica o cambia la coda durante il raffreddamento."
            echo "In missione Maiusc + F10 alterna visore e vista base per l'agente controllato. In Innesti o Moduli usa O per quello selezionato."
            echo "In singolo con --ambiente, i passanti reagiscono automaticamente ai colpi ravvicinati e agli incendi stradali."
            echo "Anche con il monitor incendi spento, chi fugge da un pericolo diretto può allertare fino a due passanti che lo vedono."
            echo "Due o tre passanti possono restare insieme e cercarsi dopo la fuga. Chi vede morire un compagno può ricordare il luogo."
            echo "Ogni passante può ricordare due zone di pericolo e aggirarle anche dopo la fuga."
            echo "Il prudente cerca riparo e l'impulsivo prende le distanze. L'esitante può fermarsi e il solidale può rallentare per i feriti."
            echo "In singolo con --ambiente, Ctrl + Maiusc + F alterna FUOCO, URGENZE e monitor spento anche senza guida."
            echo "Il disco corallo conta i turni fino allo spegnimento. URGENZE nasconde solo i dischi con più di 12 turni residui."
            echo "La targhetta ambra conta i turni fino alla possibile accensione. Due barre chiare ai lati segnalano un impianto carico."
            echo "La spunta turchese dura 12 turni dopo lo spegnimento. Il trattino ambra segnala macerie."
            echo "Con la guida, ORDINI e STIME indicano gli agenti i cui percorsi attraversano celle a rischio nei prossimi 12 turni."
            echo "Con --ambiente, Maiusc + F7 mostra o nasconde il percorso tattico tra brecce, incendi e detriti solidi. F7 da solo ripristina lo zoom."
            echo "Con --ambiente, Ctrl + F7 mostra le deviazioni di tutta la squadra con mete numerate. Ripeti per nasconderle."
            echo "In entrambe le guide, due barre ambra dietro la freccia segnalano macerie che rallentano il passo."
            echo "A guida attiva, Ctrl + Maiusc + F7 cerca un altro varco o cambia lato attorno al fuoco o a un ostacolo solido senza cambiare meta."
            echo "Con la guida di squadra, Ctrl + Maiusc + 1–4 chiede una deviazione all'agente indicato senza cambiare selezione. Funziona anche sul tastierino."
            echo "Sotto i monitor confronta le distanze in unità di mappa. T indica la variazione del tempo stimato tenendo conto delle macerie."
            echo "Ctrl + Maiusc + 9 confronta due vie per il singolo agente o la squadra senza cambiare strada. Funziona anche sul tastierino."
            echo "Ctrl + Maiusc + R alterna nelle stime la distanza totale (U) e quella sulle macerie (M). Chiudi la guida per tornare a U."
            echo "Con la guida di squadra, dopo il confronto premi Ctrl + Maiusc + 8 per scorrere le deviazioni sulla strada senza cambiare agente."
            echo "Ctrl + Maiusc + 6 evidenzia il maggior risparmio percentuale senza aumentare la coda al varco. Non impartisce ordini."
            echo "Ctrl + Maiusc + 5 evidenzia la stima che evita più compagni al varco, anche con una strada più lunga. Nessun ordine."
            echo "Ctrl + Maiusc + meno ricontrolla i varchi per il solo agente incorniciato. Cambia strada solo se evita compagni, anche se impiega più tempo."
            echo "Nella guida di squadra Ctrl + Maiusc + M evidenzia chi evita più macerie senza aumentare la coda al varco. Mostra M senza dare ordini."
            echo "Con una stima valida, Ctrl + Maiusc + più (anche = o + del tastierino) ricontrolla la via dell'agente incorniciato o del singolo controllato."
            echo "L'agente cambia strada solo se percorre meno unità sulle macerie senza aumentare la coda al varco, anche se impiega più tempo."
            echo "Accanto a IN CODA leggi la richiesta in attesa. In ordine di priorità trovi ALTERNATIVA, MENO CODA, MENO DETRITI, MENO TEMPO e STIMA."
            echo "Ctrl + Maiusc + Backspace ritira solo le ricerche ancora in coda, per l’agente controllato nella guida singola o per tutti nella guida di squadra."
            echo "Con Maiusc + F7 i punti chiari mostrano la deviazione stimata. Le frecce ciano restano sul percorso attivo."
            echo "Anche con 64 indicatori attivi, i punti della proposta possono usare lo spazio libero dopo gli effetti di scena."
            echo "Sulla deviazione un anello ambra avvisa delle macerie in arrivo. Un disco pieno indica il tratto rallentato."
            echo "Durante la stima ORA segnala una variazione del tempo, dell'affollamento ai varchi o, nella vista M, della distanza sulle macerie."
            echo "V confronta i compagni diretti al varco attuale e al secondo. In ciano il secondo è più libero, in arancione è più affollato."
            echo "La meta del compagno in esame ha il numero scuro su fondo avorio. Il bordo conserva il colore del percorso."
            echo "Ctrl + Maiusc + 7 cerca una via più rapida solo per il compagno con il numero incorniciato. Evita i varchi più affollati."
            echo "Ctrl + Maiusc + 0 cerca una via più rapida per il singolo o la squadra. CODA 0>1 segnala un varco già scelto da un compagno."
            echo "Apri Equipaggiamento per le armi e il criolaboratorio per gli innesti."
            echo "In Innesti o Moduli premi D per il triage del criolaboratorio. Usa 1–4 per la zona più grave o fai clic su un trauma."
            echo "Nella tabella dei traumi del triage usa 5 per il passo e 6 per il danno. La proposta migliore conserva il limite del piano."
            echo "Nel triage premi 7 per confrontare le cure di oggi con la spesa dopo una vittoria normale o con un veterano di Supporto."
            echo "Con 8 nel triage confronti le cure per ogni agente. Scegli la colonna con le frecce e il paziente con 1–4, oppure fai clic sulla proposta."
            echo "Nel confronto premi V per confrontare il costo di azzerare ogni penalità oggi o dopo una vittoria. V torna alle proposte."
            echo "In Attesa, SQUADRA CR somma le cure per il passo o per il danno. SALDO BUDGET mostra quanto avanza o manca per ciascuna colonna."
            echo "In Attesa, 1–4 o un clic sul nome includono o escludono un agente dai totali. Premi 0 per ripristinare tutti."
            echo "La riga PASSO + DANNO indica costo congiunto e saldo per gli agenti inclusi, con un solo budget per scenario."
            echo "In Attesa, su/giù sceglie passo, danno o entrambi. Sinistra/destra cambia scenario. Puoi anche fare clic su uno dei nove totali."
            echo "M o clic sul pulsante M seleziona il gruppo più numeroso che può raggiungere l’obiettivo entro il limite nello scenario scelto. Nessun addebito."
            echo "G o clic su Riduci considera solo gli agenti inclusi. Se nessuno rientra nel limite, conserva il gruppo per provare un altro scenario."
            echo "In Attesa, Z annulla e Y ripete fino a 16 modifiche del gruppo. Restano attivi lo scenario, l’obiettivo e il limite attuali."
            echo "Solo nel confronto usa 9 o OBIETTIVO per alternare il recupero massimo e la penalità zero al costo più basso."
            echo "In ciano vedi il recupero, in arancione la penalità residua. MINIMO indica il primo prezzo utile per quella voce."
            echo "Nel confronto usa - e + per provare un limite di spesa più basso. B ripristina quello di partenza. D conserva la bozza originale."
            echo "Nel criolaboratorio premi P in Innesti per il piano di cura. 3 privilegia il passo e 4 il danno entro il budget. Invio paga."
            echo "Nel piano di cura usa 5 e 6 per abbassare o alzare il limite di spesa e B per rimuoverlo. Ripeti 3 o 4 per aggiornare il piano."
            echo "Con 7 confronta le cure residue dopo una vittoria se aspetti o se paghi il piano oggi. Ripeti 7 per tornare all’elenco."
            echo "Con 8 annulli e con 9 ripeti le ultime 16 modifiche del piano. P scarta il piano. Le cure già pagate restano definitive."
            echo "--ambiente abilita perforazioni locali, varchi pedonali, reazioni dei difensori, navigazione attraverso le brecce, aggiramenti coordinati, rimbalzi, schegge, usura dei veicoli, incendi tra vani, esplosioni degli impianti, proiezione degli arredi, crolli da calore, urti dei detriti, ingombri temporanei, incendi ed esplosioni dei veicoli e fuga dei civili in partita singola. Include --effetti e --hd."
            echo "--effetti include veicoli, illuminazione ed effetti dinamici. --veicoli include sagome e materiali dei mezzi."
            echo "--sagome include Metro, impermeabili HD, innesti individuali e cittadini HD."
            echo "--sprite carica mods/metro per personaggi e veicoli. Include SSAA. Con --aa attenua anche i bordi delle sagome."
            echo "--illuminazione aggiunge luci colorate, bagliori e ombre morbide. Include SSAA."
            echo "--vga attiva 256 colori sulla scena, sprite, armi, riflessi e scintille. Include --effetti --hd --aa."
            echo "--hd attiva la mod neon e SSAA. --texture=nome carica mods/nome. --af imposta il filtro anisotropico della mod (1, 2, 4, 8, 16)."
            echo "--ssaa include terreno ed edifici con quattro campioni per pixel (2×2)."
            echo "--edifici include il terreno. --aa attenua le scalettature della scena."
            exec ./avvia-wide.sh --help ;;
        --|-[a-zA-Z]*) args+=("$@"); break ;;
        *) args+=("$1") ;;
    esac
    shift
done
exec ./avvia-wide.sh "${args[@]}"
