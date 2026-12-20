# Syndicate Wars Enhanced

[![License GPLv3+](https://img.shields.io/badge/license-GPLv3%2B-49b6a5)](LICENSE)
[![Linux i386](https://img.shields.io/badge/Linux-i386-6778d9)](#build-on-linux)
[![OpenGL 3.3](https://img.shields.io/badge/OpenGL-3.3-405c88)](analysis/opengl/renderer.c)
[![Development preview](https://img.shields.io/badge/status-alpha-e18b48)](#scope-and-limitations)

**An unofficial, source-based expansion for Syndicate Wars on Linux.** Shoot through a damaged wall, open a passage for your squad and watch defenders abandon the exposed side. Follow individual agents from the cryo lab to the street, where their equipment, implants and weapon condition affect how they fight.

[Italiano](#guida-in-italiano) · [Build](#build-on-linux) · [Controls](#controls) · [Gallery](#inside-the-dossier) · [Tests](#verification) · [License](#license-and-credits)

![A notification appears above the four agents in London](analysis/grafica/dossier-notifica.png)

> **Bring your own game data.** This repository contains the modifications, graphics generators, documentation and tests. You need a working SyndWarsFX data installation made from a copy of Syndicate Wars you own. No retail data or executable is included.

## What changes in a mission

### A city that reacts to combat

Uzi, minigun and long-range rifle shots lose energy as they travel. The impact angle, surface and ammunition determine whether a round stops, passes through or ricochets. Glass can throw secondary fragments. Concentrating fire on one area weakens it while the rest of the wall can still protect someone.

| Local damage | Structural failure |
| --- | --- |
| ![Exposed rooms and remaining sections of a facade](analysis/grafica/vga-ala-144.png) | ![Smoke, debris and explosions during a collapse](analysis/grafica/vga-ruin-130.png) |
| The damaged facade reveals individual rooms. | Sections fall in stages and debris can obstruct a street. |

**Try it in London.** Perforate two nearby points low on the same long wall. Wait for the panel to release, then give a ground-level move order beyond the opening. Leave some room between the aim points. Hitting the same hole repeatedly will not widen it. Narrow cuts can admit bullets while stopping a larger character.

[Ballistics clip](analysis/grafica/coperture.mp4) · [Retreat drill](analysis/grafica/tattica.mp4) · [Encirclement drill](analysis/grafica/aggiramento.mp4)

### Routes, flanking and coordination

A local A* planner compares street routes with paths through breaches. It checks the width and height of a passage, avoids burning cells and solid fallen objects, and adds a cost for rubble. Fighters can yield at a doorway or choose another opening.

Up to four armed enemies in the same faction can coordinate around an agent they have already acquired. One holds the front while the others look for positions on the two flanks and behind the target. A moving target, an obstruction or loss of allegiance can invalidate a route. Existing mission logic still governs target acquisition.

The London clips are scripted demonstrations with the four player sprites. The orange marker in the formation drill represents a virtual target. Separate tests exercise autonomous decisions on controlled maps.

### Pixel art at multiple zoom levels

| Agents in action | Street life |
| --- | --- |
| ![Agents firing on the London map](analysis/grafica/vga-tiro-062.png) | ![Civilians around a city monument](analysis/grafica/vga-folla-dopo.png) |

The VGA mode maps the rendered scene to a 256-colour palette. The OpenGL backend combines a 2×2 sampling grid, edge smoothing and procedural surface materials. Agents keep their long coats and uncovered heads. Walking, aiming, recoil, turns, falls and recovery use directional poses. The renderer adds cartridge cases, muzzle flashes, reflected light, dust, glass and fading footprints.

The [sprite generator](analysis/opengl/sagome.c) produces the animation sheets locally. [Metro](analysis/opengl/metro.c) and [Neon](analysis/opengl/neon.c) generate clothing, vehicle and city materials. Generated sheets stay out of version control.

## Inside the Dossier

![Four agent portraits](analysis/grafica/dossier-ritratti.png)

Press **Shift + F9** at the base or in a single-player mission. Use **Tab** to change pages and **Esc** to return. The interface and the detailed field manuals are in Italian.

| Career | Cybernetic clinic |
| --- | --- |
| ![Career page with portrait, experience and specialization](analysis/grafica/dossier-carriera.png) | ![Implant diagnostics and body diagram](analysis/grafica/dossier-innesti.png) |
| Track identity, experience and specialisation. | Review costs, compatibility, recovery time and active modules. |
| **Weapon workshop** | **Achievements** |
| ![Weapon workshop showing a detailed pixel-art minigun](analysis/grafica/dossier-officina.png) | ![Achievements grid with locked and unlocked icons](analysis/grafica/dossier-traguardi.png) |
| Tune six weapon families, change loads and manage heat, wear and repairs. | Discover 88 achievements in 11 categories. Locked entries conceal their title and icon. |

The squad page holds three loadout plans for each of four positions. Buying equipment uses campaign credits and checks availability. Weapon tuning and progression follow the agent. Save the campaign after making changes.

[Open the local gallery after cloning](analysis/grafica/dossier.html) · [Workshop demonstration](analysis/grafica/dossier-officina.mp4) · [Implant demonstration](analysis/grafica/dossier-innesti.mp4)

## Build on Linux

The current target is a Linux host with **32-bit x86 support**, GCC/G++ multilib, SDL2 and an OpenGL 3.3 driver with 32-bit libraries. The graphics generators run on the host. A 64-bit-only toolchain cannot link this port.

1. Prepare the development packages. On Debian-family amd64 systems with i386 already enabled, the following package names are a starting point. Check the [upstream build notes](https://github.com/swfans/syndwarsfx/blob/bb499d836c8b0ed463a8df9eb1e047033b2c9f43/README.md) for your distribution.

   ```bash
   sudo apt install git make autoconf automake pkg-config gcc-multilib g++-multilib \
       python3 python3-polib libpng-dev libpng-dev:i386 libsdl2-dev:i386 \
       libgl-dev:i386 libopenal-dev:i386 libvorbis-dev:i386 libogg-dev:i386 \
       libwildmidi-dev:i386
   ```

2. Clone into a path without spaces and build. The first run needs network access to retrieve the pinned engine revision. Allow several hundred MiB for generated artwork in addition to the compiler output and game data.

   ```bash
   git clone https://github.com/Indr1d-C0ld/Syndicate-Wars-Enhanced.git
   cd Syndicate-Wars-Enhanced
   JOBS=4 ./prepare.sh
   ```

   The script checks out [SyndWarsFX at bb499d8](https://github.com/swfans/syndwarsfx/tree/bb499d836c8b0ed463a8df9eb1e047033b2c9f43), applies the widescreen patch, configures a separate build, links the OpenGL backend and generates the visual packs. It stops if an existing source or build tree would be overwritten. `JOBS` controls the sprite generation workers.

3. Link a **prepared SyndWarsFX data directory** containing `config.ini` and the installed `conf`, `data`, `language`, `levels`, `maps`, `qdata` and `sound` directories. Keep any installed music and intro directories alongside them. Replace the example path with your local installation.

   ```bash
   ln -s /absolute/path/to/your/syndwarsfx-data analysis/work/port
   ./avvia-gl.sh --vga --ambiente 1280x720
   ```

4. For a sharper view on a larger display, try the compact HUD and larger labels.

   ```bash
   ./avvia-gl.sh --vga --ambiente 1920x1080 --compatto --testo-grande --luci --dettaglio
   ```

### Launch options

| Option | Effect |
| --- | --- |
| `--vga` | 256-colour rendering, sprite and effect packs, HD geometry and antialiasing |
| `--ambiente` | Single-player street simulation, destruction, breaches and tactical navigation |
| `--hd` / `--aa` | HD materials and geometry / additional edge smoothing |
| `--texture=NAME` / `--sprite=NAME` | Load a local pack from `mods/NAME` |
| `--af=8` | Request 8× anisotropic filtering for the material pack |
| `--compatto` / `--testo-grande` | Compact HUD / larger labels |
| `--help` | List launcher and widescreen options |

Supported presets are `960x540`, `1280x720` and `1920x1080`. Place graphical options before native FX arguments.

### Controls

| Key | Action |
| --- | --- |
| Mouse wheel or Home / End | Zoom out or in |
| F7 | Restore automatic zoom |
| F8 | Toggle widescreen and 640×480 |
| Delete / Page Down | Rotate the view |
| Insert / Page Up | Tilt the camera |
| Shift + F9, Tab, Esc | Open Dossier, switch page, close |
| Q / E | Change achievement category |
| A / M in Officina | Change accessory / ammunition |
| R, then Enter in Officina | Review and confirm a repair |
| Space in Innesti | Toggle the selected implant boost |

### Saves and troubleshooting

Back up existing profiles and campaign saves before testing. The launcher sets `XDG_CONFIG_HOME` to `analysis/work/profiles-gl` for the GL build. The Dossier uses SDL's preference directory, typically `~/.local/share/Melchior/SyndWars/` on Linux. Keep `dossier.dat` and its agent sidecars together with the corresponding campaign saves.

- **Missing pack** — run `./analysis/genera-materiali.sh` from the repository root.
- **Missing maps or language** — check the target of `analysis/work/port` and confirm that the original port can load your installation.
- **Linker reports incompatible libraries** — check the i386 development packages and the 32-bit OpenGL driver.
- **Code changes** — close the game and run `./analysis/compila-gl.sh`. Rerun the material generator only after changing its inputs.

## Verification

Run the following from the repository root after building.

```bash
./analysis/verifica-tattica.sh
./analysis/verifica-spari.sh
./analysis/verifica-macerie.sh
```

The tests cover collision order, selective passage, blocked firing lines, energy loss, route changes, four-sector manoeuvres, fire and debris. [Recorded results](analysis/opengl/prove/navigazione.txt) include an isolated map with controlled targets. The [London capture report](analysis/opengl/prove/aggiramento.txt) records travel, final position errors, palette membership and HUD comparisons.

To reproduce the London drill, run `./analysis/cattura-aggiramento.sh`. It requires installed game data, an X11 session, working OpenGL, FFmpeg and space for temporary frame captures. It writes the demonstration video under `analysis/grafica`.

## Scope and limitations

This is an experimental Linux source release. The tactical planner handles nearby ground-level movement. Long routes, elevated surfaces and vehicles keep the original routing. Only compatible geometry can open a passage. Weapon penetration and ricochets have a bounded number of secondary trajectories. Multiplayer and replays are outside the scope of the new city simulation. The tests do not establish that every mission can be completed.

## Guida in italiano

Per la prima compilazione segui [Build on Linux](#build-on-linux). Dopo aver collegato i dati di gioco, avvia `./avvia-gl.sh --vga --ambiente 1280x720`. Alla base apri Equipaggiamento oppure il criolaboratorio e premi **Maiusc + F9**. Durante la missione puoi consultare il Dossier e controllare lo stato della squadra.

| Manuale | Contenuto |
| --- | --- |
| [Dossier e carriera](analysis/DOSSIER.md) | Identità degli agenti, configurazioni, traguardi e salvataggi |
| [Clinica cibernetica](analysis/INNESTI.md) | Innesti, diagnostica, recupero e potenziamenti |
| [Officina](analysis/OFFICINA.md) | Accessori, munizioni, surriscaldamento e manutenzione |
| [Balistica](analysis/COPERTURE.md) | Materiali, perforazione, schegge e danni ai veicoli |
| [Varchi](analysis/VARCHI.md) | Aperture pedonali, reazioni e tiro di risposta |
| [Navigazione](analysis/NAVIGAZIONE.md) | Ricerca dei percorsi, aggiramento e accerchiamento |

## Contributing

Start with [the renderer](analysis/opengl/renderer.c), [the build overlay](analysis/opengl/extra.mk) and [the movement hooks](analysis/opengl/movement.py). Keep gameplay calculations independent of the current camera. For a bug report, include the mission, launch command, resolution, GPU driver, reproduction steps and expected behaviour. Remove personal paths and never attach game data or saves to a public issue.

## License and credits

The Enhanced project is distributed under [GNU GPL version 3 or later](LICENSE). See [NOTICE](NOTICE.md) for file-level licenses, the original game's ownership and the upstream assembly exception.

Thanks to Bullfrog Productions for Syndicate Wars and to the [SyndWarsFX project](https://github.com/swfans/syndwarsfx) for the Linux port and its ongoing research. This independent modification is maintained by [Indr1d-C0ld](https://github.com/Indr1d-C0ld).
