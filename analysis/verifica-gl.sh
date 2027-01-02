#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
mode=${1:-1280x720}
case "$mode" in 960x540|1280x720|1920x1080) ;; *) exit 2 ;; esac
profile=${2:-terreno}
mission=1
unset SWFX_AIM_TEST SWFX_SKID_TEST SWFX_BRACE_TEST SWFX_PRESSURE_TEST SWFX_BALLISTIC_TEST SWFX_HANDLE_TEST SWFX_STEP_TEST SWFX_REACTION_TEST SWFX_IDLE_TEST SWFX_REMNANT_TEST SWFX_LIMB_TEST SWFX_WEAR_TEST SWFX_RUN_TEST SWFX_COMBAT_TEST SWFX_FLASH_TEST SWFX_DEMOLITION SWFX_BREACH_TEST SWFX_SCAR_TEST SWFX_SHOT_TEST SWFX_ROOM_TEST SWFX_CHAIN_TEST SWFX_OPTICS_TEST SWFX_CITY_TEST SWFX_ACTION_TEST SWFX_SURFACE_TEST SWFX_PANEL_TEST
case "$profile" in
    metro|auto|pedoni|rotazione|passo|sagome|andatura|giro|innesti|tiro|arti|attesa|ballistica|mira|traverso|ricarica|raffica|manovra|falcata|reazioni|residui|scivolata|ferite|corsa|folla|passeggio|interni|catena|ottica|ambiente|riparo|pressione|lampo|demolizione|azione|spari|impronte|breccia|vetro|cemento|metallo|neon|elettronica|cedimenti|facciate|veicoli|taxi|soccorso|coupe|furgone|usura|effetti)
        options=(--sprite --hd --illuminazione --aa --testo-grande --luci --dettaglio)
        prefix=$profile
        case "$profile" in
            veicoli|taxi|soccorso|coupe|furgone|usura|effetti)
                mission=3
                options[0]=--veicoli
                export SWFX_SPRITE_VIEW=285
                case "$profile" in
                    taxi) export SWFX_SPRITE_VIEW=297 SWFX_SPRITE_SPIN=1 ;;
                    soccorso) export SWFX_SPRITE_VIEW=295 SWFX_SPRITE_SPIN=1 ;;
                    coupe) export SWFX_SPRITE_VIEW=287 SWFX_SPRITE_SPIN=1 ;;
                    furgone) export SWFX_SPRITE_VIEW=291 SWFX_SPRITE_SPIN=1 ;;
                    usura|effetti)
                        options[0]=--effetti
                        export SWFX_DAMAGE_TEST=214
                        if [[ $profile == effetti ]]; then export SWFX_FX_TEST=1; fi ;;
                esac ;;
            vetro|cemento|metallo|neon|elettronica)
                options[0]=--effetti
                export SWFX_PANEL_TEST=1
                case "$profile" in
                    vetro) export SWFX_SURFACE_TEST=1 ;;
                    cemento) export SWFX_SURFACE_TEST=2 ;;
                    metallo) export SWFX_SURFACE_TEST=3 ;;
                    neon) prefix=danno-neon; export SWFX_SURFACE_TEST=4 ;;
                    elettronica) export SWFX_SURFACE_TEST=5 ;;
                esac ;;
            ottica) mission=3; options[0]=--effetti; export SWFX_OPTICS_TEST=1 SWFX_SPRITE_VIEW=285 ;;
            ambiente) options[0]=--ambiente; export SWFX_CITY_TEST=1 SWFX_SPRITE_VIEW=632 ;;
            breccia) options[0]=--effetti; export SWFX_SCAR_TEST=${SWFX_SCAR_MATERIAL:-1} SWFX_BREACH_TEST=${SWFX_LATO:-1} ;;
            impronte)
                options[0]=--effetti
                if [[ ${SWFX_FRONTAGE:-0} -ge 5 ]]; then options[0]=--ambiente; fi
                if [[ ${SWFX_FRONTAGE:-0} == 7 ]]; then mission=${SWFX_TRAFFIC_MAP:-3}; fi
                export SWFX_SCAR_TEST=${SWFX_SCAR_MATERIAL:-1} ;;
            spari) options[0]=--effetti; export SWFX_SHOT_TEST=1 ;;
            riparo) options[0]=--effetti; export SWFX_BRACE_TEST=${SWFX_RIPARO:-1} SWFX_VGA_TEST=1
                if [[ -n ${SWFX_TACTICAL_TEST:-} || -n ${SWFX_NAV_TEST:-} ]]; then options[0]=--ambiente; fi
                if [[ $SWFX_BRACE_TEST == 2 ]]; then export SWFX_SPRITE_VIEW=632; fi ;;
            pressione) options[0]=--effetti; export SWFX_FLASH_TEST=${SWFX_PROFILO:-1} SWFX_PRESSURE_TEST=${SWFX_BERSAGLIO:-1} SWFX_VGA_TEST=1 ;;
            lampo) options[0]=--effetti; export SWFX_FLASH_TEST=${SWFX_PROFILO:-1} ;;
            demolizione) options[0]=--effetti; if [[ ${SWFX_RUBBLE_TEST:-0} == 1 ]]; then options[0]=--ambiente; fi; export SWFX_DEMOLITION=1 ;;
            azione) options[0]=--effetti; export SWFX_PANEL_TEST=1 SWFX_ACTION_TEST=1 ;;
            interni) options[0]=--effetti; export SWFX_PANEL_TEST=1 SWFX_CHAIN_TEST=1 SWFX_ROOM_TEST=1 SWFX_SURFACE_TEST=1
                if [[ -n ${SWFX_SLAB_CAMERA:-} ]]; then
                    case ${SWFX_SLAB_MATERIAL:-1} in
                        1|2|3) export SWFX_SURFACE_TEST=${SWFX_SLAB_MATERIAL:-1} ;;
                        *) exit 2 ;;
                    esac
                fi ;;
            catena) options[0]=--effetti; export SWFX_PANEL_TEST=1 SWFX_CHAIN_TEST=1 SWFX_SURFACE_TEST=2 ;;
            cedimenti) options[0]=--effetti; export SWFX_PANEL_TEST=1 ;;
            facciate) options[0]=--effetti; export SWFX_WALL_TEST=220 ;;
            mira|traverso|ricarica|raffica) options[0]=--effetti; export SWFX_AIM_TEST=1 SWFX_STEP_TEST=1 SWFX_COMBAT_TEST=1 SWFX_VGA_TEST=1
                if [[ $profile == ricarica ]];then export SWFX_AIM_TEST=4;fi
                if [[ $profile == raffica ]];then export SWFX_AIM_TEST=3;fi
                if [[ $profile == traverso ]];then export SWFX_AIM_TEST=2;fi ;;
            ballistica) options[0]=--effetti; export SWFX_BALLISTIC_TEST=1 SWFX_STEP_TEST=1 SWFX_COMBAT_TEST=1 SWFX_VGA_TEST=1 ;;
            manovra) options[0]=--effetti; export SWFX_HANDLE_TEST=1 SWFX_STEP_TEST=1 SWFX_COMBAT_TEST=1 SWFX_VGA_TEST=1 ;;
            falcata) options[0]=--effetti; export SWFX_STEP_TEST=1 SWFX_COMBAT_TEST=1 SWFX_VGA_TEST=1 ;;
            attesa) options[0]=--effetti; export SWFX_IDLE_TEST=1 SWFX_VGA_TEST=1 ;;
            reazioni) options[0]=--effetti; export SWFX_REACTION_TEST=1 SWFX_REMNANT_TEST=1 SWFX_LIMB_TEST=1 SWFX_VGA_TEST=1 ;;
            residui) options[0]=--effetti; export SWFX_REMNANT_TEST=1 SWFX_LIMB_TEST=1 SWFX_VGA_TEST=1 ;;
            arti) options[0]=--effetti; export SWFX_LIMB_TEST=1 SWFX_VGA_TEST=1 ;;
            scivolata) options[0]=--effetti; export SWFX_WEAR_TEST=1 SWFX_SKID_TEST=1 SWFX_VGA_TEST=1 ;;
            ferite) options[0]=--effetti; export SWFX_WEAR_TEST=1 SWFX_VGA_TEST=1 ;;
            corsa) options[0]=--effetti; export SWFX_RUN_TEST=1 SWFX_COMBAT_TEST=1 SWFX_VGA_TEST=1 ;;
            tiro) options[0]=--effetti; export SWFX_COMBAT_TEST=1 SWFX_VGA_TEST=1 ;;
            innesti) options[0]=--sagome; export SWFX_PROBE_IMPLANTS=1 ;;
            passeggio) options[0]=--sagome; export SWFX_SPRITE_VIEW=632 SWFX_SPRITE_TRACE=1 SWFX_SPRITE_SPIN=1 ;;
            folla) options[0]=--sagome; export SWFX_SPRITE_VIEW=632 SWFX_SPRITE_TRACE=1 ;;
            sagome) options[0]=--sagome ;;
            andatura) options[0]=--sagome; export SWFX_SPRITE_VIEW=0 SWFX_SPRITE_SPIN=1 SWFX_SPRITE_WALK=1 ;;
            giro) options[0]=--sagome; export SWFX_SPRITE_VIEW=0 SWFX_SPRITE_SPIN=1 ;;
            auto) mission=3; export SWFX_SPRITE_VIEW=285 ;;
            pedoni) export SWFX_SPRITE_VIEW=632 ;;
            passo) export SWFX_SPRITE_VIEW=0 SWFX_SPRITE_SPIN=1 SWFX_SPRITE_WALK=1 ;;
            rotazione) export SWFX_SPRITE_VIEW=0 SWFX_SPRITE_SPIN=1 ;;
        esac ;;
    terreno) options=(--terreno); prefix=check ;;
    edifici) options=(--edifici --aa --testo-grande --luci --dettaglio); prefix=edifici-aa ;;
    luci) options=(--hd --illuminazione --aa --testo-grande --luci --dettaglio); prefix=luci ;;
    hd) options=(--hd --aa --testo-grande --luci --dettaglio); prefix=neon ;;
    ssaa) options=(--ssaa --aa --testo-grande --luci --dettaglio); prefix=ssaa ;;
    *) exit 2 ;;
esac
if [[ ${SWFX_VGA_TEST:-0} == 1 ]]; then options=(--vga "${options[@]}"); prefix="vga-$prefix"; fi
log="$PWD/analysis/work/gl/$prefix-$mode.log"
export SWFX_GL_HIDDEN=1 SWFX_GL_VERIFY=1 ALSOFT_DRIVERS=null SDL_AUDIODRIVER=dummy
export SDL_VIDEODRIVER=x11
limit=75
if [[ -n ${SWFX_WING_TEST:-} ]]; then limit=155; fi
timeout -k 3 "$limit" ./avvia-gl.sh "${options[@]}" "$mode" --compatto -m "0,$mission" >"$log" 2>&1 || { cat "$log"; exit 1; }
cat "$log"
grep -q 'GL active:' "$log"
grep -q "GL compare frame=240 $mode RGB mismatches=0/" "$log"
grep -Eq 'GL terrain pass=[1-9][0-9]* .*index differences=0/[1-9]' "$log"
if grep -Eq 'differences=[1-9]|mismatches=[1-9]|disabled|error|failed' "$log"; then exit 1; fi

if [[ ${SWFX_MAP_TEST:-0} == 1 ]]; then
    # Compare every uploaded texture against its complete CPU image. Count
    # payload only, excluding the diagnostic readback and OpenGL overhead.
    awk -v w="${mode%x*}" -v h="${mode#*x}" '
        /^GL sprite map=(actors|poses) / {
            split($4,n,"="); split($6,sent,"="); split($7,full,"=")
            if(n[2]<2 || $5!="allocations=1" || $8!="mismatches=0" ||
               full[2]!=4*w*h*n[2] || sent[2]<4*w*h || sent[2]+0>=full[2]+0) exit 1
            seen[$3]++
        }
        END {if(seen["map=actors"]!=1 || seen["map=poses"]!=1)exit 1}
    ' "$log"
fi

if [[ $profile != terreno ]]; then
    grep -Eq 'GL geometry faces=[1-9][0-9]* .*face_samples=[1-9]' "$log"
    grep -Eq 'GL AA frame=240 changed=[1-9][0-9]* HUD mismatches=0/[1-9]' "$log"
    if [[ $mission == 3 ]]; then
        # La missione 3 può aggiornare una pagina da 256×256 anche dopo il primo invio.
        grep -Eq "texture_bytes=(0|65536)$" "$log"
    else
        grep -q "texture_bytes=0$" "$log"
    fi
fi
if [[ $profile == ssaa || $profile == hd || $profile == luci ]]; then
    w=${mode%x*}
    h=${mode#*x}
    grep -q "GL SSAA grid=2x2 geometry=$((2*w))x$((2*h)) output=$mode" "$log"
    grep -Eq 'GL SSAA frame=240 changed=[1-9][0-9]* HUD mismatches=0/[1-9]' "$log"
    grep -Eq 'GL resolve frame=120 mixed=[1-9][0-9]* mismatches=0/[1-9]' "$log"
fi

if [[ $profile == hd || $profile == luci ]]; then
    grep -Eq 'GL mod layers=[1-9][0-9]* size=256 AF=' "$log"
    grep -Eq 'GL mod vs SSAA frame=120 different=[1-9]' "$log"
    grep -Eq 'GL HD frame=240 changed=[1-9][0-9]* HUD mismatches=0/[1-9]' "$log"
fi

if [[ $profile == luci ]]; then
    grep -Eq 'GL lighting frame=120 lights=[1-9][0-9]* shadow_pixels=[1-9]' "$log"
    grep -Eq 'GL lighting vs base frame=120 different=[1-9]' "$log"
    grep -Eq 'GL LIGHTS frame=240 changed=[1-9][0-9]* HUD mismatches=0/[1-9]' "$log"
fi

case "$profile" in
    metro|auto|pedoni|rotazione|passo|sagome|andatura|giro|innesti|tiro|arti|attesa|ballistica|mira|traverso|ricarica|raffica|manovra|falcata|reazioni|residui|scivolata|ferite|corsa|folla|passeggio|interni|catena|ottica|ambiente|riparo|pressione|lampo|demolizione|azione|spari|impronte|breccia|vetro|cemento|metallo|neon|elettronica|cedimenti|facciate|veicoli|taxi|soccorso|coupe|furgone|usura|effetti)
        grep -Eq 'GL METRO frame=240 changed=[1-9][0-9]* HUD mismatches=0/[1-9]' "$log"
        if [[ $profile == demolizione || ( $profile == impronte && ( -n ${SWFX_ROOM_ZOOM:-} || ${SWFX_FRONTAGE:-0} == 7 ) ) ]]; then
            # Elevated and close-up cameras can put all agents out of frame.
            grep -Eq 'GL contour frame=120 changed=[0-9]+ outside=0' "$log"
            grep -Eq 'GL FX frame=240 particles=[1-9][0-9]* changed=[1-9][0-9]* HUD mismatches=0' "$log"
        else
            grep -Eq 'GL contour frame=120 changed=[1-9][0-9]* outside=0' "$log"
        fi
        if grep -Eq 'outside=[1-9]' "$log"; then exit 1; fi
        case "$profile" in
            metro) grep -Eq 'GL sprite delta frame=120 agents=[1-9]' "$log" ;;
            auto) grep -Eq 'GL sprite delta frame=120 .*vehicles=[1-9]' "$log" ;;
            pedoni) grep -Eq 'GL sprite delta frame=120 .*people=[1-9]' "$log" ;;
            passo|andatura) grep -Eq 'GL contour frame=240 .*walk=48/48' "$log" ;;
            rotazione|giro) grep -Eq 'GL sprite delta .*angles=ff' "$log" ;;
        esac ;;
esac

case "$profile" in
    sagome|andatura|giro|innesti)
        grep -q 'GL sagome layers=56 size=256' "$log"
        grep -Eq 'GL sagome frame=120 .*changed=[1-9][0-9]* expanded=[1-9][0-9]* outside=0' "$log" ;;
esac

case "$profile" in
    innesti) test "$(grep -Ec 'GL innesti .* changed=[1-9][0-9]* outside=0' "$log")" -eq 6 ;;
    folla|passeggio)
        grep -Eq 'GL crowd frame=120 models=[1-9]' "$log"
        grep -Eq 'GL crowd .*reused=[1-9]' "$log"
        if [[ $profile == passeggio ]]; then
            grep -Eq 'GL crowd .*angles=ff phases=(3f|7f)' "$log"
            awk '/^model id=632 / && $6 ~ /^phase=[0-5]$/ { observed[$5,$6]=1 }
                 END { if (length(observed)!=48) exit 1 }' "$log"
        fi
        grep -Eq 'GL cittadini frame=120 count=[1-9][0-9]* pixels=[1-9]' "$log"
        awk '/^model id=/ {
           if ($2 in identity && identity[$2]!=$3) exit 1
           identity[$2]=$3; angle[$2,$5]=1; poses[$2,$6]=1
        }
        /^civil id=/ {
           if ($2 in style && style[$2]!=$3) exit 1
           style[$2]=$3; seen[$3]=1
        } END { if (length(seen)<2 || length(poses)<=length(identity) || length(angle)<=length(identity)) exit 1 }' "$log" ;;
esac

case "$profile" in
    veicoli|taxi|soccorso|coupe|furgone|usura|effetti)
        grep -Eq 'GL cars frame=120 paint=[1-9][0-9]* glass=[1-9]' "$log"
        grep -Eq 'GL cars .*lamps=[1-9]' "$log"
        case "$profile" in
            soccorso) grep -Eq 'GL cars .*tyres=[1-9]' "$log" ;;
            usura|effetti)
                grep -Eq 'GL cars frame=120 .*damaged=[1-9]' "$log"
                grep -Eq 'GL FX frame=120 .*changed=[1-9][0-9]* HUD mismatches=0' "$log"
                if [[ $profile == effetti ]]; then
                    grep -Eq 'GL FX .*types=3f .*demo=1' "$log"
                else
                    grep -Eq 'GL FX .*demo=0' "$log"
                    grep -Eq '^GL vehicle fire .*height=-?[1-9][0-9]* aligned=1$' "$log"
                    if grep -q '^GL vehicle fire .*aligned=0' "$log"; then exit 1; fi
                fi ;;
        esac ;;
esac

if [[ $profile == facciate ]]; then
    grep -Eq 'GL facades frame=120 faces=[1-9][0-9]* damaged=[1-9][0-9]* glass=[1-9]' "$log"
    grep -Eq 'GL debris frame=120 settled=[1-9]' "$log"
    grep -Eq 'GL facades frame=(180|240) .*near=[1-9][0-9]* far=[1-9]' "$log"
    grep -Eq 'GL debris frame=240 settled=[1-9]' "$log"
    grep -Eq 'GL occlusion .*hidden=[1-9]' "$log"
    grep -Eq 'GL FX frame=120 .*changed=[1-9][0-9]* HUD mismatches=0 types=48' "$log"
fi

if [[ $profile != catena && $profile != interni && ( $profile == cedimenti || -n ${SWFX_SURFACE_TEST:-} ) ]]; then
    # Three detachments of four pieces. No new debris after the third loss.
    grep -q 'GL panels frame=60 pieces=0 falling=0 settled=0' "$log"
    grep -Eq 'GL panels frame=120 pieces=8 falling=4 settled=4 drawn=[1-9]' "$log"
    grep -Eq 'GL panels frame=180 pieces=12 falling=4 settled=8 drawn=[1-9]' "$log"
    grep -Eq 'GL panels frame=240 pieces=12 falling=0 settled=12 drawn=[1-9]' "$log"
    test "$(grep -Ec 'GL FX frame=(120|180|240) .*changed=[1-9][0-9]* HUD mismatches=0' "$log")" -eq 3
fi

if [[ $profile != catena && $profile != interni && -n ${SWFX_SURFACE_TEST:-} ]]; then
    printf -v bits '%02x' "$((1 << SWFX_SURFACE_TEST))"
    grep -Eq "GL materials frame=120 mask=$bits particles=[1-9].*test=$SWFX_SURFACE_TEST" "$log"
    case "$profile" in
        elettronica|neon)
            grep -Eq 'GL materials frame=120 .*arcs=1 lamps=[1-9]' "$log"
            grep -Eq 'GL materials frame=240 .*fires=1 arcs=0 lamps=1' "$log" ;;
        *) grep -Eq 'GL materials frame=240 .*fires=0 arcs=0 lamps=0' "$log" ;;
    esac
fi

if [[ $profile == azione ]]; then
    grep -Eq 'GL dynamics frame=120 chips=[1-9][0-9]* bounced=[1-9][0-9]* smoke=[1-9]' "$log"
    grep -Eq 'GL dynamics frame=120 .*waiting=[1-9]' "$log"
    grep -Eq 'GL dynamics frame=240 chips=0 bounced=0 smoke=[1-9][0-9]* waiting=0' "$log"
    grep -Eq 'GL optics frame=120 layer=4 count=[1-9][0-9]* changed=[1-9][0-9]* outside=0' "$log"
    if grep -Eq 'GL optics .*outside=[1-9]' "$log"; then exit 1; fi
    grep -Eq 'GL action frame=120 trails=[1-9] demo=1' "$log"
    grep -Eq 'GL FX frame=120 .*changed=[1-9][0-9]* HUD mismatches=0' "$log"
    grep -Eq 'GL panels frame=240 pieces=12 falling=0 settled=12' "$log"
fi

if [[ $profile == ambiente ]]; then
    grep -Eq '^GL street paths clear=[1-9][0-9]* blocked=[1-9][0-9]* asymmetric=0$' "$log"
    grep -Eq '^GL debris flanks tried=8 opposite=[1-8] mismatches=0$' "$log"
    grep -Eq '^GL debris detours attempted=8 routed=[1-8] rerouted=[1-8] mismatches=0$' "$log"
    grep -Eq '^GL fire detours attempted=[1-9][0-9]* routed=[1-9][0-9]* legs=[1-9][0-9]* mismatches=0$' "$log"
    grep -Eq '^GL alternate routes tried=8 opposite=[1-8] mismatches=0$' "$log"
    # All eight orders must be accounted for after the first real spread.
    awk -F '[ =]+' '/^GL fire spread tick=20 / {
        ok=($7+$9+$11==8 && $9>0 && $11>0 && $13==$11 && $14=="mismatches" && $15=="0")
    } END { exit !ok }' "$log"
    # The fixture lights at tick 8. Even in dry weather it goes out by tick 100.
    # A fast renderer may finish the capture before that simulation turn.
    if grep -Eq '^GL city frame=240 tick=[1-9][0-9]{2,} ' "$log"; then
        grep -Eq '^GL street cooling .* burning=1 walkable=0 rubble=1$' "$log"
        grep -Eq '^GL street cooling .* burning=0 walkable=1 rubble=1$' "$log"
    fi
    grep -Eq 'GL city frame=240 .*spread=[1-9][0-9]* bursts=[1-9][0-9]* steps=[1-9][0-9]* slow=[1-9]' "$log"
    grep -Eq 'GL street frame=120 fires=[1-9][0-9]* piles=[1-9]' "$log"
    grep -Eq 'GL street .*blasts=[1-9]' "$log"
    if [[ -n ${SWFX_WATCH_TEST:-} ]]; then
        # A first wave of two charged cells, then four cells of which
        # two are charged. The filter at 90 leaves just the first flame.
        test "$(grep -c '^GL watch tick=' "$log")" = 8
        while read -r turn view burning risk charged clear rough;do
            pixels='[1-9][0-9]*'
            if [[ $turn == 136 ]]; then pixels=0; fi
            grep -Eq "^GL watch tick=$turn mode=$view flame=$burning risk=$risk charged=$charged clear=$clear rough=$rough pixels=$pixels HUD mismatches=0$" "$log"
            test -s "analysis/work/gl/$mode/fuoco-$(printf '%03d' "$turn").bmp"
        done <<'WATCH'
14 1 1 2 2 0 0
26 1 3 4 2 0 0
60 1 7 0 0 0 0
90 2 1 0 0 0 0
100 1 6 0 0 1 1
116 1 4 0 0 2 2
124 1 0 0 0 4 2
136 1 0 0 0 0 0
WATCH
    fi
    if [[ -n ${SWFX_SMOKE_TEST:-} ]]; then
        # The final four cells ignite at turn 32 and stop burning at 124.
        grep -Eq '^GL smoke tick=90 fires=7 active=[1-9][0-9]* residual=0 ' "$log"
        grep -Eq '^GL smoke tick=100 fires=6 active=[1-9][0-9]* residual=[1-9][0-9]* ' "$log"
        grep -Eq '^GL smoke tick=124 fires=0 active=0 residual=[1-9][0-9]* ' "$log"
        grep -Eq '^GL smoke tick=151 fires=0 active=0 residual=0 ' "$log"
        for turn in 090 100 107 108 116 124 130 151; do
            test -s "analysis/work/gl/$mode/fumo-$turn.bmp"
        done
    fi
    grep -Eq 'GL FX frame=120 .*changed=[1-9][0-9]* HUD mismatches=0' "$log"
fi

if [[ $profile == ottica ]]; then
    for layer in 0 1 2 3; do
        grep -Eq "GL optics frame=120 layer=$layer count=[1-9][0-9]* changed=[1-9][0-9]* outside=0" "$log"
    done
    # Street lamps can still light rain or snow after the fire goes out.
    grep -Eq '^GL shafts frame=120 transient=[1-9][0-9]* street=[0-9]+$' "$log"
    grep -Eq '^GL shafts frame=240 transient=0 street=[0-9]+$' "$log"
    grep -Eq 'GL optics frame=240 layer=0 count=7 changed=[1-9][0-9]* outside=0' "$log"
    grep -Eq 'GL FX frame=240 particles=0 changed=[1-9][0-9]* HUD mismatches=0' "$log"
    if grep -Eq 'GL optics .*outside=[1-9]|GL optics frame=240 layer=3 ' "$log"; then exit 1; fi
fi

if [[ $profile == catena || $profile == interni ]]; then
    grep -Eq 'GL failure frame=[0-9]+ stage=0 growth=0\.[1-9].. pieces=0' "$log"
    grep -Eq 'GL failure frame=[0-9]+ stage=1 .*pieces=4' "$log"
    grep -Eq 'GL chain frame=120 stage=2 growth=0\.[1-9]' "$log"
    grep -Eq 'GL panels frame=120 pieces=8 .*drawn=[1-9]' "$log"
    grep -Eq 'GL chain frame=180 stage=3' "$log"
    grep -Eq 'GL panels frame=240 pieces=12 falling=0 settled=12 drawn=[1-9]' "$log"
    test "$(grep -Ec 'GL FX frame=(120|180|240) .*changed=[1-9][0-9]* HUD mismatches=0' "$log")" -eq 3
fi

if [[ $profile == interni ]]; then
    grep -Eq 'GL vents .*bursts=[1-9] chips=[1-9]' "$log"
    grep -Eq 'GL fire spill frame=[0-9]+ lights=[1-4] samples=[1-9][0-9]{3,}' "$log"
    grep -q 'GL vents frame=60 jets=0 smoke=0 sparks=0 bursts=0' "$log"
    grep -Eq 'GL vents frame=[0-9]+ jets=[1-9] smoke=[1-9][0-9]* sparks=[1-9][0-9]* bursts=[1-9]' "$log"
    if [[ -n ${SWFX_BURN_CLIP:-} && $mode == 1280x720 ]]; then
        grep -Eq 'GL vents frame=1[67]0 .*bursts=1' "$log"
        grep -Eq 'GL vents frame=2[12]0 .*bursts=1' "$log"
        grep -Eq 'GL vents frame=440 jets=0 smoke=[1-9][0-9]* sparks=0 bursts=0' "$log"
        grep -Eq 'GL vents frame=480 jets=0 smoke=[1-9][0-9]* sparks=0 bursts=0' "$log"
        grep -Eq 'GL FX frame=480 .*HUD mismatches=0' "$log"
    fi
    grep -q 'GL rooms frame=60 bays=0 lit=0 fires=0 shards=0 lights=0' "$log"
    if [[ $SWFX_SURFACE_TEST == 1 ]]; then
        grep -Eq 'GL rooms frame=120 bays=2 .*shards=[1-9]' "$log"
    else
        grep -Eq 'GL rooms frame=120 bays=2 .*shards=0 ' "$log"
    fi
    grep -Eq 'GL rooms frame=(120|180) .*lit=[1-2]' "$log"
    grep -Eq 'GL rooms frame=240 bays=3 .*fires=2 shards=0 lights=2' "$log"
    if [[ $mode == 1280x720 ]]; then
        grep -Eq 'GL rooms frame=120 .*fires=1 ' "$log"
        grep -Eq 'GL rooms frame=240 .*lit=0 ' "$log"
    fi
fi

if [[ $profile == interni && -n ${SWFX_SLAB_CAMERA:-} ]]; then
    grep -Eq 'GL aftermath frame=180 airborne=[1-9]' "$log"
    grep -Eq 'GL aftermath frame=220 airborne=[1-9]' "$log"
    grep -Eq 'GL aftermath frame=3[0-9]0 .*fires=[23] spread=[1-2]' "$log"
    grep -Eq 'GL aftermath frame=480 airborne=0 landed=[1-9][0-9]* fires=0 spread=0' "$log"
    for layer in 3 8; do
        grep -Eq "GL optics frame=300 layer=$layer count=[1-9].* changed=[1-9][0-9]* outside=0" "$log"
    done
    awk '/GL aftermath frame=(320|350|380|400|430|460|480) / {
        if ($4!="airborne=0" || $8=="anchor=00000000") exit 1
        sites[$8]=1; n++
    } END {if(n!=7 || length(sites)!=1)exit 1}' "$log"
    grep -q 'GL girders frame=120 spans=0 breaks=0 falling=0 volumes=0' "$log"
    grep -q 'GL girders frame=150 spans=3 breaks=0 falling=0 volumes=0' "$log"
    grep -Eq 'GL girders frame=1[789]0 spans=3 breaks=1 falling=1 volumes=[1-9]' "$log"
    grep -Eq 'GL girders frame=2[345]0 spans=3 breaks=2 falling=1 volumes=[1-9]' "$log"
    grep -q 'GL girders frame=480 spans=3 breaks=2 falling=0 volumes=0' "$log"
    grep -Eq 'GL slabs frame=180 moving=[1-9].*cast=[1-9]' "$log"
    grep -Eq 'GL optics frame=180 layer=7 count=[1-9][0-9]* changed=[1-9][0-9]* outside=0' "$log"
    grep -Eq 'GL optics frame=480 layer=5 count=3 changed=[1-9][0-9]* outside=0' "$log"
    if grep -Eq 'GL optics .*outside=[1-9]' "$log"; then exit 1; fi
    # Compare settled world coordinates and the actual projected axis of
    # the same solid. A rotating minimap alone must fail this test.
    awk '/GL slabs frame=(320|350|380|400|430|460|480) / {
        if ($4!="moving=0" || $5!="rest=12" || $8!="cast=0") exit 1
        anchor[$9]=1; angles[$10]=1; axes[$11]=1; n++
    } END {if(n!=7 || length(anchor)!=1 || length(axes)<4 || length(angles)<4) exit 1}' "$log"
fi

if [[ $profile == spari ]]; then
    pairs=(1:2 2:3 3:4 4:1 5:5)
    if [[ -n ${SWFX_COVER_TEST:-} ]]; then
        pairs=(6:2 7:3 1:4 1:1 7:5)
        grep -Eq '^GL cover native=32 owner=32 through=3[0-2] ' "$log"
    fi
    for pair in "${pairs[@]}"; do
        grep -Eq "GL shot frame=[0-9]+ style=${pair%:*} material=${pair#*:} fragments=[1-9][0-9]* bounces=[1-9]" "$log"
    done
    grep -Eq 'GL FX frame=120 .*changed=[1-9][0-9]* HUD mismatches=0' "$log"
    grep -Eq 'GL action frame=180 trails=1 demo=1' "$log"
fi

if [[ $profile == impronte && ${SWFX_FRONTAGE:-0} == 7 ]]; then
    grep -Eq 'GL traffic start=[1-9]' "$log"
    if [[ -n ${SWFX_DRY_TEST:-} ]]; then
        grep -Eq 'GL fallout frame=480 .*contacts=1 .*heavy=1 .*lit=1 ' "$log"
    else
        grep -Eq 'GL fallout frame=480 .*contacts=1 .*heavy=1 .*fled=[1-9].*lit=0 heat=0 cars=0 .*weather=2 ' "$log"
    fi
elif [[ $profile == impronte && -n ${SWFX_FRONTAGE:-} ]]; then
    grep -Eq 'GL receiver frame=74 owner=75 face=3125 .* regular=1 ' "$log"
    grep -Eq 'GL frontage frame=480 total=1 .* open=[1-9][0-9]* .*vents=0 chips=0 visible=1' "$log"
elif [[ $profile == impronte ]]; then
    grep -q 'GL scars frame=60 sites=0 hits=0 chips=0' "$log"
    for pair in 100:1 140:2 180:3; do
        grep -Eq "GL scars frame=${pair%:*} sites=1 hits=${pair#*:} chips=[1-9][0-9]* first=${pair#*:} material=$SWFX_SCAR_TEST " "$log"
    done
    grep -Eq "GL scars frame=240 sites=2 hits=4 chips=[0-9]+ first=3 material=$SWFX_SCAR_TEST " "$log"
    # Verify both the mark and the frame-based London camera path.
    python3 analysis/verifica-ancora.py "$log" --glide --shadows
    grep -Eq 'GL FX frame=240 .*HUD mismatches=0' "$log"
fi

if [[ $profile == breccia ]]; then
    case $SWFX_BREACH_TEST in
        1|3) first=01; second=09; last=0b ;;
        2) first=20; second=30; last=34 ;;
        *) exit 2 ;;
    esac
    grep -q 'GL partial frame=110 planned=00 open=00 panels=0' "$log"
    grep -q "GL partial frame=150 planned=$first open=$first panels=2" "$log"
    grep -Eq "GL partial frame=1[789]0 planned=$last open=$second panels=4" "$log"
    grep -Eq 'GL scars frame=240 sites=1 hits=5 chips=0 first=5 material='"$SWFX_SCAR_TEST " "$log"
    if [[ $SWFX_BREACH_TEST == 3 ]]; then
        grep -Eq "GL partial frame=2[12]0 planned=$last open=$last panels=6 .*native=1" "$log"
        grep -Eq "GL partial frame=240 planned=$last open=$last panels=8 .*native=2" "$log"
    else
        grep -q "GL partial frame=240 planned=$last open=$last panels=6 falling=0 settled=6 native=0" "$log"
    fi
    grep -Eq 'GL FX frame=240 .*HUD mismatches=0' "$log"
fi

if [[ $profile == demolizione && -z ${SWFX_WING_TEST:-} ]]; then
    if [[ ${SWFX_RUBBLE_TEST:-0} == 1 ]]; then python3 analysis/verifica-impatto-urbano.py "$log"; fi
    grep -q 'GL ruin frame=90 heaps=0 levels=0' "$log"
    grep -Eq 'GL ruin .*heaps=1 levels=6 started=[1-5] landed=[0-4] flying=[1-9]' "$log"
    grep -Eq 'GL ruin .*landed=[1-6] .*clouds=(1[0-9]|2[0-4])' "$log"
    grep -Eq 'GL FX frame=480 .*HUD mismatches=0' "$log"
    awk '/GL ruin frame=(450|460|470|480) / {
         if ($3=="frame=450") anchor=$NF
         if ($NF!=anchor || anchor=="anchor=00000000" || $7!="landed=6" || $8!="flying=0" || ($3=="frame=480" && $9!="clouds=0")) exit 1
         n++
    } END {if(n!=4)exit 1}' "$log"
fi

if [[ $profile == scivolata ]]; then
    python3 analysis/verifica-scivolata.py "$log"
fi
if [[ $profile == riparo && -n ${SWFX_NAV_TEST:-} ]]; then
    grep -Eq '^GL route corners clear=[1-9][0-9]* blocked=[1-9][0-9]* mismatches=0$' "$log"
    test "$(grep -Ec '^GL route actor=[0-9]+ moves=[1-9][0-9]* unsafe=0 pending=0$' "$log")" -eq 4
    grep -q "^GL formation " "$log"
    if [[ -n ${SWFX_GUIDE_TEST:-} ]]; then
        for frame in 60 120 180; do
            grep -Eq "^GL guide frame=$frame marks=[1-9][0-9]* pixels=[1-9][0-9]* HUD mismatches=0$" "$log"
        done
        # Each GL uniform array holds 64 instances. Active paths keep
        # their own quota even when the preview needs a separate upload.
        awk -F '[ =]' '/^GL sketch / {dots[$4]=$6}
            /^GL guide uploads / {
                first=$7; second=$9; active=$11; extra=$13
                if(first<1 || first>64 || second>64 || active<1 || active>64 ||
                   extra>63 || extra!=dots[$5]+0 || first+second!=active+extra) exit 1
                if(second && (first!=extra || second!=active || first+second<=64)) exit 1
                total[$5]=first+second; n++
            }
            /^GL guide frame=/ {if ($6!=total[$4]) exit 1}
            END {if(n!=3) exit 1}' "$log"
        # Count projected markers. At 960x540 the drill can emit
        # one fewer arrow. All four goals must still be present.
        dense_count=64
        if [[ $mode == 960x540 ]]; then dense_count='6[34]'; fi
        if [[ $SWFX_GUIDE_TEST == squad-dense-preview ]]; then
            grep -Eq "^GL guide uploads frame=60 first=18 second=$dense_count active=$dense_count dots=18$" "$log"
            grep -q '^GL guide uploads frame=120 first=.* second=0 active=.* dots=18$' "$log"
        elif [[ $SWFX_GUIDE_TEST == squad-dense ]]; then
            grep -q '^GL squad guide frame=60 routes=f badges=f marks=' "$log"
            grep -Eq "^GL guide uploads frame=60 first=$dense_count second=0 active=$dense_count dots=0$" "$log"
        fi
        if [[ $SWFX_GUIDE_TEST == preview || $SWFX_GUIDE_TEST == preview-rubble || $SWFX_GUIDE_TEST == squad-preview || $SWFX_GUIDE_TEST == squad-dense-preview ]]; then
            # The drill holds the comparison for two samples and then
            # removes just the dotted path. Live arrows stay visible.
            test "$(grep -c '^GL sketch ' "$log")" = 2
            test "$(grep -c '^GL sketch-road ' "$log")" = 2
            test "$(grep -c '^GL preview-time ' "$log")" = 2
            test "$(grep -c '^GL preview-rubble ' "$log")" = 2
            for frame in 60 120;do
                grep -Eq "^GL sketch frame=$frame dots=[1-9][0-9]* pixels=[1-9][0-9]* outside=0$" "$log"
                grep -Eq "^GL preview-time frame=$frame initial=-?[0-9]+ current=-?[0-9]+ revised=[01]$" "$log"
                if [[ $SWFX_GUIDE_TEST != preview && $frame == 60 ]]; then
                    grep -Eq '^GL preview-rubble frame=60 current=0 alternative=[1-9][0-9]*$' "$log"
                    grep -Eq '^GL sketch-road frame=60 rings=[1-9][0-9]* discs=[1-9][0-9]* amber=[1-9][0-9]*$' "$log"
                else
                    grep -q "^GL preview-rubble frame=$frame current=0 alternative=0$" "$log"
                    grep -q "^GL sketch-road frame=$frame rings=0 discs=0 amber=0$" "$log"
                fi
            done
            # Only the preview road changes. Clearing it must reproduce
            # the original estimate even as the real walker advances.
            awk -F '[ =]' -v mode="$SWFX_GUIDE_TEST" '/^GL preview-time / {
                if ($4==60) initial=$6
                if ($6!=initial) exit 1
                if (mode!="preview" && $4==60) {
                    if ($8<=$6 || $10!=1) exit 1
                } else if ($8!=$6 || $10!=0) exit 1
            }' "$log"
            awk -F '[ =]' '/^GL sketch / {dots[$4]=$6}
                /^GL sketch-road / {if ($6+$8>dots[$4]) exit 1}
                /^GL guide frame=/ {if ($6<=dots[$4]) exit 1}' "$log"
        elif grep -Eq '^GL (sketch(-road)?|preview-time|preview-rubble) ' "$log"; then
            exit 1
        fi
        if [[ $SWFX_GUIDE_TEST == rubble ]]; then
            grep -Eq '^GL rubble approach frame=60 arrows=[1-9][0-9]*$' "$log"
            grep -Eq '^GL rubble guide frame=60 warnings=[1-9][0-9]*$' "$log"
            grep -Eq '^GL street stride actor=49 slowed=[1-9][0-9]* mismatches=0$' "$log"
            test "$(grep -Ec '^GL street stride actor=[0-9]+ slowed=[0-9]+ mismatches=0$' "$log")" -eq 4
            awk -F '[ =]' '/^GL rubble guide frame=60 / {initial=$7}
                /^GL rubble guide frame=180 / {if ($7>=initial) exit 1; seen=1}
                END {if(!seen) exit 1}' "$log"
        fi
        if [[ $SWFX_GUIDE_TEST == cluster ]]; then
            grep -Eq '^GL guide layout mask=f radius=(10|15) overlaps=[1-6] remaining=0$' "$log"
            grep -Eq '^GL squad guide frame=60 routes=f badges=f marks=' "$log"
        fi
        if [[ $SWFX_GUIDE_TEST == squad-preview || $SWFX_GUIDE_TEST == squad-dense-preview ]]; then
            grep -Eq '^GL squad guide frame=60 routes=f badges=f marks=' "$log"
            for frame in 60 120;do
                grep -Eq "^GL guide badges frame=$frame total=[1-4] inverted=1 ivory=[1-9][0-9]* dark=[1-9][0-9]*$" "$log"
            done
            grep -Eq '^GL guide badges frame=180 total=[1-4] inverted=0 ivory=0 dark=0$' "$log"
        elif grep -Eq '^GL guide badges .* inverted=[1-9]' "$log"; then
            exit 1
        fi
        if [[ $SWFX_GUIDE_TEST == squad || $SWFX_GUIDE_TEST == rubble || $SWFX_GUIDE_TEST == cluster || $SWFX_GUIDE_TEST == squad-preview || $SWFX_GUIDE_TEST == squad-dense* ]]; then
            grep -q '^GL squad targeted mask=f mismatches=0$' "$log"
            grep -q '^GL squad savings ties=f mismatches=0$' "$log"
            grep -q '^GL squad traffic flanks=f mismatches=0$' "$log"
            grep -q '^GL squad split ignored=f mismatches=0$' "$log"
            grep -q '^GL squad cancelled mask=f mismatches=0$' "$log"
            grep -q '^GL squad terrain mask=f cleaner=f mismatches=0$' "$log"
            grep -q '^GL squad preview mask=f mismatches=0$' "$log"
            grep -q '^GL squad speed mask=f manual=f mismatches=0$' "$log"
            grep -q '^GL squad requests mask=f control_changed=0 planner_changed=0 mismatches=0$' "$log"
            # The first snapshot must include the short approaches as well
            # as the longest one. Upload sizes were checked above.
            awk -F '[ =]' '/^GL guide frame=/ {
                if ($4==60 && $6<=16) exit 1
            }' "$log"
            grep -q '^GL squad guide ' "$log"
        elif grep -q '^GL squad guide ' "$log"; then
            exit 1
        fi
        ! grep -q '^GL guide frame=240 ' "$log" || exit 1
    elif grep -q '^GL guide ' "$log"; then
        exit 1
    fi
elif [[ $profile == riparo ]]; then
    python3 analysis/verifica-riparo.py "$log" "$SWFX_BRACE_TEST"
fi
if [[ $profile == pressione ]]; then
    python3 analysis/verifica-pressione.py "$log" "$SWFX_FLASH_TEST" "$SWFX_PRESSURE_TEST" "${SWFX_PRESSURE_POWER:-100}"
    case "$SWFX_FLASH_TEST-$SWFX_PRESSURE_TEST-${SWFX_PRESSURE_POWER:-100}" in
        2-1-100|3-1-100) python3 analysis/verifica-architrave.py "$log" ;;
        1-1-55|4-4-100) python3 analysis/verifica-architrave.py "$log" --cold ;;
    esac
fi
if [[ $profile == lampo ]]; then
    grep -Eq 'GL fire spill frame=11[2-9] lights=1 samples=[1-9][0-9]{3,}' "$log"
    case $SWFX_FLASH_TEST in
        1) grep -Eq 'GL fireball frame=120 .*volumes=5 wave=1 chips=8' "$log"
           grep -Eq 'GL fireball frame=1[23][0-9] .*bounces=[1-9]' "$log" ;;
        2|3|4) grep -Eq "GL profile frame=120 style=$((SWFX_FLASH_TEST-1)) active=1 motes=[1-9][0-9]+ marks=1" "$log" ;;
        *) exit 2 ;;
    esac
    grep -Eq 'GL profile frame=180 .*active=0 motes=0 marks=1' "$log"
    grep -Eq 'GL optics frame=120 layer=4 count=1 changed=[1-9][0-9]* outside=0' "$log"
    grep -Eq 'GL fireball frame=180 .*volumes=0 wave=0 chips=0' "$log"
    grep -Eq 'GL FX frame=120 .*HUD mismatches=0' "$log"
fi
if [[ $profile == demolizione ]]; then
    grep -Eq 'GL fireball .*replaced=[1-9][0-9]* sources=[1-5] volumes=[1-9]' "$log"
    awk '/GL fireball / {split($6,v,"=");split($7,w,"=");if(v[2]+0>30 || w[2]+0>8)exit 1}' "$log"
fi

if [[ ${SWFX_VGA_TEST:-0} == 1 ]]; then
    grep -q 'GL VGA palette=256 DAC=6 grid=4x4' "$log"
    if [[ $profile == innesti && -z ${SWFX_VGA_BASELINE:-} ]]; then
        test "$(grep -Ec 'GL cyber mode=.*changed=[1-9][0-9]* outside=0' "$log")" -eq 4
        test "$(grep -Ec 'GL equip .*changed=[1-9][0-9]* outside=0' "$log")" -eq 5
    fi
    for frame in 60 120 180 240; do
        grep -Eq "GL VGA frame=$frame changed=[1-9][0-9]* colors=[1-9][0-9]* outside=0 HUD mismatches=0" "$log"
    done
    if [[ $profile == lampo ]]; then
        grep -Eq 'GL VGA frame=120 .* lamps=[1-9]' "$log"
        if [[ $SWFX_FLASH_TEST == 1 ]]; then grep -Eq 'GL VGA frame=120 .* sparks=[1-9]' "$log"; fi
    fi
fi
if [[ $profile == attesa || $profile == reazioni ]]; then
    grep -q 'GL idle poses=128' "$log"
    python3 analysis/verifica-reazioni.py "$profile" "$log"
fi
if [[ $profile == residui ]]; then
    python3 analysis/verifica-residui.py "$log"
fi
if [[ $profile == arti ]]; then
    grep -q 'GL limbs poses=384 test=1' "$log"
    grep -Eq 'GL VGA frame=120 .*outside=0 HUD mismatches=0' "$log"
    for row in '102 3 7' '138 2 12' '174 1 14' '210 2 13'; do
        read -r tick region bank <<< "$row"
        grep -Eq "GL impact frame=$tick zone=$region agents=4 contacts=4 metal=[2-3] bank=$bank$" "$log"
    done
    grep -q 'GL impact frame=120 zone=3 agents=4 contacts=0 metal=0 bank=0' "$log"
fi
if [[ $profile == ferite ]]; then
    grep -q 'GL falls poses=384 test=1' "$log"
    grep -q 'GL wear frame=96 agents=4 stage=1 falls=0 arcs=0' "$log"
    grep -q 'GL wear frame=128 agents=4 stage=2 falls=0 arcs=3' "$log"
    grep -q 'GL wear frame=148 agents=4 stage=3 falls=0 arcs=3' "$log"
    grep -q 'GL wear frame=220 agents=4 stage=3 falls=4 arcs=0' "$log"
    grep -Eq 'GL VGA frame=120 .*outside=0 HUD mismatches=0' "$log"
fi
if [[ $profile == tiro ]]; then
    grep -Eq 'GL combat poses=96 layers=(448|784|976|1168|1680|1936)' "$log"
    grep -Eq 'GL VGA frame=120 .*outside=0 HUD mismatches=0 lamps=[1-9]' "$log"
    awk -v mode="$mode" '
    BEGIN {split(mode,d,"x")}
    /^GL combat frame=/ {
        for(i=3;i<=9;i++){sub(/^[^=]*=/,"",$i);$i+=0}
        tick=($3-42)%24
        phase=(tick<6 || tick>=14)?0:(tick<8?1:(tick<10?2:3))
        if($5<0 || $5>=96 || int($5/8)%4!=phase || $9!=(tick>=6 && tick<10) ||
           $6<1 || $7<0 || $7>=d[1] || $8<0 || $8>=d[2])exit 1
        poses[$5]=1; frames[$3]=1
    }
    END {if(length(poses)!=96 || length(frames)!=96)exit 1}' "$log"
fi
if [[ $profile == ballistica ]]; then
    python3 analysis/verifica-balistica.py "$log" ${SWFX_NO_SPILL:+--off}
fi
if [[ $profile == raffica ]];then
    python3 analysis/verifica-raffica.py "$log"
fi
if [[ $profile == ricarica || $profile == raffica ]];then
    python3 analysis/verifica-postfuoco.py "$profile" "$log"
fi
if [[ $profile == ricarica || $profile == mira || $profile == traverso ]];then
    python3 analysis/verifica-mira.py "$profile" "$log"
fi
if [[ $profile == manovra ]]; then
    python3 analysis/verifica-manovra.py "$log"
fi
if [[ $profile == falcata ]]; then
    python3 analysis/verifica-falcata-gl.py "$log"
fi
if [[ $profile == corsa ]]; then
    grep -q 'GL motion running=576 impact=96' "$log"
    grep -q 'GL brass frame=48 shots=3 air=3 bounce=0 rest=0' "$log"
    grep -Eq 'GL brass .*bounce=[1-9].*rest=[1-9].*late=[1-9].*hit=1' "$log"
    awk '
    /^GL combat frame=/ {
        for(i=3;i<=9;i++){sub(/^[^=]*=/,"",$i);$i+=0}
        tick=($3-42)%24; bank=int($5/96)
        if(bank<1 || bank>7 || $9!=(tick>=6 && tick<10))exit 1
        if(bank==7){
            if($4!=2 || tick<14)exit 1
            hits[int($5/8)%3]=1
        }else {
            stride[bank]=1; heading[$5%8]=1; grip[int(($5%96)/32)]=1
        }
        seen[$3]=1
    }
    /^GL brass frame=/ {
        for(i=3;i<=10;i++){sub(/^[^=]*=/,"",$i);$i+=0}
        if($4>0 && $4!=3)exit 1
        emitted+=$4
        if($5+$6+$7>emitted)exit 1
    }
    END {if(emitted!=24 || length(stride)!=6 || length(heading)!=8 || length(hits)!=3 ||
        length(grip)!=3 || length(seen)!=96)exit 1}' "$log"
fi
