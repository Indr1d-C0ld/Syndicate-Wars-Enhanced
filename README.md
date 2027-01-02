# Syndicate Wars Enhanced

[![License GPLv3+](https://img.shields.io/badge/license-GPLv3%2B-49b6a5)](LICENSE)
[![Linux i386](https://img.shields.io/badge/Linux-i386-6778d9)](#build-on-linux)
[![OpenGL 3.3](https://img.shields.io/badge/OpenGL-3.3-405c88)](analysis/opengl/renderer.c)
[![Development preview](https://img.shields.io/badge/status-alpha-e18b48)](#scope-and-limitations)

**[Italiano](#guida-in-italiano) · [English](#english)**

**Espansione non ufficiale per Linux.** Apri un varco nella città, coordina quattro agenti e scegli quanto investire in armi, innesti e recupero. [Installazione](#installazione-su-linux) · [Manuale](#manuali-tecnici) · [Comandi](#comandi-e-opzioni)

**Tags** · `syndicate-wars` `syndwarsfx` `cyberpunk` `real-time-tactics` `tactical-ai` `pathfinding` `destructible-environments` `pixel-art` `vga` `opengl` `sdl2` `linux` `game-mod`

## English

**An unofficial, source-based expansion for Syndicate Wars on Linux.** Shoot through a damaged wall, open a passage for your squad and watch defenders abandon the exposed side. Follow individual agents from the cryo lab to the street, where their equipment, implants and weapon condition affect how they fight.

[Italiano](#guida-in-italiano) · [Build](#build-on-linux) · [Controls](#controls) · [Civilians](#civilians-in-danger) · [Gallery](#inside-the-dossier) · [Tests](#verification) · [License](#license-and-credits)

![Medal, Uzi service timer, implant monitor and weapon panel in a scripted London scene](analysis/grafica/dossier-notifica.png)

> **Bring your own game data.** This repository contains the modifications, graphics generators, documentation and tests. You need a working SyndWarsFX data installation made from a copy of Syndicate Wars you own. No retail data or executable is included.

## What changes in a mission

### A city that reacts to combat

Uzi, minigun and long-range rifle shots lose energy as they travel. The impact angle, surface and ammunition determine whether a round stops, passes through or ricochets. Glass can throw secondary fragments. Concentrating fire on one area weakens it while the rest of the wall can still protect someone.

| Local damage | Structural failure |
| --- | --- |
| ![Exposed rooms and remaining sections of a facade](analysis/grafica/vga-ala-144.png) | ![Smoke, debris and explosions during a collapse](analysis/grafica/vga-ruin-130.png) |
| The damaged facade reveals individual rooms. | Sections fall in stages and debris can obstruct a street. |

**Try it in London.** Perforate two nearby points low on the same long wall. Wait for the panel to release, then give a ground-level move order beyond the opening. Leave some room between the aim points. Hitting the same hole repeatedly will not widen it. Narrow cuts can admit bullets while stopping a larger character.

**Street fires and breaches.** With `--ambiente`, an intact wall can keep fire away from a charged installation across the street. Opening a gap may give both your team and the flames a new route. Each burning cell tries to spread once, after 12 simulation turns. The wind sets the order of the four neighbouring cells. If a wall blocks one direction the fire tries another, reaching up to two cells, or one in rain. A breach must already be open where the line between cell centres crosses the wall. A spark needs less room than an agent. [Street fire in London](analysis/grafica/vga-incendio-strada.png) · [Test results](analysis/opengl/prove/incendi.txt)

**Moving after a fire.** On the first turn without flames, the route planner and retreating guards can use that patch of street again. Each patch burns for 48 turns in rain, 60 in snow or 92 in dry weather. The dark mark remains for another 50 turns and prevents immediate reignition. Loose rubble still slows movement and solid slabs can block the way. A secondary pressure wave leaves a building at least one health point. A prolonged fire can still bring down a weakened structure.

![London street at turns 90 and 120, with seven burning patches on the left and four on the right](analysis/grafica/vga-riapertura.png)

**Check the street before you move.** In a single-player mission with `--ambiente`, press **Ctrl + Shift + F** to turn on **FUOCO**. Press again for **URGENZE**, which hides only the fire discs with more than 12 turns left. A third press turns it off. This setting resets with each mission and stays out of saved games. The monitor is unavailable in network games and replays.

**12T** covers the next 12 simulation turns. With both route guides off, the strip below the monitors shows the key to the street markers.

| Marker | What to look for |
| --- | --- |
| **FIAMMA** · Coral rim | The number inside the disc counts down the turns until the flames go out. |
| **RISCHIO** · Amber badge with clipped corners | The number counts down to a possible ignition. Two light bars on the sides flag a charged installation that could explode. |
| **SPENTO** · Turquoise check | For 12 turns after the flames go out, the check marks the patch even through lingering smoke. An amber dash below it means rubble still slows movement. Solid obstacles can still block the way. |

![Street fire forecast in London with countdowns and markers for recently extinguished fires](analysis/grafica/vga-previsione-incendi.png)

Read each row from left to right. At turn 14 the two charged patches could ignite in six turns. By turn 60 seven fires are burning. At turn 90 **URGENZE** shows just the one with ten turns left. The lower row follows the same street at turns 100, 116 and 124. The first check appears in the smoke. The last four fires go out together, leaving rubble on two of the four patches.

**Compare routes before changing orders.** Press **Shift + F7** for the controlled agent or **Ctrl + F7** for the squad. Press **Ctrl + Shift + 9** to request previews. **ORDINI** checks the remaining path from each agent’s position. **STIME** checks every valid preview from its original starting point, even without a white frame. A digit flags an agent whose path crosses a patch that could catch fire. A dash means no warning for that slot.

![Four examples of the fire monitor, with a legend or separate warnings for orders and previews](analysis/grafica/dossier-esiti-fuoco.png)

These are four separate examples of the same strip. In the third, `ORDINI -2-4` flags the current routes of agents 2 and 4, while `STIME 1-3-` flags the alternatives for 1 and 3. In squad view, press **Ctrl + Shift + 8** to inspect the available alternatives one by one. The monitor checks where the paths go without predicting when agents will get there. It leaves movement orders and breach reservations intact.

The forecast follows existing street fires. It accounts for wind gusts, weather, elevation, walls, scheduled breach openings and the limit of 32 simultaneous fires. New explosions or fires spreading from buildings can change the picture.

[Ballistics clip](analysis/grafica/coperture.mp4) · [Retreat drill](analysis/grafica/tattica.mp4) · [Encirclement drill](analysis/grafica/aggiramento.mp4)

### Civilians in danger

**Check the pavement before firing a second burst.** With `--ambiente` in single player, a near miss from an Uzi, minigun or long-range rifle can send a pedestrian running. A bystander around the corner may then see the runner and follow suit. Give people room to clear the line of fire or change your angle before firing again.

![Three views of the same pavement before and during a street fire](analysis/grafica/evacuazione-civili.png)

*Mission 3, controlled test. Two impulsive pedestrians run from the fire on turn 64. The witness in blue sees them on turn 68, hesitates for three turns and then follows. All three were already on the street.*

**Keep an eye on the side street.** Two or three pedestrians can form a group if they stay close, can see one another and walk in similar directions for a while. They try to stay together. If a fire splits them up, someone may cross your line of fire again to rejoin a companion once the danger passes. If they lose sight of each other, they can briefly head for the last place they saw their companion. Obstacles and remembered danger can prevent a reunion.

The game checks the bullet’s path up to its first contact. A wall can shield pedestrians from this reaction. Nearby street fires, building collapses, falling debris and explosions from overheated vehicles can also set people running. After four simulation turns, a person still fleeing a direct threat can alert up to two nearby pedestrians who can see them. They warn companions first, with helpful runners giving wounded pedestrians even higher priority. Distance breaks ties. Witnesses cannot pass the alarm on again.

A pedestrian who sees a companion die nearby may flee and remember the spot. This reaction does not spread the alarm. A long separation, persuasion or a new mission order can break a bond. Group members stay independent and keep their original faction. Saves do not store these bonds.

![Pedestrians in green and tan walking together, separated after a scare and closing the gap again](analysis/grafica/gruppi-civili.png)

*Mission 3. Follow the pedestrians in green and tan in this [11.5-second clip](analysis/grafica/gruppi-civili.mp4). A third pedestrian joins them before a simulated near miss. After the alarm, the original pair close the gap from 390 to 156 map units between turns 220 and 236. Their third companion is still away at the end of the test.*

**Watch where people go after the shooting stops.** Each pedestrian remembers up to two danger spots. They may take a detour while fleeing or steer clear of the same corner once they resume walking. They can still use that street if it is the only way out. Each person keeps the same temperament throughout the mission. Memories fade over time. The table counts turns since the pedestrian last sensed danger at that spot.

| Temperament | What to look for | Memory in simulation turns |
| --- | --- | ---: |
| Cautious | Favours an exit that puts a wall between them and the threat. | 224 |
| Impulsive | Favours distance from the threat and forgets the spot sooner. | 112 |
| Hesitant | May freeze for up to three turns after seeing someone flee or when a bullet passes nearby. Immediate danger cuts the pause short. | 160 |
| Helpful | Alerts wounded bystanders first. Once clear of danger, may slow down so one of them can catch up. | 192 |

![The same pedestrian at the same instant, on the ordinary route at left and after a detour at right](analysis/grafica/memoria-civili.png)

*Mission 3, turn 152. On the left the pedestrian crosses the road normally. On the right a simulated near miss on turn 127 prompted a 45° detour nine turns later. The pedestrian has resumed walking in both runs. Danger spots are forgotten when the mission resets and are never written to saves.*

During the first 24 turns of a flight, a helpful pedestrian can ease back to 75% of their usual pace while a wounded companion trails behind. The companion must be able to run and receives no healing. Check both sides of the street before you fire again, even if the first runner has reached cover.

Runners try to avoid stretches of street likely to catch fire. A blocked step can make them turn, and a dead end can still trap them. These reactions work with the fire monitor off. They need no new key and leave the save format unchanged. Ordinary timed walks can be interrupted. The simulation skips persuaded people, passengers, pedestrians with movement restrictions or conditional orders, and people or groups identified in mission objectives. Network games and replays keep the original behaviour.

### Routes, flanking and coordination

A local A* planner compares street routes with paths through breaches. It checks the width and height of a passage, avoids burning cells and solid fallen objects, and adds a cost for rubble.

**Send an agent past a street fire.** With `--ambiente`, give a ground move order to a safe spot on the far side of the flames. The local planner can take a side street even when no wall has been breached. A new fire on the direct line can trigger another search after a failed attempt. Change the destination to redirect the agent. Orders outside the 160–3,072 unit range, a burning destination or a failed detour leave movement to the original controller.

![An agent skirts the fire below, then switches to the upper street as the flames spread](analysis/grafica/deviazione-incendio.svg)

**When fire spreads.** The planner checks the remaining turns of an active ground order. If a later street catches fire, the agent can switch sides before reaching the blocked corner. The destination stays the same. The squad shares two searches per turn, so another agent may have to wait. If both sides are blocked, pick a different destination.

In the [recorded test](analysis/opengl/prove/navigazione.txt), the cyan route runs below the first fire in panel 01. When that street catches fire in panel 02, the route moves above it. The dashed lines show the blocked options. Each large square spans 256 map units.

**Find a way past a collapse.** With `--ambiente`, click a safe spot beyond a fallen slab or a heavy object that has come to rest. A foot agent can now take a side street even without a fire or a breach. If another piece lands farther along the route, the guide hides the blocked path and the agent can change course before reaching the obstruction. The destination stays put.

![Two recorded routes from A to B. The first avoids a fallen slab. The second avoids a heavy object that has landed on the first detour.](analysis/grafica/deviazione-detriti.svg)

Loose rubble slows a step. Only a solid obstacle across the path can trigger this detour. It works with the guide off and shares the usual two searches per turn. The same 160–3,072 unit range applies. If the destination itself is blocked, choose nearby open ground.

**Cutting corners.** With `--ambiente`, the local planner checks every street tile the route enters, even when a diagonal clips just one corner. A fire on the next leg can interrupt the approach to a breach. An agent already on a burning tile can still leave it. Touching a vertex alone keeps the diagonal open if the walls, debris and ground permit it.

**Clear streets.** The OpenGL build starts each tile collision check with no contact. An empty tile could previously stop a walker for several steps as the route changed direction. This also applies to ordinary walking outside the local planner.

**See the detour.** In single-player with `--ambiente`, press **Shift + F7** to see how the agent under direct control will cross a breach or skirt a fire or fallen object. Follow the pulsing cyan arrows to the gold diamond. The trail updates on a successful detour and disappears while the route is blocked. Ordinary movement and enemy plans stay hidden. The guide starts off each mission. Press the shortcut again to hide it. F7 alone still resets zoom.

![The London formation drill shows the route to the far side of the orange practice target](analysis/grafica/percorso-tattico.png)

**Compare squad routes.** Press **Ctrl + F7** with `--ambiente` to see which agents will use the same breach or take different paths around a fire. Match the arrows to the numbered destinations. Agent 1 uses cyan, 2 amber, 3 pink and 4 lime. When several agents share a destination, their numbers appear side by side. Switch agents without losing the overview. **Shift + F7** returns to the controlled agent’s route. Repeat the active shortcut to hide the guide.

![Four coloured paths and numbered destinations in the London formation drill](analysis/grafica/percorsi-squadra.png)

Both views use existing local routes. They issue no orders and run no extra searches. The squad shares 64 markers for active routes. On long routes, arrows spread out to leave room for every destination. The London drill uses a virtual target to show all four routes together. In play, only valid ground orders handled by the local planner appear.

**Identify teammates at a narrow exit.** When two destinations appear close together on screen, their numbered circles slide apart horizontally. Each keeps its colour and depth. If several agents share one point, read their numbers from left to right. The arrows still lead to the actual destinations. Use the numbers to request a detour, even when the agents are approaching the same doorway.

![Four separate destination numbers above converging arrows in a London drill with four nearby virtual goals](analysis/grafica/mete-vicine.png)

**Keep track of a destination at the edge of the screen.** With **Ctrl + F7**, follow the arrows as you pan the camera. While a target is still in view, its number moves just inside the top or bottom edge. If the squad panel covers the circle, the game looks for a clear spot nearby. The arrows still point to the original destination. Once the target leaves the screen, its number disappears.

The London drill shows the upper edge on the left and the lower edge on the right, both at twice their original size. Notice how 1 sits below the weapon panel while 2 fits alongside it. Buildings, vehicles and large panels can still hide a number.

![Two pairs of numbered destinations near the upper and lower screen edges](analysis/grafica/mete-bordi.png)

**Read the numbers beside the scanner.** When two destinations meet the right edge of the radar or the vertical bar on the left, the circles can slide right together. Read them in their original left-to-right order, then follow the arrowheads to see where each agent will stop. The coloured rings still identify the same agents.

The first crop shows 1 and 2 alongside the status bar. The second shows 3 and 4 beside the radar. A destination deep under the radar can still be hidden. Pan the camera to reveal it.

![Four squad numbers clear the left status strip and the radar, with each pair still in order](analysis/grafica/mete-radar.png)

**Spot rubble before you reach it.** Read the cyan trail from right to left in the image. **One amber bar** warns that the route crosses debris before or at the next arrow or destination. **Two bars** mean the ground under that arrow is already covered. The tip keeps the agent’s colour. A clear stretch pulses as usual.

Both guides follow the bends between arrows, even when the squad shares fewer markers. The warning updates as debris appears or clears. A very short stretch between the agent and the first arrow can still go unmarked. If fire cuts the route, the trail disappears until a safe path is available.

![A single amber bar leads into the double bars on the cyan route to destination 1](analysis/grafica/percorso-macerie.png)

**Allow time for a crossing.** A step starting on rubble covers three quarters of its usual distance before collision checks. This also applies when an agent follows a detour or a guard retreats, even with the guide off. A longer route on clear ground can be faster. The monitor compares distances in map units, so check the arrows before choosing.

![The same moment in London. Agent 1 is closer to the goal on the clear street at left than on rubble at right](analysis/grafica/passo-macerie.png)

**Choose another way to the same point.** If the arrows lead into enemy fire, keep the guide on and press **Ctrl + Shift + F7** before you reach the obstacle. The controlled agent looks for a route around the other side of a burning tile that blocks the direct path. For a wall, the agent looks for another opening. In squad view the command still applies to just the agent you control.

**Choose a side after a collapse.** If the first detour takes an agent into a sniper’s line of sight, request another route before the agent passes the slab. The planner tries the opposite side of the nearest solid object blocking the direct line to the destination. A fire on that line or a breach still to cross takes priority. The planner checks for a usable path. You decide which side offers cover.

The arrows change only if the planner finds another usable route. A narrow or blocked second opening leaves the original route intact. A new destination replaces the request. Holding the keys does not trigger repeated searches. A new fire or a falling object that blocks the route takes priority over a manual request. Ordinary movement and combat manoeuvres are outside this command.

![Two recorded ground orders. The solid line goes around the other side of a fire or through a second opening to reach B](analysis/grafica/percorso-alternativo.svg)

**Reroute a teammate while you cover the street.** In single player with `--ambiente`, open the squad guide with **Ctrl + F7**. Keep control of agent 1 and press **Ctrl + Shift + 3** to ask agent 3 to find another way to the same point. Use the number beside the destination, **1–4** on the top row or keypad. You can give each agent a separate request. The squad still shares two searches per turn.

The shortcut leaves your selection alone. An empty slot, an unconscious agent or an agent without a current tactical route to a point will ignore the request. Release the digit before asking again.

**Read the route decision.** After either request, look below the implant and weapon panels. **IN CODA** means the agent is waiting for a search. **ALTRO LATO** confirms a change of side around a fire or solid object. **NUOVO VARCO** confirms a different breach. **VIA INVARIATA** means the agent is keeping the current route.

**How much time will you save?** When an agent changes route, **T** compares estimated travel time on the new path with the old one. Both distances in map units (**U**) start from the same position. Agent 02 still has 1,168 units to cover but avoids 256 units of rubble. **T-7%** means the trip should take about 7% less time. Agent 03 takes another breach and adds 55 units to the trip. **T+4%** means it should take slightly longer.

The estimate for a route change uses the ground conditions at the time of the search and assumes a steady pace, reduced to three quarters over rubble. **T 0%** means the times are equal after rounding. Injuries, queues at breaches and fresh collapses can change the actual time. The thin line counts down 32 simulation turns. Squad view shows a separate result for each agent.

![Four example messages showing a pending search, a flank change saving 7% of travel time, a breach taking 4% longer and an unchanged path](analysis/grafica/dossier-esiti-percorso.png)

**Compare two paths before giving an order.** Press **Ctrl + Shift + 9** on the top row or keypad. The single guide (**Shift + F7**) checks the agent you control. The squad guide (**Ctrl + F7**) checks each agent with a tactical route to a point. Agents keep moving and the arrows still show the path they are following.

**STIMA LATO** compares the two sides of a fire or solid obstacle. **STIMA V 0>1** compares two breaches and counts the other agents heading for each one. Here agent 02 could save 4% of the travel time but would join agent 01 at the same breach. Agent 03 could save 7% by going around the other side of a fire.

The preview lasts up to 32 simulation turns. To change route, press **Ctrl + Shift + F7** or use **Ctrl + Shift + 1–4** in squad view. The new order recalculates the path from the agent’s latest position. Previewing leaves pending orders in place.

![Three previews before a route change. Two breaches with a teammate at the alternative opening and a change of side saving 7%](analysis/grafica/dossier-esiti-stima.png)

**Watch the other agents at the breaches.** In a **Ctrl + Shift + 9** preview the number on the left counts teammates still heading for your current breach. The number on the right counts those heading for the alternative. The numbers update as agents cross, change orders or become unable to continue. Only active orders count. You can compare routes without reserving either opening.

Follow agent 02 through three readings. **0>1** in orange means the faster breach has more traffic. When the teammate crosses, **0>0** in white shows both openings are free of squad traffic. Another teammate heads for 02’s current breach, so **1>0** in cyan favours the alternative. **T-4%** stays the same throughout. It estimates walking time and excludes the wait.

![Agent 02 sees the alternative breach clear, then a teammate heads for the current breach](analysis/grafica/dossier-esiti-flusso.png)

In squad view, try **Ctrl + Shift + 1** while watching agent 02. If 01 changes breach, 02’s counts update without restarting the preview. In the two-breach test, switching 01 twice moved 02’s counts from **0>1** to **1>0** and back.

**See the alternative on the street.** Turn on the single guide with **Shift + F7**, then press **Ctrl + Shift + 9**. The cyan arrows show the active order. Ivory dots trace the alternative from the position where you asked for the estimate. The two paths share one destination. Squad view starts with the estimates in the individual readouts.

The dots disappear if the estimate expires or either route becomes blocked. Ask again after moving to see a fresh comparison. Arrows, rubble warnings and the destination take priority. Scene effects can leave room for fewer dots or none. The [London drill](analysis/opengl/prove/percorso-stima.txt) shows two approaches around the same point.

![Cyan arrows mark the active route and ivory dots show a second approach to the same destination](analysis/grafica/percorso-stima.png)

**Check the road before taking the turn.** On the proposed route an **amber ring** warns of rubble between that point and the next dot or the destination. A **solid amber disc** marks ground where the agent walks at three quarters of normal speed. The markers update even if a wall falls after the comparison.

![An amber ring leads into solid discs on the rubble along the proposed left route. The cyan arrows still point right](analysis/grafica/percorso-stima-macerie.png)

**Inspect a teammate’s alternative without taking control.** Press **Ctrl + F7** for squad routes and **Ctrl + Shift + 9** for a comparison. Once the estimates appear, press **Ctrl + Shift + 8** to trace one alternative on the road. A white frame marks the agent’s number in the readout. Each new press advances in slot order, skipping pending, expired and blocked routes. Press once more after the last result to hide the dots. The keypad works too.

![The white border around 02 identifies the preview being inspected. All three estimates stay visible](analysis/grafica/dossier-esiti-scelta.png)

**Find the same agent on the street.** Look for a dark number on an ivory disc at the destination. The rim keeps the colour of the agent’s arrows. In the London example, follow the cyan rim around **1**. The other three numbers stay white on dark discs. The highlight follows the preview, then clears when the comparison ends.

The destination stays highlighted even when the dots are missing. The frame in the readout identifies the agent when the destination is off screen. Browsing keeps the original timer and breach assignments. It does not run a new search. **Ctrl + Shift + 9** starts a fresh comparison and hides the dotted line. To request a route change, use **Ctrl + Shift + 1–4** for the agent you want.

![The ivory disc with a cyan rim marks destination 1. The other destinations keep their dark centres](analysis/grafica/percorso-stima-squadra.png)

On long routes, follow the dotted line even when all 64 active markers are in use. The preview can add up to 63 dots underneath the arrows. In the London drill below, look left of agent 1 for the alternative past the rubble. Only this test uses tighter arrow spacing.

![Four routes with 64 active markers and an 18-dot alternative leading to destination 1](analysis/grafica/percorso-stima-densa.png)

**Find the biggest time saving.** After **Ctrl + Shift + 9** in squad view, press **Ctrl + Shift + 6** on the top row or keypad. The frame jumps to the live preview with the largest percentage saving. It considers detours around hazards and skips any breach with more teammates heading for it than the current one. Ties go to the lowest agent number. If no eligible route saves time at the precision shown, the frame and dots disappear. The estimates stay on screen.

Here 03 could save 7% by skirting rubble. The 4% saving for 02 would add a teammate at the breach. Press **6** again with the same modifiers to compare the latest figures. The highlight stays on the chosen agent between checks, while the preview is valid. Press **Ctrl + Shift + 7** to request a fresh speed check for that agent alone.

![The white frame marks agent 03 with a 7% saving. Agent 02 would join a busier breach](analysis/grafica/dossier-esiti-vantaggio.png)

**Look for a quieter breach.** When two agents are converging on one opening, you may prefer to split them up even if one has to walk farther. In squad view (**Ctrl + F7**), request previews with **Ctrl + Shift + 9**, then press **Ctrl + Shift + 5** on the number row or keypad. The frame and dotted path show which agent could avoid the most teammates by taking a different breach. Ties favour the lower walking time percentage, then the lower agent number.

In the example, 01 and 02 could each go from sharing an opening to having one to themselves (**1>0**), at a cost of **4%** more walking time. The frame picks 01. The faster detour for 03 goes around an obstacle and leaves the queue unchanged. To send 01 another way, press **Ctrl + Shift + 1**. That order searches again from the current position. Recheck the traffic before redirecting another teammate.

**Ctrl + Shift + 5** only selects a preview. Press it again to compare the latest counts. If no live preview reduces traffic, the highlight clears. Orders, reservations, direct control and preview deadlines stay unchanged.

![Agents 01 and 02 could each avoid one teammate for 4% more walking time. The tie goes to 01](analysis/grafica/dossier-esiti-coda.png)

**Split up only if the other breach is still quieter.** With a gate preview framed in squad view, press **Ctrl + Shift + Minus** on the keyboard or keypad. The planner checks a fresh route for that agent alone. It can accept a longer walk, but only if fewer teammates are heading for the other opening when the search runs. A preview around an obstacle, an expired estimate or an empty selection issues no order.

In the example, **VARCO 1>0** confirms that 01 has changed course. The extra walking time is **T+4%**. Agent 02 continues along the original route. Their preview now reads **ORA V 0>1** because switching would put them behind 01 again. If the teammate had already cleared the opening before the check, **CODA 0>0** would have kept 01 on course. The counts measure other agents approaching the breach and exclude waiting time.

If you request two splits in the same turn, the second check takes the first agent’s new route into account. Two agents sharing a breach can therefore separate without both switching to the same alternative. While a split is queued, a new preview or a speed check leaves it in place. A direct **Ctrl + Shift + 1–4** order for that agent takes priority.

![After the split, 01 takes a quieter breach, 02 sees the queue reverse and 03 keeps the flank preview](analysis/grafica/dossier-esiti-separa.png)

**How much of each path crosses rubble?** With either guide open, request a preview with **Ctrl + Shift + 9**. Press **Ctrl + Shift + R** to switch between total distance (**U**) and distance on rubble (**M**), both in map units. Read the current path on the left and the alternative on the right. For 03, **256 > 0 M** in cyan means the detour would avoid all 256 units of rubble. Red means more rubble and white means equal distances on rubble.

Both measurements start where the comparison began. If the street changes, the preview updates without extending its deadline. In **M** view, **ORA** also flags a change in either rubble distance. **T** still compares walking time for the whole trip, excluding waits at breaches. Closing the guide restores **U**.

![Three previews showing more, equal and less ground covered on rubble. Agent 03 could avoid 256 map units of rubble](analysis/grafica/dossier-esiti-macerie.png)

**Find the teammate who could avoid the most rubble.** Press **Ctrl + Shift + M** in squad view. The guide skips busier breaches and frames the live preview with the biggest reduction in **M**. Ties favour the lower **T** percentage, then the lower agent number. A match switches the display to **M**. If no path qualifies, the frame clears. Press again to check the latest figures. This shortcut leaves all orders intact.

![The white frame picks agent 03, the only one whose alternative crosses less rubble](analysis/grafica/dossier-esiti-filtro.png)

**Change course only if the new route crosses less rubble.** With a valid preview, press **Ctrl + Shift + Plus**. The **=** key and keypad **+** also work with the same modifiers. In squad view this checks only the framed agent. In single view it checks the agent you control. The planner searches again from the current position. It accepts a slower route if the rounded distance on rubble falls and the breach is no busier.

Here 03 gets **MENO DETRITI** and changes sides. For 01 and 02, **SCARTATA** means the proposed route crosses as much rubble or more. **CODA 0>1** would keep the agent on course if the detour avoided rubble but led to a busier breach. **VIA INVARIATA** means the search found no alternative.

![01 and 02 keep their routes. Agent 03 switches to a side clear of rubble and saves 7% of walking time](analysis/grafica/dossier-esiti-pulito.png)

**Check what is waiting.** Next to **IN CODA** you can see which search is pending. For the same agent, a higher priority request takes precedence. The order from highest to lowest is **ALTERNATIVA** (direct reroute), **MENO CODA** (quieter breach), **MENO DETRITI** (less rubble), **MENO TEMPO** (faster route) and **STIMA** (preview).

![Four pending searches, one each for a preview, a faster path, a quieter breach and less rubble](analysis/grafica/dossier-esiti-richieste.png)

**Withdraw a pending search.** Press **Ctrl + Shift + Backspace** to cancel queued requests for the controlled agent in single view or for everyone in squad view. This covers previews, faster routes, routes with less rubble, quieter breaches and direct requests for another path. Agents continue moving. Completed previews keep their timers and any change of course already made stands. If no request is waiting, nothing changes.

The planner can run two searches per turn. Here 01 and 02 have their estimates when you press the shortcut. Only 03 shows **RICERCA ANNULLATA** (search cancelled), with a white bar that runs down over 32 simulation turns.

![Agents 01 and 02 keep their estimates while 03 withdraws the pending search](analysis/grafica/dossier-esiti-annulla.png)

**Try a faster route for the framed agent only.** In squad view, use **Ctrl + Shift + 9** to compare paths, **Ctrl + Shift + 8** to frame a teammate and **Ctrl + Shift + 7** to request a fresh check for that agent. The top row and keypad both work. You keep control of the same agent. The other agents keep their orders and their previews continue on their original timers. If the frame is absent or the preview is no longer valid, the shortcut issues no order.

The agent keeps moving while the request waits. The planner searches from the agent’s current position and checks the street and breach traffic again. It changes course only if the new estimate saves time at the displayed precision and the other breach has no more teammates heading for it than the current one. In the example, 02 could save 4%, but **CODA 0>1** means joining a teammate at the other opening. Agent 02 stays on course. If the teammate clears that opening before the check, the same saving can justify a change. Use **Ctrl + Shift + 0** to check everyone in squad view.

![Only agent 02 receives a queue warning. Agents 01 and 03 still show their estimates](analysis/grafica/dossier-esiti-mirato.png)

**The faster route can change while you walk.** During a **Ctrl + Shift + 9** preview, both single and squad guides update **T** as rubble appears or clears on either route. **ORA LATO** and **ORA V** flag a change in the rounded percentage or in either queue. If a detour around a fire uses a different breach, the guide rechecks both queues even during a flank preview. In **M** view, a change in either rubble distance also triggers **ORA**. **STIMA** returns when the figures match the initial comparison.

Follow agent 03 through three moments in the same preview. Both paths measure 1,168 map units. With rubble on the current road the detour saves 7%. When both roads are clear they take the same time. With rubble on the detour alone it would take 7% longer.

![Three readings for agent 03 as the estimate changes from T−7% to T 0% and then T+7% at the same distance](analysis/grafica/dossier-esiti-fondo.png)

Both paths are measured from the point where you requested the preview. Repeat the command to start from your current position. The comparison lasts up to 32 turns and disappears if either path is blocked or your agent has crossed the current breach. Accepted and declined orders keep the figures from the decision.

**Change route only if it saves time.** After a collapse, press **Ctrl + Shift + 0** on the top row or keypad. With the single guide (**Shift + F7**), this checks the agent you control. With the squad guide (**Ctrl + F7**), each agent following an active detour to a point compares their route with one alternative. You keep your selection and everyone keeps their destination.

An agent only switches sides or breaches when **T** shows a saving of at least 1% after rounding. **SCARTATA** means the agent kept the current path. The second distance and **T** describe the rejected alternative. In the example, agent 02 avoids a pointless switch and 03 avoids a longer trip. Agent 04 takes the closer breach. To change route for cover even if it takes longer, use **Ctrl + Shift + F7** or **Ctrl + Shift + 1–4**. A pending manual request takes priority.

![Four time comparisons. Agents 01 and 04 change route while 02 and 03 keep their current paths](analysis/grafica/dossier-esiti-tempo.png)

**Keep the breaches clear.** With **Ctrl + Shift + 0**, an agent keeps their current route if more teammates are heading for the faster opening. **CODA 0>1** means nobody else needs the current opening and one teammate still has to cross the proposed one. In the example, agent 02 could save 4% on an empty street. Instead, 02 stays on the current path and leaves the closer breach to agent 01.

If the counts are equal, travel time decides. Try again once the first agent has crossed. To use the same opening anyway, request a manual change. For example, press **Ctrl + Shift + 2** in squad view for agent 02.

![Two breaches. Agent 01 rejects the slower path and agent 02 leaves the closer opening to agent 01](analysis/grafica/dossier-esiti-varchi.png)

**Squad movement.** Give two agents movement orders beyond a breached wall and the second can take a nearby opening to avoid queuing. They can still share a single passable breach. Agents waiting their turn resume when the opening clears. An unconscious teammate or one on another floor no longer holds the queue. If you change the destination, the planner can look for another crossing on its next available turn, even if the previous search failed.

**Incapacitated combatants.** An unconscious or off-map guard cannot react to a breach, retreat or fire through the opening. Agents in either state leave both of the planner’s route searches per turn available to active units. When an agent recovers, the planner can consider a standing order without a retry delay caused by a search while unconscious.

**Opening a route.** You can issue a move order before a breach is ready. If the order is still active and the first search failed, a nearby opening wide enough for the agent prompts another search. Agents already following a valid route stay on it.

Up to four armed enemies in the same faction can coordinate around an agent they have already acquired. One holds the front while the others look for positions on the two flanks and behind the target. A moving target, an obstruction or loss of allegiance can invalidate a route. Existing mission logic still governs target acquisition.

At one third health or below, a defender can break formation and back away. The defender compares three escape directions, preferring a clear diagonal over rubble directly behind them. On equal terrain they retreat straight back. Allies with automatic weapons can cover a manoeuvre in short bursts if the acquired target is in range and the first hit on a direct line. A second collapse within 48 turns puts extra stress on a damaged facade. The planner avoids landed slabs until the street reopens.

The London clips are scripted demonstrations with the four player sprites. The orange marker in the formation drill represents a virtual target. Separate tests exercise autonomous decisions on controlled maps.

### Pixel art at multiple zoom levels

| Agents in action | Street life |
| --- | --- |
| ![Agents firing on the London map](analysis/grafica/vga-tiro-062.png) | ![Civilians around a city monument](analysis/grafica/vga-folla-dopo.png) |

The VGA mode maps the rendered scene to a 256-colour palette. The OpenGL backend combines a 2×2 sampling grid, edge smoothing and procedural surface materials. Agents keep their long coats and uncovered heads. Walking, aiming, recoil, turns, falls and recovery use directional poses. The renderer adds cartridge cases, muzzle flashes, reflected light, dust, glass and fading footprints.

**Sprite updates.** The renderer keeps two maps on the GPU for clothing, poses and vehicle details. After the first frame it updates the areas occupied by the current and previous sprites in strips up to 32 rows high. This clears a character’s last position when they move behind a wall. In the [960 × 540 camera rotation test](analysis/opengl/prove/mappe-sprite.txt), these two maps took 16.26 MB of uploads instead of 489.37 MB for full updates. The saving depends on how much of the screen the characters occupy. The figures measure texture data and exclude diagnostic reads. They do not predict frame rate.

Rain and snow follow the mission weather on Earth. Street lights illuminate the precipitation. Rain streaks lean into the same projected wind that carries smoke and dust. Their length follows the apparent speed of the drops. Nearby rain leaves longer trails, and a headwind that slows the fall shortens them. Snow drifts more slowly. Flakes follow the same breeze but sway at two different rates, each with its own timing and a slight vertical bob. Both layers of precipitation keep falling continuously when the animation clock loops during long missions. Ground movement leaves brief splashes or snow spray with `--ambiente`. On wet streets the heel sends out the first ripple. Spray kicked up by the boot lands along the slope of the street. Low droplets land first, while higher ones stay airborne longer under the same gravity. Droplets stretch in the direction they travel across the screen and appear rounder as they slow down. A smaller, fainter ring spreads from the toe as the foot rolls forward. Both follow the slope of the wet road as well as camera tilt and zoom. Turning the agent alone does not stretch the waves. When the highest droplet lands, a small ring spreads from its landing point and fades over four simulation steps. On tactical routes and during manual movement in rain or snow, footprints follow the distance actually travelled after collisions. Feet alternate even when a fast move spans two steps. Waiting at a breach leaves no extra prints. On ramps the heel and toe follow the ground at separate heights. At a sharp ledge the footprint stays on the heel’s level. In snow, loose powder rises behind the boot, slows and drifts with the wind at the moment of contact. The print stays fixed beneath it, with a pale rim around the compressed heel and toe. These prints fade over twice the normal interval and stay aligned with the street as the camera turns. They are visual cues only. The renderer retains the 64 most recent contacts.

**Read the smoke.** With `--ambiente`, street smoke follows the wind throughout its rise. Older plumes keep drifting as the breeze turns. In rain they stay lower. Once the flames die out you can cross the street while the last smoke clears. Rubble can still slow you down.

![London at turns 90, 124 and 151. Flames give way to drifting smoke, then the debris comes into view.](analysis/grafica/vga-fumo-stradale.png)

Run `./analysis/cattura-fumo.sh` to reproduce the [London sequence](analysis/opengl/prove/fumo-stradale.txt). The middle panel shows the first turn with all seven fires out. Each puff lasts up to 27 simulation turns from emission.

**Fire and street lighting.** In this test scene, the orange glow on the left comes from a fire. The air above it bends the image of the road. On the right, a street lamp lights the rain. The haze in the beam and the heat shimmer now move smoothly past the old 256-second animation reset. When the flames die out the shimmer disappears, while the lamp keeps lighting the rain.

On a burning vehicle the orange glow follows the height of the flames as you move or zoom the camera. Brief flashes on the street follow the slope of the ground. The change affects lighting only. Fire damage and the time it takes a vehicle to burn remain unchanged.

| Street lighting and fire | Burning vehicle in VGA mode |
| --- | --- |
| ![An orange reflection on the road and rain lit by a street lamp](analysis/grafica/ottica-pioggia.png) | ![Firelight on a damaged vehicle at 960 × 540](analysis/grafica/vga-fuoco-veicolo.png) |

The [sprite generator](analysis/opengl/sagome.c) produces the animation sheets locally. [Metro](analysis/opengl/metro.c) and [Neon](analysis/opengl/neon.c) generate clothing, vehicle and city materials. Generated sheets stay out of version control.

## Inside the Dossier

![Four agent portraits](analysis/grafica/dossier-ritratti.png)

Press **Shift + F9** at the base or in a single-player mission. Use **Tab** for the next page, **Shift + Tab** for the previous one and **Esc** to return. From Traguardi, Shift + Tab takes you straight to Officina. The interface and the detailed field manuals are in Italian.

**Mouse navigation.** Left-click a tab, category or medal to select it. Clicking the current tab leaves a pending purchase, treatment or repair quote open. Switching tabs cancels the confirmation. The gaps between buttons and rows ignore clicks, as do the black margins around the panel. Horizontal scrolling keeps the current selection. While editing a callsign, press Enter to accept it or Esc to cancel before changing tabs.

**Check the squad at a glance.** In Squadra, Carriera, Innesti and Officina, left-click **01–04** to inspect another agent on the same page. A cross marks local trauma and an hourglass marks recovery time. Both can appear together. A dash marks an empty slot. The highlighted number selects the agent shown in the Dossier. Your field controls stay with the same agent.

![Agent 01 has local trauma and is recovering. The other three show their uniform colours.](analysis/grafica/dossier-agenti.png)

**Right-click an occupied slot** to open Innesti at that agent’s worst injury. Ties follow the body zone list. With no trauma you land on the chest. Press **G** to continue through the squad’s injuries. Switching agents or opening this inspection cancels a pending quote without spending credits. Your drafts are preserved.

| Career | Cybernetic clinic |
| --- | --- |
| ![Vespero’s projected promotion to Elite at 1,100 XP](analysis/grafica/dossier-carriera.png) | ![Implant diagnostics and body diagram](analysis/grafica/dossier-innesti.png) |
| Track identity, experience and specialisation. | Review costs, compatibility, recovery time and active modules. |
| **Weapon workshop** | **Achievements** |
| ![Weapon workshop showing a detailed pixel-art minigun](analysis/grafica/dossier-officina.png) | ![Achievements grid with locked and unlocked icons](analysis/grafica/dossier-traguardi.png) |
| Tune six weapon families, change loads and manage heat, wear and repairs. | Discover 88 achievements in 11 categories. Locked entries conceal their title and icon. |

**Pending notifications.** If several medals unlock during a firefight, open Traguardi and press **D** to dismiss the current notification and all queued ones. The bottom row shows how many remain. During play, reload, cooling and jam indicators stay visible below the medal notification. They return to the top once the queue clears. The number in **T** counts the simulation steps until the weapon is ready, including any queued reload. The bar tracks the current phase. You can still review the medals with **N**. Future unlocks trigger notifications as usual.

**Session medals.** In Traguardi, a yellow **N** marks medals earned since you launched the game. The count at the bottom includes medals whose notifications have faded. Press **N** to cycle backwards in notification order, wrapping from the first to the latest. From an older session’s medal or a locked tile, you start at the latest unlock. Restarting resets the count and keeps your medals in the profile.

**Achievement history.** In Traguardi, press **U** to find the latest medal after a notification. **J** selects the previous unlock and **K** the next, even across categories. Both start at the latest unlock if you select a locked tile. SBLOCCO shows the medal’s position among earned medals, oldest first. Medals earned in the same second are ordered by number. Navigation stops at either end and uses the dates already stored in your local profile.

The career page shows recovery time and each role’s veteran perk. After a successful mission, agents at or below half health need one more victory to recover, or two at or below a quarter. Each remaining victory reduces walking speed by six percentage points, or three for an Infiltration veteran. Reserve agents recover as well. The SWID005 sidecar reads SWID001–004. Keep a backup before saving a campaign with this build, since previous builds cannot read SWID005.

**Promotion forecast.** During a mission, open **Carriera** and select an agent with ← or →. The striped section of the bar shows the XP at stake. **SE VINCI ORA** shows the total the agent would keep if they survived a victory, along with the new rank or the XP still needed to reach it. In the screenshot, Vespero starts at 974 XP. Two qualifying kills and one persuasion would earn 126 XP, just enough to reach Elite. The new rank’s bonuses take effect after victory.

**Damage by weapon type.** In Carriera press **D** to see how the active role and module at the agent’s current rank affect damage dealt (**INFLITTI**) and taken (**SUBITI**). Use ← or → to compare agents. At the base, change roles with **R** and modules with **M**. A veteran marksman with Optics deals 25% more damage with a long-range rifle but takes 5% more from Uzis and miniguns. The table excludes implants, trauma and workshop tuning. Press **D** again to return to the career counters.

![Damage dealt and taken by Vespero with the Optics module](analysis/grafica/dossier-danni.png)

**Recovery forecast.** During a mission, Carriera shows the selected agent’s health and the number of victories still needed for recovery if you win now. A surviving veteran in Support removes two steps of existing recovery instead of one. New wounds are applied afterwards. For example, finishing at 25% health still leaves two steps even with veteran care. The preview does not change the agent’s condition.

The squad page holds three loadout plans for each of four positions. Buying equipment uses campaign credits and checks availability. Weapon tuning and progression follow the agent. Save the campaign after making changes.

![Squadra with a saved plan, a second draft and a credit shortfall](analysis/grafica/dossier-squadra.png)

**Compare alternative loadouts.** In Squadra, use ← or → to choose an agent. Press 1, 2 or 3 or left-click a profile. Each of the 12 profiles keeps its own draft and undo history while the Dossier is open, even if you change agents in another tab. A yellow **BOZZA** marks an edited plan. **BOZZE 01/12** means one plan has unsaved changes across the squad. Switching profiles cancels a pending purchase. Clicking the selected profile or the gap between buttons leaves the draft alone.

Press **L** to restore the saved plan or, for a free profile, the equipment it started with. Z undoes that reset. **S** saves only the current profile. Save each draft you want to keep before closing the Dossier. Closing clears all unsaved edits and histories.

**Share a loadout draft.** In Squadra press B to copy the current plan and quantities, including unsaved edits. Choose a destination with ← or → and 1, 2 or 3, then press V to replace its draft. Paste again for other agents while the Dossier is open. Each quote uses the recipient’s inventory. Pasting cancels a pending purchase and leaves saved profiles, weapons and credits untouched. Press S to save the destination profile. Closing the Dossier clears the copy.

**Undo a draft edit.** In Squadra press Z to undo up to 16 changes and Y to redo them. This includes pasted plans, role suggestions and quantity changes. A new edit clears the redo history. Undo cancels a pending confirmation, but cannot reverse a purchase or overwrite a saved profile.

**Check a loadout before buying.** In Squadra a yellow + marks a shortage. The number beside it is the target quantity. SLOT counts all weapon types the agent would carry, including those kept outside the draft (EXTRA). A red 7/6 means you must free a slot first. RESIDUO estimates credits left after buying the missing items. MANCANO shows the shortfall. Research and stock limits still apply.

**Fit a plan to the available budget.** In Equipment, open Squadra, highlight a weapon in your draft and press F. The planner allocates credits and slots to that weapon first, then works through the other requested items in catalogue order. It trims quantities that cannot be bought, including unavailable research, and keeps requested equipment you already own. It never sells or buys anything. Press Z to undo, S to save the adjusted profile or Enter twice to purchase the missing items.

**Weapon in hand.** After comparing weapons during a mission, press **U** in Officina or click **IN MANO** at the top right to inspect the weapon held by the selected agent. This works even during a reload or jam. It only moves the cursor. If the agent is unarmed or holds a weapon outside the workshop’s six types, the button shows three dashes and the selection stays unchanged. At base, the header still shows credits.

**How many shots before a stop?** In a single-player mission press **Shift + F4** to toggle the weapon panel. It follows the agent you control even when the implant monitor is pinned to a teammate. Each segment represents one round or charge. The white mark on the heat bar shows 60%. Available shortcuts light up in cyan. During cooling, **+** lets you queue a reload and **−** lets you cancel it.

With 14 rounds out of 16 and 69% heat, the Uzi shows **RAFFICA 4**. The fourth shot triggers a stop if the weapon has no time to cool between shots. **DOPO 11 COLPI** predicts an eleven-shot burst once queued service finishes, assuming the same cooling bonuses. While charging a shot, **CARICA** shows progress out of 15. The panel hides when you switch away from the six workshop weapons and starts off each mission.

![Uzi with 14 rounds, four shots before a stop and eleven predicted after service](analysis/grafica/dossier-arma.png)

**Service the weapon without pausing.** In a single-player mission, **Shift + F5** starts early cooling at 60% heat or above. **Shift + F6** reloads a partly spent magazine or cell. During cooling, press **Shift + F6** to queue the reload, then again to cancel it if you need the weapon sooner. An empty weapon still reloads automatically. The shortcuts follow the agent under direct control, independently of the Dossier selection.

The timer shows the total wait. In the London drill below, the Uzi starts cooling for 20 steps. Six steps later, adding an 18-step reload brings the remaining time to 32. **RAFFR. + RIC.** means a reload will follow. The bar tracks the current phase.

![Uzi timer at the start of cooling, after queuing a reload and during reloading](analysis/grafica/dossier-manutenzione.png)

**Mouse controls for field service.** During a mission, click **IN MANO** and compare the times on the buttons below the weapon panel. **F** reloads, **V** cools the weapon and **C** cools it before reloading. Each button shows the total downtime in simulation steps (**T**). The second line compares the expected burst length (**RAFFICA**) and residual heat (**CAL.**) as soon as the weapon is ready. Read these values before committing to see whether a longer stop buys extra shots. Only available actions appear. A left click starts service immediately and the buttons disappear until the weapon is ready.

In the minigun example at 69% heat, cooling takes 20 steps and gives an estimated eight shots. Reloading takes 30 steps and gives nine. Combining both takes 50 steps and gives ten. These estimates assume the current cooling bonuses stay active throughout service and no cooling occurs between shots.

**[Inspection only](analysis/grafica/dossier-consultazione.png).** If the agent is unconscious or off the map, you can still inspect weapons and press **U** to find the one in hand. The line below the weapon panel explains why **F**, **V**, **C** and **Q** are unavailable. Heat continues to dissipate. Work already in progress, including a queued reload, continues without playing handling animations. Once the agent is active and on foot again, you can resume servicing the weapon in hand.

**[Charging a shot](analysis/grafica/dossier-carica.png).** When a laser, electrolaser or beam weapon is charging, press **U** in **05 Officina** to see the charge on a 15-segment meter alongside the agent’s remaining energy. The Dossier pauses the action. Press **Esc** to return to the mission and finish the shot. **F**, **V** and **C** stay unavailable until the game resolves the shot, even if you have already released the trigger. Checking the meter costs no energy and leaves the charge intact. Holding the trigger on an automatic weapon still allows normal servicing.

**Tactical reload.** Before leaving cover, open **05 Officina** in a mission, select the weapon marked **USO** and press **F**. The magazine or cell refills after the normal reload time shown in simulation steps. An extended magazine adds seven steps. The countdown runs when play resumes, so the agent cannot fire that weapon immediately. Reloading requires an agent on foot and a partially used weapon. It cannot interrupt cooling or clear a jam. Automatic reload remains available.

**Early cooling.** At 60% heat or above, select the weapon marked **USO** in Officina and press **V** while on foot. The weapon stops firing for 20 simulation steps and finishes at or below 17.5% heat. Use a lull in combat to avoid the automatic 32-step shutdown at 100%. Cooling leaves ammunition, wear and accumulated jam risk unchanged. It cannot interrupt another action on the weapon.

**Cool and reload.** If you have time behind cover, press **C** in Officina with the weapon in hand while on foot. The weapon needs at least 60% heat and a partially spent magazine or cell. Check the combined downtime beside C before committing. After 20 cooling steps, the normal reload starts automatically. A standard minigun takes 50 steps in total, or 57 with an extended magazine. The weapon stays blocked through both phases. Wear and accumulated jam risk carry over.

**Queued reload.** During manual or automatic cooling, press **Q** or click the button on the weapon diagram to add or cancel the follow-up reload. The button shows how many steps you add or save. If you need to fire sooner, cancel the reload and use the remaining rounds once cooling ends. You must be on foot with the weapon in hand and a partially spent magazine or cell. Cooling continues unchanged. A mandatory reload when empty or a reload already in progress cannot be cancelled.

**Compare weapons in the field.** In Officina, the list shows the estimated burst without cooling beside each carried weapon’s wear. Yellow `1 COLPO` means the next shot would trigger a stoppage. Red `42 T` means the weapon is already blocked for another 42 steps, including any follow-up reload. Compare alternatives at a glance while paused. Selecting a row leaves the weapon in hand unchanged.

**Burst estimate.** Select a carried weapon in Officina during a mission. The bottom line predicts how many shots you could fire before the first interruption if the weapon had no time to cool between shots. The count includes the shot that triggers the interruption. The panel names the cause and totals the downtime in simulation steps, including any follow-up reload. If the weapon is already blocked, it shows the remaining time. Actual firing cadence and cooling can change the outcome.

**Returning to fire.** During a stoppage, the last line in Officina previews [the weapon when it is ready again](analysis/grafica/dossier-ripresa.png). After the remaining time, it shows rounds or cells available, expected heat, the next burst length and what would interrupt it. The estimate holds current cooling bonuses constant during service and assumes no cooling between shots in the burst. While venting, use **Q** to compare the forecast with and without a follow-up reload.

**Partial repair.** In Equipment, open Officina, select a carried weapon and press **S**. The [quote](analysis/grafica/dossier-parziale.png) covers only wear above the jam threshold. Taking a minigun from 60% to 55% costs 100 credits. A veteran marksman’s precision rifle uses a 70% threshold. Press **Enter** to pay or use the arrows to cancel. The next shot can put wear over the threshold again. Use **R** for a full repair.

**Stretch the repair budget.** In Equipment, open Officina and press **B** or click **RIDUCI ENTRO BUDGET**. The quote covers as many of this agent’s carried weapons as possible, starting with the cheapest repairs to their jam thresholds. Equal prices favour the highlighted weapon, then list order. Each weapon above threshold shows its partial price. **LIM** marks the ones included.

With 110 credits, you can cover the minigun alone for 100 or split the same amount between two weapons. The initial quote picks the Uzi for 40 and the veteran marksman’s rifle for 60, leaving 10. To service the minigun instead, press **1**, **3**, then **2** or right-click those rows. Clearing every row keeps partial pricing active. **B** recalculates, an arrow cancels and **Enter** pays only if you can afford every LIM row. An over-budget quote stays editable.

![Two of three weapons back to threshold for 100 credits, with 10 left](analysis/grafica/dossier-budget.png)

**Custom repair quote.** Open Officina from Equipment. Each worn weapon shows its repair price. **Right-click** a row or press **1–6** to add or remove it from the full repair order without moving the selection. Left-clicking a row selects it and cancels the quote. You can also start with **R**, **G** or **T**. For example, press **T**, then **2** to exclude the minigun if it is marked REV. The quote shows your remaining balance or the credit shortfall. **Enter** confirms the REV rows. An arrow key cancels the order. Both methods skip missing or undamaged weapons and leave a partial quote opened with **S** unchanged.

**Priority repairs.** In Equipment, open Officina and press **G** to quote only the selected agent’s equipped weapons above the wear threshold for jams. The threshold is 55%, or 70% for a veteran marksman’s precision rifle. A weapon exactly at the threshold stays out of the quote. Check the REV marks and total before pressing Enter. An arrow key cancels the quote. If funds are insufficient, the entire order is cancelled.

[Open the local gallery after cloning](analysis/grafica/dossier.html) · [Workshop demonstration](analysis/grafica/dossier-officina.mp4) · [Implant demonstration](analysis/grafica/dossier-innesti.mp4)

### Cybernetic clinic and laboratory

At the base, open the cryo lab and use **Shift + F9 → 04 Innesti**. Five native implants supply eight branches. The eyes draw from the neural circuit. The spine and blood system share the chest circuit. Switching off a circuit saves energy but suspends all the modules that draw from it. Original implants retain their native effects.

| Diagnostic scan | Module selection |
| --- | --- |
| ![Zoomed view of artificial muscle and neural hardware](analysis/grafica/dossier-zoom.png) | ![Eight laboratory branches and the ocular prototype selector](analysis/grafica/dossier-laboratorio.png) |

**First installation.** Research the basic chest implant in the original game. Select Torace, use + or − to choose a level and press Enter twice to confirm the operation. Win a mission to earn a component. Return to the lab, press L, select Torace, select Cuore and use E followed by Enter to develop the design. Press Enter twice to install it. The heart draws four additional energy units per pulse. When powered, it restores one health point every 32 simulation steps up to 60% of maximum health.

Each victory earns one component for the squad. Each deployed agent can contribute up to four more through qualifying eliminations or successful persuasion of faction members from another group. Agents, zealots, high priests and punks qualify. Civilians grant no components. The **Carriera** page previews each agent’s contribution. For example, persuading three qualifying targets without firing a shot earns four components on victory if the rest of the squad contributes none.

Designs are shared across the campaign. Research stages cost 1, 3 and 5 components and require the previous stage in the same branch. The first choice requires a level-one implant, later choices need at least level two. Installation also costs campaign credits. Choice zero removes the module without a refund. Installation or removal takes at least 32 simulation steps to recover.

| Branch | First design | Second design | Prototype |
| --- | --- | --- | --- |
| Legs | Shock absorbers halve local injury severity | Sprint adds 12% speed above half energy | Soft steps suppress visual tracks |
| Arms | Stabilizers shorten the recoil animation | Servomotors add 8% automatic weapon damage against people | — |
| Chest | Assisted heart restores 1 HP every 32 steps below 60% health | Battery saves 20% on other circuits | EuroCorp reactor cools weapons faster |
| Neural | Coprocessor reduces persuasion cost by 10% | Reflexes shorten stress faults by 25% | — |
| Skin | Reactive plates reduce RAP damage by 18% | Insulation reduces beam damage by 10% | Church camouflage darkens the suit |
| Eyes | Thermal silhouettes | Night vision | Central 2× magnifier |
| Spine | Neural interface halves neural stress | Coordination adds 5% speed with powered legs | — |
| Blood | Nanorepair restores 1% wear every 64 steps below total failure | Ion filter halves interference duration | — |

**Field diagnostics.** A power check runs every 16 simulation steps and protects 10% of maximum energy by default. ON indicates a request. ATTIVO means the circuit actually received power. A circuit can also be in recovery, waiting for energy or temporarily disabled. Electrical hits on installed neural hardware can interrupt neighbouring circuits. Ion filtering applies to electrical interference. Neither camouflage nor soft steps changes enemy detection.

**Adjustable reserve.** During a mission, press **B** in Innesti to cycle through 10%, 25% and 50% of maximum energy. Each agent starts at 10% every mission. Raise the reserve to keep energy available for weapons. With 270 energy out of 1,000 and a 25% reserve, implants can spend up to 20, including the priority circuit. The preview updates immediately and the next pulse uses the new limit. Other equipment can still draw on the reserve.

**Reading the minimum.** In a mission, **MIN** below the energy gauge shows how many whole units the implants must leave available. The game rounds the reserve up. With 1,536 capacity, a 10% reserve protects 154 units. At 161 energy a level-one chest circuit that needs 8 waits. At 162 it can run and leave exactly 154. The same limit applies to priority, isolation and a single pulse. If another device draws energy below this minimum, the reserve indicator turns orange and the implants wait.

![Chest circuit waiting with 161 energy, 154 reserved and 7 available for an 8-unit pulse](analysis/grafica/dossier-riserva.png)

**Emergency power.** During a mission, open Innesti, select an ON circuit and press **P**. You can give a second ON circuit priority with **2** or by right-clicking the priority button below the diagnostics. The numbered markers beside ON show the order for this agent. The `+` and `-` signs show which circuits should run at the next pulse.

If the available energy cannot cover every ready circuit, the agent tries the two marked circuits together, then the first alone, then the second alone. For example, give the chest battery first priority and night vision second. With the setup below, a margin of 19 powers both, 11 keeps the chest running and 9 keeps only night vision. The battery discount applies only when the chest receives power. The full group resumes automatically when it fits above the reserve.

![A 19-unit emergency pulse for the chest and neural circuits against 39 units of demand](analysis/grafica/dossier-priorita.png)

Press **2** again on the second circuit to remove it. Press **P** on it to swap the order. Press **P** on the first circuit to clear both priorities. Switching a circuit off with Space also clears its priority, including the second choice if you switch off the first. Isolation still limits power to one circuit. Each agent starts the next mission without priorities.

**Monitor one agent in the field.** In Innesti or Moduli during a mission, press **M** or left-click the energy readout in the upper right. Close the Dossier to follow that agent’s next pulse while you control someone else. The monitor sits below medal notifications and weapon timers. Press **M** again on the same agent to hide it, or on another agent to transfer it. Each mission starts with the monitor off.

![Time until the pulse, expected draw and remaining energy below the weapon timer](analysis/grafica/dossier-monitor.png)

In this example, **19/39** means the agent can spend 19 of the 39 units requested. **DOPO 100** is the projected balance. The five indicators stand for legs, arms, chest, neural and skin circuits. A `+` predicts power, a `-` marks a request that will wait, and an unmarked label means the circuit is off or absent. **SOSPESO** indicates standby and **SINGOLO** a queued pulse. Firing before the next check can change the forecast.

**Manage a teammate’s implants without pausing.** Take control of the scout and press **Shift + F1** to pin their implant monitor. Switch to another agent to cover the scout. **Shift + F2** now suspends or resumes the scout’s circuits at the next pulse. While **SOSPESO** is showing, **Shift + F3** queues one pulse. Press it again before the countdown ends to cancel. Resuming continuous power also clears the queue.

Check the agent number on the monitor. **Shift + F2** and **Shift + F3** only affect the agent shown there. With the monitor hidden they have no effect. **Shift + F1** on the same agent hides the monitor, or transfers it if you control someone else. Moving or hiding the monitor preserves each agent’s orders. Weapon controls still follow direct control.

The [London drill](analysis/grafica/dossier-notifica.mp4) below shows normal operation, standby, a single pulse queued and the return to standby. With 119 energy and a reserve of 100, the chest battery and neural circuit share the 19 available units. Energy drops only when the pulse fires. If the reserve prevents the pulse, the order expires.

![Implant monitor cycling through normal, standby, single pulse and standby with 100 energy left](analysis/grafica/dossier-impulso.png)

**Power controls with the mouse.** In a mission, left-click a zone in Innesti or a branch in Moduli, then use the buttons below the diagnostic panel. **P** sets priority, **I** isolates the circuit, **B** cycles the reserve, and **S** suspends or resumes power. **U** becomes available on standby. Highlighted buttons show the current settings. These buttons remain available when a save alert appears.

**Switch a circuit directly.** During a mission, right-click a row in Innesti or Moduli to select it and toggle its circuit, just like pressing **Space**. Branches that share a circuit switch together. For example, turning off Eyes also cuts power to the neural branch. Switching off takes effect immediately and clears priority and isolation for that circuit. Switching on requests power at the next eligible pulse. Right-clicking the body diagram only selects a zone. In the cryo lab, right-clicking a row still opens the treatment comparison.

**Circuit standby.** During a mission, open Innesti and press **S** to suspend all optional circuits for the selected agent at the next pulse. This saves energy while travelling, at the cost of temporarily losing effects such as ocular modes and movement bonuses. ON requests stay intact. You can adjust the reserve, priority and isolation while on standby. Press **S** again to resume at the next pulse using the current settings, subject to available energy and circuit health. Standby ends with the mission.

**Restart preview.** While on standby, the Innesti zone list shows what would happen if you pressed **S** now. The **SE RIATTIVI** row shows the projected draw against demand at the next pulse, the energy left and whether the selected zone would receive power. Try changing the reserve or priority before restarting. The estimate uses current energy and accounts for faults and recovery timers that expire by that pulse. The preview itself draws no energy.

![Circuit standby with a restart preview](analysis/grafica/dossier-sospensione.png)

**Single pulse.** While on standby, press **U** in Innesti to allow just the next power check. Press **U** again to cancel or **S** to resume continuous operation. For a brief look in the dark, isolate the neural circuit with night vision and queue a pulse. Eligible circuits receive power for up to 16 simulation steps. The usual reserve, priority, isolation and fault rules apply. If the check cannot power anything, the request expires without a charge or an automatic retry.

**Temporary isolation.** In the field, select an ON circuit in Innesti and press **I**. From the next pulse, only that circuit and its modules can draw energy. For example, keep night vision running while scouting without spending energy on leg servos. If the isolated circuit fails or cannot afford the pulse, all optional circuits stay off. Press **I** on a different ON circuit to switch, or on the same one to restore the group. Turning off the isolated circuit with Space also ends isolation. Isolation preserves ON requests and priority. Each agent starts every mission in group mode.

**Power preview.** In the field, open Innesti and try different circuits while the game is paused. **IMPULSO TRA** counts simulation steps until the next power check. A `+` beside ON predicts power at that check and a `-` predicts standby. With 5 steps left, a circuit that clears a fault in 5 steps can already count towards demand. One needing 6 steps must wait. The two numbers after the countdown show projected cost and total demand, including any battery discount. For example, `9 / 44` with 109 energy and a reserve of 100 means only the priority circuit would run, leaving 100. The preview spends no energy. Conditions can change before the next pulse.

**Compare modules.** In the laboratory, use + or − to preview the entire circuit’s energy draw per 16 simulation steps. With a level-one chest and a heart, selecting nanorepair shows `12 > 17` because both modules share the chest circuit. The preview assumes the minimum implant level if an upgrade is needed. The price covers the module alone. Previewing a change spends no credits or components.

**Plan research.** Select an unfinished design to see the first missing prerequisite, the total component cost of all remaining stages up to that design and the shortfall. With thermal imaging already researched, the magnifier still requires night vision (3) and its own design (5). With five components in storage, you need three more. Select each stage separately and press E, then Enter, in the cryo lab. Prototypes exclusive to another faction show their restriction instead of a price.

**Circuit stress.** In a mission, each segment below an implant level represents one stress point. The strip turns amber at 50% and orange at 75%. Select a zone to read its exact value. At 12, 15, 18 or 21 points for levels 1 through 4, the circuit fails temporarily, gains wear and resets its stress. With 15/18 on the neural circuit, another three points would disable powered optics. Stress clears between missions. Wear persists.

**Squad injuries.** In Innesti, press **G** to cycle through injured zones from grade 3 down to grade 1, even during a mission. Ties follow agent number and then the zone order on screen. From the modules panel or a healthy zone you start with the most severe injury. From an injured zone you move to the next injury, wrapping back to the first. The shortcut cancels any pending quote without spending credits.

**Squad triage.** Open **Innesti** or **Moduli** in the cryo lab and press **D**. You can also click **Triage** next to the name when no quote is open. The five body columns show trauma grades. **FISIO** shows how many sessions would finish recovery. The cost for each agent includes every injured zone at 600 credits per grade and 900 per session. Physiotherapy counts only once per agent. Repairs and implants are excluded. In this example the squad needs 9,300 credits for full treatment and is 4,800 short.

Press **1–4** or click a name to open a plan for the worst injury. Ties go to the leftmost zone. Click an injury grade to treat a different zone. If the agent only needs physiotherapy, select the name to open a plan on the chest. Empty slots and healthy agents are inactive.

Press **D** to return to the same plan with quantities, limit, forecast and history intact. Selecting another patient or zone by name, number or injury grade opens an empty plan. Triage cancels pending confirmations for individual procedures and blocks **Enter**. Leave the table and confirm a treatment to pay.

![Four-agent triage showing multiple injuries, recovery alone and a healthy squad member](analysis/grafica/dossier-triage.png)

**Who benefits most from treatment?** In the triage injury table, press **5** for walking speed or **6** for damage against people. The buttons show the agent, immediate gain in percentage points and price. The clinic checks all occupied slots against available credits and any spending limit on your open plan. It chooses the largest gain for one agent, then the lower cost, then more local treatment and finally the lower slot number. Walking speed includes leg treatment and physiotherapy, with the smaller recovery penalty for veteran Infiltrators. Damage depends on arm trauma.

With a 1,500-credit limit, agent 01 can regain eight points of walking speed for 1,500 credits. Agent 02 can regain four points of damage for 1,200. Click a proposal or press its key to open an editable plan. When switching patient or zone through a proposal, the new plan keeps the limit and starts its own history. **8** undoes the suggested quantities. **Enter** pays only in the plan. **5** and **6** adjust the limit there. If you are comparing victories, press **7** first to see the offers.

![Treatment offers under a 1,500-credit cap for the first two agents](analysis/grafica/dossier-triage-priorita.png)

**Choose who gets treated.** Press **8** in triage or click **Confronta**. The first agent could regain eight points of walking speed for 1,500 credits. If agent 03 needs to keep up on the next mission, one physiotherapy session restores six points for 900 credits. Choosing 03 leaves another 600 credits available. Each offer is a separate plan under the same spending limit.

Click an offer, or press **Left** for walking speed or **Right** for damage, then **1–4** for the agent. The bars use a scale of 18 percentage points for speed and six for damage. **GRADI** counts the grades of leg or arm trauma treated. **FISIO** counts sessions. With **MAX** selected, **5** and **6** choose the largest gain in their column. Press **8** to return to injuries or **D** to resume your draft unchanged. Confirm with **Enter** only after reviewing the individual plan.

![Agent 03 can regain six points of walking speed for 900 credits, alongside the offers for 01 and 02](analysis/grafica/dossier-triage-confronto.png)

**How much can you set aside for the next mission?** In this example, press **−** twice to lower the limit from 1,500 to 1,200 and then 900 credits. The clinic skips intermediate prices that would leave all offers unchanged. Agent 01 now gains six points of walking speed from one physiotherapy session instead of eight from combined treatment. Agent 02 can recover two points of damage for 600. With 4,500 credits on hand, **RISERVA 3600 CR** is the minimum you’ll have left if you choose one offer. Choosing 02 leaves 3,900.

Use **+** to raise the limit or **B** to restore the starting amount. The three buttons work with the mouse. You can try different amounts even without a draft. The comparison respects both available credits and any existing plan limit. Picking an offer carries the displayed limit into the plan. Leaving the comparison without picking one discards the temporary limit. On the same draft, **8** undoes the new limit and quantities together. On a new draft, undo clears the quantities and keeps the limit. The comparison itself never spends credits.

![A temporary limit of 900 credits leaves at least 3,600 in reserve. The second agent needs only 600](analysis/grafica/dossier-triage-riserva.png)

**Who gets back to full speed?** In triage press **8** and read **PENALITÀ** from left to right. The first figure is the penalty now, the second is what would remain after the proposed treatment. Cyan shows how many points the agent would recover. Orange shows the remaining loss. The figures cover injury and convalescence, including the smaller walking penalty for veteran Infiltrators. Weapon and implant bonuses are separate.

With a 900-credit limit, agents 01 and 03 would each regain six points of walking speed. Their outcomes differ. Agent 01 would still be 12% slower. Agent 03 would walk without an injury penalty. To help 03 keep up, press **Left**, then **3**, and review the plan before paying.

Lower the limit to 600 and **MINIMO 900 CR** shows the cheapest treatment that could improve 03’s walking speed. Press **+** to bring it back within budget if funds and the original plan allow it. **NESSUNA PENALITA** means injuries do not affect that attribute. Neither cell opens a plan. If **PIANO CAMBIATO** appears, the draft no longer matches the patient or diagnosis. Return with **D** and review the patient before preparing another plan.

![At 600 credits, agent 01 can reduce the walking penalty from 18% to 16%. Agent 03 needs at least 900 credits for physiotherapy](analysis/grafica/dossier-triage-soglia.png)

**Restore an agent’s full walking speed or damage.** In triage press **8**, then **9** or click **OBIETTIVO MAX** to switch to **ZERO**. With the same 1,500-credit limit, **5** now suggests agent 03. Spending 900 removes the entire walking penalty. Agent 01 needs 3,600 for that result. **MANCANO 2100 CR** is the gap against your limit, even if the squad has more money. Restoring agent 02’s damage against people would cost 1,800, so **6** stays inactive.

**ZERO** keeps only offers that clear the selected penalty. Walking speed may require both leg treatment and physiotherapy. Damage only requires arm treatment. **5** and **6** choose the cheapest qualifying offer. Ties favour a larger gain, then more local treatment, then the first agent in roster order. You can still pick another eligible agent. **−** and **+** step through prices for complete treatments. Press **9** again to compare partial gains under the same limit and in the same column. Reopening the comparison starts in **MAX**. In the individual plan, **9** still redoes an edit.

![Under a 1,500-credit cap, only agent 03 can clear a penalty. Agent 01 needs another 2,100 credits and agent 02 needs 300](analysis/grafica/dossier-triage-zero.png)

**Can treatment wait until the next victory?** Press **V** or click **Attesa** in the **8** comparison. Each row shows what it would cost to clear the walking penalty on the left and the damage penalty on the right. Read each group from left to right. **OGGI** is today’s cost, **VITTORIA** assumes an ordinary win, and **SUPPORTO** assumes a win with a deployed veteran Support agent who survives. The bars show the fraction of today’s cost still due. White fits your current budget, orange exceeds it and cyan **0 CR** means natural recovery would be enough.

At a 1,500-credit limit, agent 01’s walking treatment falls from 3,600 to 2,100 after an ordinary victory. With veteran Support it would cost just 600. Agent 02 could fully recover damage for 1,200 after an ordinary win. Agent 03 could regain full speed without paying. These are separate estimates. They assume unchanged funds, no treatment before departure, no fresh injuries and enough health for normal recovery. They exclude unrelated injuries and do not check whether you actually deploy a veteran.

Press **V** again to return to the same column, objective and spending limit. The forecast blocks purchases and changes to your treatment plan. Use **7** for the squad’s total bill across all body zones.

![After one win the second agent’s arm treatment fits the budget, while the third agent recovers full speed naturally](analysis/grafica/dossier-triage-attesa.png)

**Can everyone recover the same ability within one budget?** In **Attesa**, read down a single column. **SQUADRA CR** totals the cost of clearing that injury penalty for all included agents. **SALDO BUDGET** subtracts that total from the available treatment budget, respecting the plan and comparison limits. Cyan shows what would remain. Orange shows the shortfall. No credits change hands.

After an ordinary win, a 1,500-credit limit would leave you 600 short of restoring the whole squad’s walking speed. Restoring damage against people would leave 300. For a tighter test, go back with **V**, set **MAX** with **9** if needed, lower the limit to 600 with **−** and press **V** again. Under **SUPPORTO**, both balances read **+0**. Each goal would use all 600 credits.

**Can you afford both goals?** Read **PASSO + DANNO** at the bottom of **Attesa**. Each scenario shows the combined price in gold followed by the signed balance. Leg treatment, physiotherapy and arm treatment draw on a single budget. The estimate counts each session once. With veteran Support, **1200 −600** means restoring both abilities would still leave you 600 credits short. Other injuries are outside this estimate.

![With 600 credits and veteran Support either goal fits on its own. The combined estimate shows a 600-credit shortfall](analysis/grafica/dossier-triage-saldo.png)

**Plan for just the agents you need.** In **Attesa** press **1–4** on the number row or keypad, or click a name. Each press or click switches that agent between **INCLUSO** and **ESCLUSO**. All individual prices remain visible. Only included agents count towards the individual and combined totals. **0** or **Tutti** restores the whole roster. Empty slots are ignored.

For example, with 1,500 credits, press **1** and **4** to compare agents 02 and 03 together. **2 SU 4** means two of four agents count. They could recover full walking speed today for 900 credits, leaving 600. Their damage penalty would cost 1,800 to clear today or 1,200 after an ordinary victory. Their combined treatment would cost 2,700 today, 1,200 after an ordinary victory or 600 with veteran Support.

Press **V** to adjust the spending limit in the offers view, then **V** again to check the same group. The filter only affects this forecast. It leaves treatment offers, the open plan and mission assignments unchanged. Leaving the comparison resets the filter.

![Only agents 02 and 03 count towards the forecast. Restoring their speed today would leave 600 credits, while restoring damage would require 300 more](analysis/grafica/dossier-triage-gruppo.png)

**Keep your exclusions when the group costs too much.** In **Attesa**, select the agents, goal and scenario you want to compare. **G** considers only the agents marked **INCLUSO**. Press **G** or click **RIDUCI** to keep the largest affordable subset. The clinic favours lower cost, then lower agent numbers. **M** still searches the entire roster.

In the example above, treating both penalties for 02 and 03 today would cost 2,700 credits. With a 1,500-credit limit, **G RIDUCI A 1/2** keeps 03 for 900 credits and leaves 600. Agent 04 stays out even though treatment would be free.

**GRUPPO OK** means the current group fits. **FUORI BUDGET** means nobody in the selection fits. **GRUPPO VUOTO** means the selection is empty. In each case **G** keeps your selection. This changes only the forecast. You can still edit the group with **1–4** or restore everyone with **0**.

![After G, only 03 remains in the forecast at 900 credits. The whole-roster M button still offers two agents](analysis/grafica/dossier-triage-ridotto.png)

**Revisit a group under a different scenario.** In **Attesa**, press **Z** or click **ANNULLA** to undo a change to the group. Press **Y** or click **RIPETI** to redo it. The numbers on the buttons show how many steps are available in each direction. The clinic remembers the last 16 changes made with **1–4**, the names, **0**, **G** or **M**. A command that leaves the group unchanged uses no step.

After reducing the pair to 03 with **G**, select **VITTORIA** and press **Z**. The forecast brings back 02 alongside 03 and keeps **VITTORIA** selected. The pair now costs 1,200 credits, leaving 300 of the 1,500 limit. Press **Y** to compare 03 alone again.

The clinic recalculates the bill using the current goal, scenario and spending limit. You can visit the offers with **V**, change the limit and return without losing these steps. Choosing a different group after undoing a step clears the redo list. Leaving the comparison clears the group history. The treatment draft, its own undo history and your credits stay untouched.

![Undo restores 02 and 03 under Victory with 300 credits left, two undo steps and one redo step](analysis/grafica/dossier-triage-annulla.png)

**How many agents could regain both abilities before departure?** In **Attesa**, with **OGGI** selected on the **PASSO + DANNO** row, press **M** or click **MAX OGGI**. The button shows the largest number of agents who could have full walking speed and damage against people within today’s budget. It considers the entire roster, including anyone you previously excluded. Agents who already meet both goals count at zero cost. The clinic picks the cheapest group of that size and breaks ties by lower agent number.

With 1,500 credits, **2 SU 4** selects 03 and 04. Agent 04 already meets both goals. A 900-credit physiotherapy session would restore 03’s walking speed and leave 600 credits. At a 600-credit limit only 04 qualifies. The button lights up when the current group matches the suggestion. After changing the limit, press **M** again to apply the new suggestion. Use **1–4** to adjust it or **0** to include everyone. The forecast spends no credits and assigns nobody to a mission.

![Max oggi selects 03 and 04. Their combined treatment today costs 900 credits and leaves 600](analysis/grafica/dossier-triage-massimo.png)

**Could waiting make room for a third agent?** In **Attesa**, use **← / →** or click a scenario on the **PASSO + DANNO** row. The outline moves and the **M** button previews how many agents would qualify. Your current group stays put, so you can read its bill in all three columns before deciding. Press **M** or click that button to use the proposed group. Switching to the offers with **V** and back keeps the scenario and group. When you leave the comparison, the clinic restores **OGGI** and includes everyone.

With the same 1,500 credits, **VITTORIA** adds 02 to the group. Agent 03 would recover naturally and 02 would need 1,200 credits for arm treatment. **SUPPORTO** brings 01 back in too. Agents 01 and 02 would each need 600 credits, leaving 300 for other expenses. Both forecasts assume a win without new injuries. Support also requires the deployed veteran to survive.

![After an ordinary win, the group includes 02, 03 and 04. Treatment costs 1,200 credits](analysis/grafica/dossier-triage-vittoria-max.png)

![With veteran Support, all four agents qualify and 300 credits remain](analysis/grafica/dossier-triage-supporto-max.png)

**What if the next mission calls for speed alone?** In **Attesa**, start on **PASSO + DANNO** and press **↑** for walking speed or **↓** for damage against people. The keys cycle through the three goals. Use **← / →** to change the scenario. A click on any of the nine totals or its balance selects both the goal and the scenario. The outline shows which bill the clinic will use. **M** previews the largest group that meets that goal. Press **M** or click the button to include those agents.

With 1,500 credits, **M PASSO OGGI 3/4** picks 02, 03 and 04. Agent 02 can walk at full speed despite the arm injury. Only 03 needs treatment for this goal. The highlighted total is 900 credits, leaving 600. The joint bill still shows 2,700 credits because it includes 02’s arms as well.

![Walking speed today for 02, 03 and 04. The highlighted bill leaves 600 credits, while treating both penalties would exceed the limit](analysis/grafica/dossier-triage-passo-max.png)

For **DANNO**, try **VITTORIA**. All four agents could deal full damage against people after an ordinary win without new injuries. Treatment for 02 would cost 1,200 credits, leaving 300. Agent 01 could still walk more slowly. Switch back to **PASSO + DANNO** to include both penalties in the calculation. With **V** you can change the limit and return to the same goal, scenario and group. Leaving the comparison restores both goals together. The forecast never buys treatment.

![All four agents could recover full damage after a win, with 300 credits left. Walking speed is a separate expense](analysis/grafica/dossier-triage-danno-max.png)

**What would one victory save the squad?** In triage press **7** or click **Previsione squadra**. Read across each row to compare full treatment today, after an ordinary victory and after a victory with a deployed veteran Support agent who survives. **GRADI** adds up the remaining trauma grades across all five zones. Each zone heals separately. **FISIO** counts the remaining sessions. The bar shows the share of today’s treatment cost still due for that agent.

With 4,500 credits, the squad in the example is 4,800 short today. After an ordinary victory, treatment would cost 5,100 credits, leaving a shortfall of 600. With veteran Support it would cost 1,800, leaving 2,700 credits. Both forecasts assume no treatment today, no new injuries and no change in funds. The Support column is always hypothetical. It does not check who will deploy. A fresh hit can prevent a zone from healing and low health can extend recovery.

Press **7** again to return to individual zones. The names and **1–4** still open today’s plans for the worst injury. Clicking the figures never selects a hidden zone. **D** takes you back to your draft, including its own forecast if it was open.

![Three columns show today’s treatment costs and the two possible balances after victory](analysis/grafica/dossier-triage-vittoria.png)

**Injury severity and effects.** In the Innesti list, a cross and one to three bars below a zone name show its trauma grade, even without an implant. Select the legs to see the stride penalty or the arms to see the damage penalty against people. Each bar costs two percentage points in those zones. The local penalty is shown separately from circuit bonuses and general recovery. Chest, neural and skin injuries are diagnostic only.

**Compare treatments.** In the cryo lab, open Innesti and press **Q** to compare one grade of local treatment (**T**), one physiotherapy session (**F**) and full treatment of the selected zone plus general recovery (**H**). Each row shows the price, the percentage points restored to stride and damage, and the credits left or missing. With grade 3 leg trauma and two recovery victories outstanding, a regular agent can regain 2 points for 600 credits, 6 for 900 or all 18 for 3,600. Opening the comparison cancels a pending quote. **Enter** is disabled while comparing. Choose a treatment to request a quote or press **Q** again to go back.

**Mouse controls.** Right-click a zone in the Innesti list or a branch in Moduli to compare treatments for that body part. Left-click a highlighted row to preview its cost. Clicking an unnecessary or unaffordable treatment keeps the comparison open. Only **Enter** on the quote authorises payment.

![Treatment options for an agent with injured legs](analysis/grafica/dossier-confronto-cure.png)

**Build a treatment plan.** In the cryo lab, select a body zone in Innesti or a branch in Moduli. Press **P** or click **Piano cure** in the comparison. The quote starts empty. Press **1** to choose how many local trauma grades to treat and **2** for physiotherapy sessions. Each key cycles back to zero after the maximum. You can also click the **−** and **+** buttons on each row.

With 2,400 credits, treating two leg grades and booking one session costs 2,100. A regular agent regains 10 percentage points of walking speed and keeps 300 credits. **Enter** pays once for both rows. An empty plan or a shortfall keeps the quote open for editing. Press **P** again or change agent or zone to cancel. In the field, **P** still sets power priority.

![Mixed treatment quote for two leg grades and one physiotherapy session](analysis/grafica/dossier-piano-cure.png)

**Choose a treatment goal.** With the plan open, press **3** to recover as much walking speed as possible or **4** to restore damage against people. You can also click **PASSO** or **DANNO**. Each button shows the largest gain you can afford for the selected zone. A purple button means the current quote matches that suggestion. A double dash means no affordable treatment improves that stat. The draft stays intact. For the same gain, the cheaper plan wins. If the prices also match, the clinic favours local treatment because a fresh injury can interrupt healing in that zone.

With 1,500 credits, grade 3 arm trauma and two recovery victories outstanding, a regular agent can regain 6 points of walking speed with one session for 900 credits or 4 points of damage by treating two grades for 1,200. Each suggestion replaces both quantities. You can still edit them with **1** and **2** before paying with **Enter**.

![Two quotes against the same 1,500 credits, walking speed above and damage below](analysis/grafica/dossier-obiettivi-cure.png)

**Keep credits for the rest of the squad.** Press **5** to lower the spending limit, **6** to raise it or **B** to clear it. You can also left-click the three buttons beside **LIMITE**. Each step skips totals that the available treatments cannot reach. **RISERVA** shows the minimum balance you will keep after this purchase. The limit resets on a new plan unless you use a triage proposal to carry it over. In the field, **B** keeps its usual power controls.

Changing the limit updates the suggestions and leaves your choices in place. If the total exceeds the limit, the clinic shows the excess and blocks payment. With 2,400 credits, lower the limit to 1,500 and press **3**. The revised plan restores 8 points of walking speed and leaves 900 credits for other needs. Press **Enter** to pay.

![The top quote exceeds the limit by 600 credits. The revised quote below leaves 900 credits](analysis/grafica/dossier-limite-cure.png)

**Treat now or wait for a victory?** Press **7** or click **Previsione** in a treatment plan. The table compares waiting (**ATTENDI**) with paying for your current choices (**PIANO**). It assumes one victory without fresh wounds. The last column prices the treatment still needed afterwards for the selected zone and general recovery. Today’s payment is shown separately below. Edit the quantities to update the comparison. Press **7** again to return to the zone or module list.

A normal victory removes one grade of existing trauma and one recovery step. A deployed Support veteran who survives removes two of each. A new hit that injures the zone prevents that zone from healing on this victory. Finishing at half health or less can extend recovery. With grade 3 leg trauma and two steps left, waiting leaves 2,100 credits of treatment after a normal victory. Spend 1,500 now and you regain eight points of walking speed for the next mission. You would then need 600 credits after a normal victory or none with veteran Support.

![The clinic compares waiting with a 1,500-credit plan after one victory, with and without a surviving Support veteran](analysis/grafica/dossier-previsione-cure.png)

**Undo a treatment choice.** Press **8** to undo or **9** to redo. You can also use the numeric keypad or click the buttons at the bottom left. The numbers next to **ANNULLA** and **RIPETI** show how many steps are available. The clinic remembers the last 16 changes to quantities and the spending limit. Choosing **Passo** or **Danno** counts as one step, even when it changes both quantities.

The forecast stays open and updates as you step back. If you restore a 2,100-credit quote under a 1,500-credit limit, payment stays blocked. Making a different edit clears the redo steps. **P** discards the whole plan. History ends when you close the plan or pay with **Enter**. It is never saved and cannot reverse a purchase.

![Restored plan with two redo steps available and a total 600 credits over the limit](analysis/grafica/dossier-cronologia-cure.png)

**Physiotherapy.** In the cryo lab, open Innesti and press **F**. The quote shows the remaining recovery victories before and after the session and the improvement in walking speed. **Enter** cuts recovery by one victory for 900 credits. This restores six percentage points of walking speed, or three for a veteran Infiltrator. Local injuries stay unchanged, so you can defer treatment of the selected zone.

![Physiotherapy quote in the cryo lab](analysis/grafica/dossier-fisioterapia.png)

**Targeted treatment.** In the cryo lab, open Innesti and select a body zone. **T** previews the change in trauma grade. **Enter** removes one grade for 600 credits. Treat the legs to regain two percentage points of walking speed or the arms to regain two points of damage against people. General recovery, scars and wear stay unchanged. Arrow keys cancel the quote. **H** still covers all trauma in that zone and general recovery.

**Maintenance.** A stress fault adds wear. At 100% the optional circuit needs a repair. In the cryo lab use R and Enter to pay 12 credits per point of wear. A hit costing at least 15% of maximum health after local reductions adds a trauma grade, up to three. Each leg grade costs two percentage points of walking speed. Each arm grade costs two percentage points of damage against people. H and Enter treat the selected zone and general convalescence for 600 credits per local grade and 900 per remaining victory. Treatment leaves scars intact.

### Optics and weather

**Visor in the field.** Press **Shift + F10** during a mission to switch the agent under direct control between their fitted Eyes module and normal vision without opening the Dossier. With the 2× lens, for example, you can check your flanks and then return to the target. The implant monitor can stay pinned to a teammate. This requires an Eyes module. Holding the key switches the view just once. F10 still changes coat colour and Ctrl + F10 toggles the game panel.

**Prepare a teammate.** Select the agent in Innesti or Moduli and press **O** or click the button beside the callsign. **VISTA BASE** hides the thermal filter, night vision or 2× lens. Press O again to restore the visor. **IN ATTESA** means the visor is enabled but the neural circuit has no power. **VISORE ON** means it is ready. The display follows the agent under direct control. Each agent keeps their preference until the mission ends. Power use and other neural effects stay the same.

![The three visor states beside the agent’s callsign](analysis/grafica/dossier-visore.png)

The controlled agent’s powered ocular module changes the view. Thermal vision highlights visible character silhouettes. Mercenaries, police, zealots and high priests also register when the game draws them with their original sprites. A building can still conceal a person. The visor follows the pixels left in view and keeps the HUD clear. Fit the third Eyes design to a level 2 or 3 neural implant for a 2× magnifier at the centre of the visible scene. Inside the circular lens each scene pixel fills a 2 × 2 block before VGA dithering. The four ticks line up with the centre of the view. HUD elements stay at their original size and position, even when they cross the lens. These captures use forced test modes to show all three effects in one mission.

| Thermal | Night vision | 2× magnifier |
| --- | --- | --- |
| ![Visible agents in thermal vision](analysis/grafica/dossier-ir.png) | ![Street in night vision](analysis/grafica/dossier-night.png) | ![Circular optical magnifier](analysis/grafica/dossier-scope.png) |

| Rain | Snow |
| --- | --- |
| ![Rain and reflected lighting in London](analysis/grafica/dossier-pioggia.png) | ![Snow on the same street](analysis/grafica/dossier-neve.png) |

The two weather captures are test overrides. Normal play follows the mission’s weather. The [Italian clinic manual](analysis/INNESTI.md) includes the circuit costs and the [Dossier manual](analysis/DOSSIER.md) covers veteran abilities.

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
   ./avvia-gl.sh --verifica --vga --ambiente 1280x720
   ./avvia-gl.sh --vga --ambiente 1280x720
   ```

4. For a sharper view on a larger display, try the compact HUD and larger labels.

   ```bash
   ./avvia-gl.sh --vga --ambiente 1920x1080 --compatto --testo-grande --luci --dettaglio
   ```

**Window icon.** Both Linux builds use the optional `syndwarsfx_icon.png` in the prepared data directory. PNG images up to 512 × 512 retain their alpha channel. Legacy BMP files at the same path use magenta as the transparent colour. An unreadable icon leaves the game playable. To update an existing build run `./analysis/compila-gl.sh` or `./analysis/compila-wide.sh` with the game closed. The build adapts a copy of the SDL2 window code under `analysis/work/build` and leaves the engine checkout unchanged.

### Launch options

| Option | Effect |
| --- | --- |
| `--vga` | 256-colour rendering, sprite and effect packs, HD geometry and antialiasing |
| `--ambiente` | Single-player street simulation, [civilian reactions](#civilians-in-danger), destruction, breaches and tactical navigation |
| `--hd` / `--aa` | HD materials and geometry / additional edge smoothing |
| `--texture=NAME` / `--sprite=NAME` | Load a local pack from `mods/NAME` |
| `--af=8` | Request 8× anisotropic filtering for the material pack |
| `--compatto` / `--testo-grande` | Compact HUD / larger labels |
| `--verifica` | Check the selected local installation and graphics packs without launching the game |
| `--help` | List launcher and widescreen options, even before building |

Supported presets are `960x540`, `1280x720` and `1920x1080`. Place graphical options before native FX arguments.

**Before you play.** Add `--verifica` to your launch command before any native FX arguments. The [installation check](analysis/verifica-installazione.py) runs with Python 3 and leaves profiles, links and configuration files untouched. It checks executable permissions, a readable `port/config.ini`, the seven local data directories listed above and the PNG signatures and dimensions for the selected material and sprite lists. With silhouettes enabled it also checks the base poses, body zones and, in VGA mode, the weapon overlays. A successful check exits with code 0. If files are missing, check the data link or regenerate the bundled packs with `./analysis/genera-materiali.sh`. The check skips optional music and intro directories, extended animations, full image decoding, driver and audio tests.

On launch each preset gets its own generated `config.ini` in `analysis/work/gl/<resolution>`. Change shared settings such as language and sound in your prepared data directory. The launcher replaces only the three resolution settings in its copy and accepts a source file containing just those settings. Existing local data directories and links take precedence over the shared ones. A symbolic link at the destination `config.ini` stops launch so you can keep the linked settings. For the separate widescreen build use `./analysis/compila-wide.sh` after preparation and `./avvia-wide.sh --verifica`. Its working directories are under `analysis/work/wide`.

### Controls

| Key | Action |
| --- | --- |
| Mouse wheel or Home / End | Zoom out or in |
| F7 | Restore automatic zoom |
| F8 | Toggle widescreen and 640×480 |
| Delete / Page Down | Rotate the view |
| Insert / Page Up | Tilt the camera |
| Shift + F9, Esc | Open Dossier, close it |
| Tab / Shift + Tab | Next / previous Dossier tab |
| Q / E or Page Up / Page Down in Traguardi | Change achievement category |
| D in Traguardi | Dismiss current and pending medal notifications |
| N in Traguardi | Cycle through this session’s unlocks |
| U / J / K in Traguardi | Latest / previous / next unlock |
| Left / right click a numbered agent slot | Select an agent / inspect their most severe injury in Innesti |
| ← / → in Squadra, Carriera, Innesti or Officina | Change agent |
| ↑ / ↓ or mouse wheel in Squadra, Innesti or Officina | Select a weapon, body zone or branch |
| R / P / C in Squadra | Cycle plans / generate a suggestion / copy current equipment into the draft |
| + or − in Squadra, then Enter twice at the equipment screen | Adjust quantity, review and purchase missing items |
| 1, 2, 3 or left-click a profile in Squadra | Switch drafts for the selected agent |
| L / S in Squadra | Restore the starting or saved plan / save this profile |
| Left / right click a Squadra catalogue row | Add / remove one unit from the draft. The row stays in place for repeated clicks. |
| Z / Y in Squadra | Undo / redo a draft edit |
| F in Squadra at the equipment screen | Fit the draft to the budget, prioritising the highlighted weapon |
| B / V in Squadra | Copy / paste a loadout draft |
| N in Carriera, then Enter or Esc | Edit the callsign, then accept or cancel |
| V / T / D in Carriera | Change face / colour / toggle damage table |
| R / M in Carriera at base | Change specialisation / module |
| C in Officina during a mission | Cool and then reload the weapon in hand |
| V in Officina during a mission | Cool the weapon in hand at 60% heat or above |
| U in Officina during a mission | Inspect the weapon in hand |
| Q in Officina while cooling | Add or cancel a follow-up reload |
| F in Officina during a mission | Reload the weapon in hand early |
| A / M in Officina | Change accessory / ammunition |
| R, then Enter in Officina | Review and confirm a repair for the selected weapon |
| S, then Enter in Officina | Reduce wear to the selected weapon’s jam threshold |
| B in Officina, then Enter | Quote affordable threshold repairs and confirm the LIM rows |
| 1–6 or right-click in Officina | Edit the B quote or choose weapons for a full repair |
| G, then Enter in Officina | Repair equipped weapons above the jam threshold |
| T, then Enter in Officina | Review and repair all worn weapons equipped by the selected agent |
| V / C / Z in Innesti | Rotate view / change anatomy layer / magnify selection |
| Left / right click on the anatomical model | Toggle 2× zoom / select the nearest diagnostic point, including while zoomed |
| L in Innesti / E then Enter in the lab | Switch panels / research a design |
| + or −, then Enter twice | Select level or module, review and confirm |
| G in Innesti | Cycle through squad injuries by severity |
| D in Innesti or Moduli at the cryo lab | Show squad triage. Use 1–4 or click an injury to open its plan |
| 5 / 6 in the triage injury table | Draft the largest affordable gain in walking speed / damage for one agent |
| 7 in triage | Compare today’s treatment bill with two recovery scenarios after one victory |
| 8 in triage | Compare individual treatments. Select speed or damage with Left or Right, then press 1–4 |
| 9 in treatment comparison | Switch between the largest gain and the cheapest full recovery for each attribute |
| V in treatment comparison | Show individual costs, squad totals and the balance for each recovery scenario. Press V again to return |
| 1–4 or click a name in Attesa | Include or exclude that agent from the forecast totals. Press 0 or click Tutti to include everyone |
| ↑ / ↓ and ← / → in Attesa | Choose walking speed, damage or both, then the scenario. Click a total or balance to select both at once |
| G or click Riduci in Attesa | Keep the largest affordable subset of the agents already included. Keep the selection if nobody qualifies |
| M or click the M button in Attesa | Select the largest group that meets the chosen goal within the limit in that scenario. Forecast only |
| Z / Y in Attesa | Undo or redo a change to the group. Keep the current goal, scenario and spending limit |
| − / + / B in treatment comparison | Lower, raise or reset the temporary spending limit |
| P in Innesti or Moduli at the cryo lab | Open or cancel a treatment plan. Choose local grades with 1 and sessions with 2. Use 3 for speed or 4 for damage within budget. Enter pays the total |
| 5, 6, B in a treatment plan | Lower, raise or clear the spending limit. Press 3 or 4 again to apply the updated suggestion |
| 7 in a treatment plan | Compare the costs of waiting and treating after one victory. Press again to return to the list |
| 8 and 9 in a treatment plan | Undo and redo up to 16 changes before payment |
| Q in Innesti at the cryo lab | Compare treatment costs, benefits and available funds |
| F, then Enter in Innesti | Shorten recovery by one victory for 900 credits |
| T, then Enter in Innesti | Treat one local trauma grade for 600 credits |
| R or H, then Enter in Innesti | Repair a circuit or treat injuries |
| Shift + F1 in the field | Pin the controlled agent’s implant monitor, transfer it or hide it |
| Shift + F2 in the field | Suspend or resume the monitored agent’s circuits at the next pulse |
| Shift + F3 in the field | Queue or cancel one pulse for the monitored agent on standby |
| Shift + F4 in the field | Toggle ammunition, heat, burst forecast and available weapon shortcuts |
| Shift + F5 in the field | Cool the controlled agent’s weapon at 60% heat or above |
| Shift + F6 in the field | Reload, or toggle a follow-up reload during cooling |
| Ctrl + Shift + F in the field | With `--ambiente`, cycle through FUOCO, URGENZE and off. With a guide active, compare fire warnings for current orders and previews |
| Shift + F7 in the field | Toggle the controlled agent’s route through a breach or around a fire with `--ambiente` |
| Ctrl + F7 in the field | Toggle all local squad detours with numbered destinations in `--ambiente` |
| Ctrl + Shift + F7 in the field | With either guide active, ask the controlled agent to go around the other side of a fire or solid object, or use another breach |
| Ctrl + Shift + 1–4 in squad view | Ask the numbered agent to change route while keeping control of your current agent |
| Ctrl + Shift + 9 with a guide active | Preview distance, time and other agents heading for each breach while keeping current orders |
| Ctrl + Shift + 8 in squad view | Cycle through live previews on the street. After the last preview, hide the dots |
| Ctrl + Shift + 6 in squad view | Frame the largest percentage saving that avoids a busier breach. No orders issued |
| Ctrl + Shift + 5 in squad view | Frame the breach alternative that avoids the most teammates, even with a longer walk. No order issued |
| Ctrl + Shift + Minus in squad view | Recheck the framed breach preview. Switch only if fewer teammates are heading for the other opening |
| Ctrl + Shift + R with a guide active | Switch previews between total distance (U) and distance on rubble (M) |
| Ctrl + Shift + M in squad view | Frame the biggest reduction in distance on rubble without joining a busier breach. Keep current orders |
| Ctrl + Shift + Plus, = or keypad + | With a live preview, recheck the framed or individually controlled agent. Switch only for less rubble without extra breach traffic |
| Ctrl + Shift + Backspace | Withdraw pending searches for the controlled agent in single view or for all agents in squad view. Keep moving |
| Ctrl + Shift + 7 in squad view | Check for a faster route only for the framed agent. Skip more crowded breaches |
| Ctrl + Shift + 0 with a guide active | Check one alternative per guided agent and switch only if it saves time without joining a busier breach |
| Shift + F10 in the field | Toggle the controlled agent’s visor |
| O or the visor button in Innesti or Moduli during a mission | Toggle the selected agent’s visor |
| U while on standby in Innesti | Queue or cancel a single pulse |
| S during a mission in Innesti | Suspend or resume the selected agent’s optional circuits |
| I during a mission in Innesti | Isolate one enabled circuit or restore group power |
| B during a mission in Innesti | Cycle the selected agent’s implant reserve through 10%, 25% and 50% |
| M or left-click energy in Innesti or Moduli | Show, move or hide the field monitor for one agent |
| P during a mission in Innesti | Set first priority, swap the pair or clear both on the first circuit |
| 2 or right-click the priority button | Set or clear the second circuit in Innesti or Moduli during a mission |
| Space in Innesti | Toggle the selected implant boost |

### Saves and troubleshooting

Back up existing profiles and campaign saves before testing. The launcher sets `XDG_CONFIG_HOME` to `analysis/work/profiles-gl` for the GL build. The Dossier uses SDL's preference directory, typically `~/.local/share/Melchior/SyndWars/` on Linux. Keep `dossier.dat` and its agent sidecars together with the corresponding campaign saves.

**Save alerts.** The strip below the five tabs identifies the affected career slot. `DATI CARRIERA NON DISPONIBILI` means the companion file could not be loaded. `CARRIERA NON SALVATA` means it could not be written. Slot 0 is for mortal mode. A separate message distinguishes a pending profile save from an unreadable profile with writes blocked. Both alerts can appear at the same time.

![Simulated career and profile alerts with power controls still available](analysis/grafica/dossier-avviso-carriera.png)

If the Dossier shows `DATI CARRIERA NON DISPONIBILI` after loading, keep the affected slot intact. The game can load the base campaign even when the companion file fails validation. Research that skips a prerequisite, unknown projects or more than 9,999 components invalidate that file. The Dossier then starts with neutral career data. Restore a matching backup of the campaign and its `.agents-<slot>` file before saving over that slot.

**Career recovery.** If you save to a slot whose companion file was rejected during this session, the Dossier preserves that file with a suffix such as `.rejected-1` before replacing it. Saving to a different slot keeps the protection in place. Earlier copies remain intact. If the file system prevents hard links, the original stays in place and the Dossier reports an error. The native campaign is saved separately and may already have changed. Recovery still requires a matching campaign backup.

- **Missing pack** — run `./analysis/genera-materiali.sh` from the repository root.
- **Missing maps or language** — check the target of `analysis/work/port` and confirm that the original port can load your installation.
- **Linker reports incompatible libraries** — check the i386 development packages and the 32-bit OpenGL driver.
- **Code changes** — close the game and run `./analysis/compila-gl.sh`. Rerun the material generator only after changing its inputs.

## Verification

After building, run [`./analysis/verifica-civili.sh`](analysis/verifica-civili.sh) from the repository root to check civilian reactions on an isolated map. With the game data and FFmpeg installed, run [`./analysis/cattura-civili.sh`](analysis/cattura-civili.sh) to repeat the rain and dry weather tests in mission 3. The script checks that the three pedestrians move at least 64 map units away from their starting positions and finish farther from the flames. It also compares the same walk with and without a simulated near miss. A separate isolated test checks the helpful pedestrian’s pace alongside a wounded witness. Allow about 800 MiB for temporary frames. See the [evacuation log](analysis/opengl/prove/evacuazione-civili.txt) and the [escape rules in Italian](analysis/NAVIGAZIONE.md#civili-in-pericolo).

Run [`./analysis/cattura-gruppi.sh`](analysis/cattura-gruppi.sh) to reproduce the group scene. It checks that the same people walk together, sound the alarm and close the gap at 960×540, 1280×720 and 1920×1080. The [group log](analysis/opengl/prove/gruppi-civili.txt) lists their positions and distances. The game places the pedestrians. The test adds a fire and simulates a bullet passing nearby without causing damage. The reaction to a companion’s death is tested separately on the isolated map.

You can run `python3 analysis/verifica-avvio.py` from the repository root before building. It [tests both launchers](analysis/verifica-avvio.py) with temporary files and stand-in executables. It requires no game data.

Run [`./analysis/verifica-icona.sh`](analysis/verifica-icona.sh) after preparation to test the [icon loader](analysis/opengl/window_icon.h) with a hidden SDL window and synthetic images. It checks transparency, repeated updates, the BMP colour key and missing, oversized or truncated PNG inputs. It needs no game data or desktop session.

After building, run `./analysis/verifica-gpu.sh` under X11 to check the [32-bit SDL2 window surface](analysis/sdl-probe.c). It reports the renderer exposed by SDL with your current settings, software presentation and a request for OpenGL. This checks which path SDL uses. It does not measure frame rate.

**Inspect façade damage.** With the game data installed, run [`./analysis/cattura-cedimenti.sh`](analysis/cattura-cedimenti.sh) under X11 with OpenGL, Python 3, FFmpeg with libx264 and ffprobe. Open `analysis/grafica/cedimenti.html` in a browser and select **English**. Drag the slider to compare the intact wall at frame 60 with frames 120, 180 and 240. The [offline viewer](analysis/cedimenti.html) embeds the four images and a silent six-second close-up. The counters show how many fragments are airborne and how many have settled in this scripted test.

![Local viewer comparing the façade before and after the third panel falls](analysis/grafica/confronto-cedimenti.png)

Run `./analysis/cattura-cedimenti.sh --esporta` to rebuild the page from the 95 BMP files in `analysis/work/gl/1280x720` without starting the game. A missing frame leaves the previous export intact. Run without the option to capture a fresh sequence.

**Track a hit as the camera moves.** Run [`./analysis/cattura-impronte.sh`](analysis/cattura-impronte.sh) to compare glass, concrete and metal on the same London wall. Each row follows one impact point. The first column catches the flash. The next three show the mark after one, two and three hits. A fourth shot lands elsewhere to check that the marks stay separate. This controlled scene changes the surface material without changing the building’s health.

![From top to bottom, glass, concrete and metal. The initial flash and three stages of damage stay centred as the camera moves](analysis/grafica/impronte-confronto.png)

**[Compare fragments from three materials](analysis/grafica/impronte-confronto.mp4)** · 7.6 seconds · silent · English and Italian labels

When a shot hits a façade, glass scatters in a broad fan. Concrete drops close to the wall with a low bounce. Metal spins faster and slides farther after landing. Watch the thin edges of glass and metal turn towards the camera. Heat from a blast gives the fragments a stronger initial push. Neon uses the glass profile and electronic panels use metal.

**Reflections on turning fragments.** Watch the bottom of the wall as the fragments fall. Glass catches a narrow, bright highlight while metal shows a broader, softer one. Both faces can catch the light. The same angle controls the fragment’s apparent width and brightness as you rotate the camera. The effect fades during the skid and leaves concrete matte. Hot fragments keep their orange glow until they cool. The renderer approximates a strip of sky on the existing particles, without sampling a reflection of the city.

**Watch the pavement under the fragments.** At the first close-up, the metal chip on the right is still airborne. Its shadow is offset below it. The patch draws closer and darkens on impact, widens and softens during a bounce, then fades over six turns once the chip settles. A later blast can lift the fragment and bring the shadow back. Glass, concrete and metal follow the same rule at different heights.

![First close-up with short shadows under the falling glass, concrete and metal fragments](analysis/grafica/impronte-ombre.png)

These soft contact shadows use the local terrain height and up to 48 spare ground patches. Large rubble takes priority. The effect leaves movement, damage and tactical guide capacity unchanged. The [shot tests](analysis/opengl/test-shots.c) cover 8,120 height, size and timing combinations. The [London checks](analysis/opengl/prove/ombre-schegge.txt) measure changed pixels before palette conversion at each of the four impacts and check the visibility, character and HUD masks.

The shot tests check 1,280 lighting samples across five materials, including a full camera turn, opposite faces, cooling and landing. The capture script samples the first three bursts at 11 points per material. It checks for intermittent highlights on glass and metal and none on concrete.

The renderer checks the path of each fragment against static obstacles when it breaks free. It skips the source wall and passable openings. The fragments slow down on the ground and can be lifted by another blast. This is a visual effect. It leaves weapon damage, tactical cover and saved games unchanged. Fragments do not collide with each other or moving characters.

**Compare the same moment on all three surfaces.** In the hidden London test the camera follows the same glide from frame 60 to 110 on every run. Watch the flash at frame 80 while the wall is still moving across the screen, then compare the damage at frames 110, 150 and 190. The camera stops at the first close-up. The game restores your view after each drawing pass. Mission controls, damage and saves stay unchanged.

After capturing the three materials, run `./analysis/cattura-impronte.sh --confronto` to make the side-by-side video using FFmpeg with `drawtext` and a monospaced font. The video samples every second frame. If the terrain still belongs to the previous camera position, the capture waits for the next draw. The stills follow the projected impact point. The game’s initial zoom and street traffic can still vary slightly between takes. The [shot tests](analysis/opengl/test-shots.c) exercise 8,320 trajectories with and without heat, including a solid obstacle, a passable opening and the source wall.

The [wall check](analysis/verifica-ancora.py) compares the original target with the projected mark and reads its coordinates back from the graphics card at 17 points from frame 80 to 240. A one-pixel error fails the check even while the camera is moving. The `--glide` check also verifies camera coordinates at each sample and requires three moving projections followed by one fixed position. The [clinic run](analysis/opengl/prove/scala-clinica.txt) repeats this check in VGA mode at three resolutions. The readback runs only in the hidden test.

Run the following from the repository root after building.

```bash
./analysis/verifica-tattica.sh
./analysis/verifica-spari.sh
./analysis/verifica-macerie.sh
./analysis/verifica-civili.sh
./analysis/verifica-meteo.sh 960x540
./analysis/verifica-clinica.sh 1280x720
```

Run `./analysis/cattura-percorso.sh` to reproduce the [route guide check](analysis/opengl/prove/percorso-tattico.txt) at 1280 × 720 and export the crop above. The hidden drill displays a scripted flanking route around a virtual target. The tactical tests cover player orders and the shortcut.

Run `./analysis/cattura-percorso.sh --squadra` for the [four-agent view](analysis/opengl/prove/percorsi-squadra.txt). The tactical tests check shared destinations, changes of direct control and 284 combinations of route count and available space. The London drill compares movement with the guide off, on one agent and on the whole squad.
The drill briefly assigns point orders to all four agents and simulates each numbered shortcut. It checks the queue and direct control, then restores the orders before measuring movement. The tactical tests also cover the keypad, held keys and three requests over two turns.

Run `./analysis/cattura-percorso.sh --mete` for the [close destinations drill](analysis/opengl/prove/mete-vicine.txt). Four virtual endpoints are ten map units apart. The test counts overlapping circles before and after placement, checks the HUD mask and records movement for comparison with the ordinary drill. The tactical suite covers 30,720 layouts at both marker sizes.

Run `./analysis/cattura-percorso.sh --bordi` for the [screen edge drill](analysis/opengl/prove/mete-bordi.txt). Two pairs of virtual targets start at opposite edges. The checks read 60 digit cells at each of three resolutions. The tactical tests cover 32,768 edge layouts and 308 panel depths.

Run `./analysis/cattura-percorso.sh --radar` for the [radar drill](analysis/opengl/prove/mete-radar.txt). It places one pair of virtual targets at the left edge and the other just inside the scanner. The test checks all four numerals at three resolutions. The tactical suite includes 304 strip layouts, reversed slot order and cases where the pair has no room to move.

Run `./analysis/cattura-percorso.sh --macerie` for the [rubble drill](analysis/opengl/prove/percorso-macerie.txt). Debris appears after planning. At three resolutions, the first check shows one approach warning and five arrows on rubble. By frame 180 the approach is behind the agent and two or three arrows remain on rubble. The tactical tests cover 1,458 corner contacts and 85,344 combinations of arrow spacing and warning position.

Run `./analysis/cattura-percorso.sh --passo` for two runs of the same approach. Agent 1 reached the goal in 78 moves on clear ground and 84 with debris, including 26 shorter steps. Both images show frame 198. The tactical test also compares a retreating guard and an agent on a detour before, during and after the slowdown.

The [solid debris drill](analysis/opengl/prove/deviazione-detriti.txt) records both paths in the diagram. Each took 50 steps on the isolated map. The London test uses temporary obstacles and simulated walkers. In eight directions the planner found a way around a slab, then a second way past the newly blocked turn. A separate check tries the opposite flank before the second object lands. The tactical test covers both the numbered shortcut and the controlled agent’s shortcut. Run `./analysis/verifica-tattica.sh` and `SWFX_VGA_TEST=1 ./analysis/verifica-gl.sh 960x540 ambiente`.

The [alternate route log](analysis/opengl/prove/percorso-alternativo.txt) includes the four paths in the diagram. Run `./analysis/verifica-tattica.sh` for the shortcut, movement, failure cases and three simultaneous requests. In the hidden London scene, the planner found the opposite side for all eight simulated approaches to a burning tile at each resolution.

The [London test](analysis/opengl/prove/percorso-stima-macerie.txt) changes the road under a preview after the search. At frame 60 the detour would take 15% longer, up from 12%. Once the road clears the estimate returns to 12%. The [HUD test](analysis/opengl/prove/scala-clinica.txt) checks the labels, times, distances and countdown at three scales. The tactical test checks all 27 ways the three teammates can split between the two breaches or stay out of both, on clear roads and on rubble. The panel test checks the three traffic colours separately from the travel time.

The [squad preview test](analysis/opengl/prove/percorso-stima-squadra.txt) checks 16 combinations of available slots and keyboard layouts. In the London drill, frame 60 shows 35 active markers and 18 preview dots, including one amber ring and two solid discs. The four agents take the same number of steps with or without the preview. The separate HUD check verifies the 54 pixels framing agent 02. The street test checks the contrast of all 15 cells of the numeral before and after the preview ends, along with the cyan rim. Reproduce the street view with `./analysis/cattura-percorso.sh --stima-squadra`. With `--stima-densa`, the drill moves the arrows closer together to fill all 64 slots. At frame 60 in the 1280×720 capture the game draws 18 dots first and all 64 active markers on top. At 960×540 the count can vary by one arrow. All four destinations remain visible. At frame 120 the game sends all 51 markers to the GPU in one batch. The ranking test covers 4,096 combinations, including equal savings. Separate tests check expiry, fire and a breach that clears as a teammate walks through. The quieter breach test ranks another 4,096 combinations. It tracks agent 02 as a teammate changes openings twice and checks the frame, counts and time colours at three resolutions. The split test checks both minus keys, all 27 assignments of three teammates on two surfaces and a crossing that clears while the request waits. The cancellation test covers 40 sets of pending requests and checks that two completed previews survive the withdrawal of a third search.

The [rubble test](analysis/opengl/prove/percorso-stima-squadra.txt) measures 4,096 segments and checks 4,096 combinations for the squad ranking. It compares both sides of a fire and checks how rubble and breach traffic affect the decision when conditions change while a search is pending. The [display test](analysis/opengl/prove/scala-clinica.txt) checks the distances, colours, frame, decisions and pending request labels at three resolutions.

The targeted check exercises all four HUD slots in London. A separate two-breach test keeps the first agent’s preview intact while the second agent keeps the original route when the alternative is busier and switches if that crossing clears before the search.

The [display check](analysis/opengl/prove/scala-clinica.txt) compares four sample messages at three resolutions, including the lifetime bars. It also checks that the medal, weapon timer and both monitors above them keep the same pixels. The tactical test checks the actual distance calculations, queue and expiry separately.

Run `./analysis/cattura-previsione-incendi.sh` to reproduce the [street fire forecast](analysis/opengl/prove/previsione-incendi.txt) in London. The drill uses the VGA palette. The monitor also works without `--vga`. The [HUD test](analysis/opengl/prove/scala-clinica.txt) checks the legend and the agent numbers for active orders and previews.

To check [fire detours in London](analysis/opengl/prove/deviazione-incendio.txt), run `SWFX_VGA_TEST=1 ./analysis/verifica-gl.sh 960x540 ambiente`. The hidden scene tests eight routes at turn 8 and checks them again after the first spread at turn 20. Five routes change, two goals catch fire and one route stays clear. The tactical test separately follows the order step by step and checks three simultaneous orders against the two-search limit.

The [field service drill](analysis/opengl/prove/dossier.txt) feeds simulated keyboard events to the game for all six supported weapons. It verifies direct control, input restrictions and the two-step sequence. The [display test](analysis/opengl/prove/scala-clinica.txt) compares the three timer states and six weapon panel captures at 1×, 2× and 3×. It checks that 14 rounds remain visible until the reload finishes and that the heat bar shrinks as the Uzi cools.

The workshop check compares the budget proposal with all 64 weapon subsets for each balance from 0 to 303 credits. It tests manual edits, cancellation, changes to the loadout and payment at the veteran threshold.

The [treatment plan test](analysis/opengl/prove/dossier.txt) checks 600 quotes, 6,000 goal and budget combinations and 2,640 cases with a spending limit across five zones, including the reduced stride penalty for veteran Infiltrators. It checks 2,400 forecasts and compares both recovery rates with mission results. It also checks cancellation, a changed diagnosis, a one-credit shortfall and a single payment at the exact balance. After 21 edits it undoes and redoes the last 16 choices. The display test compares nine native treatment panels and twelve controls at three window sizes. Triage checks cover 3,072 diagnoses, all 60 grade markers, patient selection and blocked payments. Another 6,144 projections check recovery across all zones. The game test compares both forecasts with actual victory processing, including agents in reserve. The display test reads all 12 price bars, totals and signed balances. A further 300 comparisons check which patient benefits most, including ties and the veteran threshold. The test also verifies the cap after switching patients, undo and a single payment. For each of 1,200 offers the test checks the penalty before and after treatment and the minimum useful price. It also checks that a blocked cell leaves the draft and balance intact. The display test reads quantities, prices, penalties and both colours of the bars across eight cells at three resolutions and spending limits of 1,500, 900 and 600 credits. A further 1,950 combinations check the spending steps in both directions, including the reduced penalty for veteran Infiltrators.

The **ZERO** test compares 300 squad rankings against an independent calculation. The **Attesa** test checks 144 prices for individual attributes, reads nine prices and their bars in the game and verifies that the forecast preserves the draft, budget and selection. A further 900 checks cover the squad totals and spending limits. The test compares the forecast with actual recovery after both types of victory. It reads all twelve signed balances at the two limits, including exact fits, at three resolutions. The forecast test tries all 16 groups with the number row, keypad and mouse. It checks 288 totals and verifies that filtering leaves individual prices intact. The joint estimate is checked against 864 independent calculations, including exact fits and the maximum credit balance. The screen test reads the three prices and signed balances in each of the three illustrations. The **MAX OGGI** check compares the suggested group with every possible subset for 625 rosters at nine spending limits. It covers vacant slots, ties, agents who need no treatment and both input methods. The scenario test checks 15 budgets in each of the three cases. It reads the highlighted border, group, prices and balances at all three resolutions. The single-goal test compares 11,250 roster, budget and goal combinations with exhaustive subset selection. It checks the six individual totals with the mouse, cycles goals with the keyboard and verifies all nine outlines, prices and balances at three resolutions. The **G** test compares 2,160 cases across 16 selections, 15 budgets, three goals and three scenarios. It checks all four button states, including an empty selection and a group where nobody qualifies.

The group history test makes 41 changes, checks both ends of the 16-step history and restores a pair under a different spending limit. It checks the button labels, colours, counts and outlines at all three resolutions.

The clinic test compares 1,840 priority and energy combinations against expected costs with and without a battery. It checks monitor placement below medals and weapon timers, agent selection, injury priority, empty slots, pending quotes and draft history. Eleven frames compare the monitor pixel by pixel at 1×, 2× and 3× while the Uzi cools and reloads. The [remote control drill](analysis/opengl/prove/dossier.txt) checks that the pin stays on the scout when direct control changes. A separate scripted sequence checks the 19-unit pulse and the return to standby. It exercises research, purchases, repairs and legacy saves. For all three optical modes it checks Shift + F10 with a different agent selected, key repeats, modifiers, loss of neural power and unchanged energy. It checks all 12 Squadra drafts, undo and redo across tabs, profile button boundaries and single-profile saves. For the [three-resolution check](analysis/opengl/prove/scala-clinica.txt), run `./analysis/verifica-clinica.sh all`. At frame 60 the [thermal test](analysis/opengl/thermal_test.inc) compares the same scene with and without the new heat markers, both in normal colour and through the visor. At frame 180 the [magnifier test](analysis/opengl/ocular_test.inc) compares the image before and after the optical pass, including the reticle, the HUD and the area outside the lens. It checks the VGA palette on 80 clinic frames and 80 workshop frames at each resolution. It then compares each pixel of the 640 × 360 panel centred in the 960 × 540 window with the corresponding 2× and 3× blocks at 1280 × 720 and 1920 × 1080. The comparison uses lossless captures before video encoding. It also compares a locked and an unlocked medal in Traguardi, the Squadra portrait, the promotion forecast in Carriera and the damage table at matching animation steps.

Run `./analysis/verifica-ottica.sh` after building to [check animation continuity](analysis/opengl/prove/continuita-ottica.txt) on a 480 × 270 test image. It uses X11 and the game’s OpenGL shader. It samples 13 transitions per effect, including the former reset and the full clock rollover, then checks that a paused image stays identical and a running image changes. For the fire and lamp scene, run `SWFX_GL_CAPTURE=1 ./analysis/verifica-gl.sh 960x540 ottica` with game data installed. The captures are in `analysis/work/gl/960x540`.

The same optics script compares the projected light centres with a sloping street and an elevated fire across 1,152 camera settings, using the native projection code. To check a damaged vehicle in motion, run `SWFX_VGA_CAPTURE=1 SWFX_VGA_TEST=1 ./analysis/verifica-gl.sh 960x540 usura`. The test forces visible damage and checks that the light source projects to the same pixel as the fire. It saves frame 120 as `analysis/work/gl/960x540/vga-sprite.bmp`.

For a byte-by-byte check, run `SWFX_MAP_TEST=1 SWFX_VGA_TEST=1 ./analysis/verifica-gl.sh 960x540 giro`. The hidden test reads both maps back from OpenGL after each upload and compares them with the complete CPU images. Use `passeggio` for pedestrians or `usura` for vehicles. The optics script also checks sprite removal, empty frames and resolution changes on a synthetic pattern.

Run `./analysis/verifica-meteo.sh all` for the [weather checks at three resolutions](analysis/opengl/prove/meteo.txt). The weather test requires X11, OpenGL, installed game data and FFmpeg. It forces rain and snow for the preview and saves PNGs in `analysis/work`. It also runs the Dossier checks with a temporary profile.

The tests cover collision order, selective passage, blocked firing lines, energy loss, route changes, four-sector manoeuvres, fire and debris. [Recorded results](analysis/opengl/prove/navigazione.txt) include an isolated map with controlled targets. The [London capture report](analysis/opengl/prove/aggiramento.txt) records travel, final position errors, palette membership and HUD comparisons. The same drill checks short diagonal crossings in both directions against the actual London street grid, independently of collisions with walls.

To reproduce the London drill, run `./analysis/cattura-aggiramento.sh`. It requires installed game data, an X11 session, working OpenGL, FFmpeg and space for temporary frame captures. It writes the demonstration video under `analysis/grafica`.

## Scope and limitations

This is an experimental Linux source release. The tactical planner handles nearby ground-level movement. Long routes, elevated surfaces and vehicles keep the original routing. Only compatible geometry can open a passage. Weapon penetration and ricochets have a bounded number of secondary trajectories. Multiplayer and replays are outside the scope of the new city simulation. The tests do not establish that every mission can be completed.

## Guida in italiano

**Syndicate Wars Enhanced** è un’espansione non ufficiale per Linux basata sul port SyndWarsFX. Mantiene la prospettiva isometrica, la squadra di quattro agenti, le campagne e la palette VGA. Le modifiche ampliano le scelte disponibili sul campo e alla base.

[Installazione](#installazione-su-linux) · [Comandi](#comandi-e-opzioni) · [Civili](#civili-in-pericolo) · [Clinica](#clinica-e-laboratorio) · [Salvataggi](#salvataggi-e-compatibilità) · [Prove](#verifiche-e-limiti) · [English](#english)

> Serve una copia del gioco di tua proprietà, con i dati già installati per SyndWarsFX. Il repository contiene sorgenti, generatori grafici, documentazione e prove. Non distribuisce l’eseguibile originale o i dati commerciali.

### Installazione su Linux

La build usa GCC/G++ multilib, SDL2, OpenGL 3.3 e librerie a 32 bit. Su Debian amd64 con i386 già attiva, consulta l’[elenco dei pacchetti](#build-on-linux). Il compilatore e il driver grafico devono supportare i386. I generatori degli asset girano sull’host. Prevedi alcune centinaia di MiB per i pacchetti grafici oltre allo spazio necessario per dati e compilazione.

~~~bash
git clone https://github.com/Indr1d-C0ld/Syndicate-Wars-Enhanced.git
cd Syndicate-Wars-Enhanced
JOBS=4 ./prepare.sh
~~~

Scegli un percorso senza spazi. La prima esecuzione richiede accesso alla rete. Lo script recupera [SyndWarsFX alla revisione fissata](https://github.com/swfans/syndwarsfx/tree/bb499d836c8b0ed463a8df9eb1e047033b2c9f43), applica la patch panoramica, compila il backend OpenGL e genera i materiali. Se trova una cartella di sorgenti o di compilazione preesistente, si ferma per preservarla.

Collega la tua installazione preparata sostituendo il percorso di esempio. Deve contenere `config.ini` e le cartelle `conf`, `data`, `language`, `levels`, `maps`, `qdata` e `sound`. Lascia al loro posto anche le eventuali cartelle `music` e `intro`.

~~~bash
ln -s /percorso/assoluto/dati-syndwarsfx analysis/work/port
./avvia-gl.sh --verifica --vga --ambiente 960x540
./avvia-gl.sh --vga --ambiente 960x540
~~~

Per uno schermo grande puoi avviare `./avvia-gl.sh --vga --ambiente 1920x1080 --compatto --testo-grande --luci --dettaglio`. È disponibile anche `1280x720`. Inserisci le opzioni grafiche prima degli argomenti nativi del port.

**Prima di giocare.** Aggiungi `--verifica` al comando di avvio, prima degli eventuali argomenti nativi del port. La [verifica locale](analysis/verifica-installazione.py) usa Python 3 e lascia intatti profili, collegamenti e configurazioni. Controlla i permessi di esecuzione, la leggibilità di `port/config.ini`, le sette cartelle dati elencate sopra e la firma e le dimensioni dei PNG indicati nei due elenchi dei pacchetti selezionati. Con le sagome attive verifica anche le pose di base, le zone del corpo e, in modalità VGA, i livelli grafici delle armi. Se tutto è presente termina con codice 0. Per i file mancanti controlla il collegamento ai dati o rigenera i pacchetti inclusi con `./analysis/genera-materiali.sh`. Restano esclusi musica e introduzione facoltative, animazioni estese, decodifica completa delle immagini, driver e audio. `--help` funziona anche prima della compilazione.

A ogni avvio il gioco riceve una copia di `config.ini` in `analysis/work/gl/<risoluzione>`. Per cambiare lingua o audio modifica le impostazioni comuni nella cartella dati preparata. Lo script sostituisce solo le tre impostazioni video nella copia e accetta anche un file di partenza che contiene solo quelle righe. Cartelle dati e collegamenti locali già presenti hanno precedenza. Se il `config.ini` di destinazione è un collegamento simbolico, l’avvio si ferma per preservarlo. Per la versione panoramica separata usa `./analysis/compila-wide.sh` dopo la preparazione e quindi `./avvia-wide.sh --verifica`. Le relative cartelle di lavoro sono in `analysis/work/wide`.

**Icona della finestra.** Entrambe le versioni Linux usano il file facoltativo `syndwarsfx_icon.png` della cartella dati preparata. I PNG fino a 512 × 512 conservano il canale alfa. I vecchi BMP con lo stesso percorso usano il magenta come colore trasparente. Se l’icona è illeggibile il gioco resta utilizzabile. Per aggiornare una versione esistente chiudi il gioco ed esegui `./analysis/compila-gl.sh` oppure `./analysis/compila-wide.sh`. La compilazione adatta una copia del codice SDL2 della finestra in `analysis/work/build`, lasciando intatti i sorgenti del motore.

### Civili in pericolo

**Controlla il marciapiede prima della seconda raffica.** In singolo con `--ambiente`, un colpo di Uzi, minigun o fucile di precisione può mettere in fuga un passante anche se lo manca di poco. Chi si trova dietro l’angolo può vederlo correre e scappare a sua volta. Prima di sparare ancora, lascia ai civili il tempo di sgombrare la linea di tiro o cambia angolo.

![Lo stesso marciapiede prima dell’incendio e durante la fuga](analysis/grafica/evacuazione-civili.png)

*Missione 3, prova controllata. Due passanti impulsivi scappano dall’incendio al turno 64. Il testimone in azzurro li vede correre al turno 68, esita per tre turni e poi li segue. Tutti e tre erano già in strada.*

**Tieni d’occhio la strada laterale.** Due o tre passanti possono formare un gruppo se per un tratto camminano vicini, si vedono e procedono in direzioni simili. Cercano di restare insieme. Se un incendio li separa, una volta passato il pericolo qualcuno potrebbe riattraversare la linea di tiro per raggiungere un compagno. Se lo perde di vista, per un breve periodo può dirigersi verso l’ultimo punto in cui lo ha visto. Gli ostacoli e i pericoli ricordati possono impedire il ricongiungimento.

Il gioco controlla il primo tratto della traiettoria, fino al primo contatto. Un muro può impedire questa reazione. Anche gli incendi stradali vicini, i crolli, la caduta di detriti e le esplosioni dei veicoli surriscaldati possono provocare la fuga. Dopo quattro turni di simulazione, chi sta ancora scappando da un pericolo diretto può allertare fino a due passanti vicini che lo vedono. Dà la precedenza ai compagni, ma se è solidale avvisa prima i feriti. A parità di priorità conta la distanza. L’allarme si ferma ai testimoni.

Chi vede morire un compagno da vicino può fuggire e ricordare il luogo. Questa reazione non propaga l’allarme. Una separazione prolungata, la persuasione o un nuovo ordine di missione possono spezzare il legame. I civili mantengono la loro fazione e restano autonomi. I salvataggi non conservano questi legami.

![I due passanti in verde e in beige camminano insieme, si separano dopo l’allarme e si riavvicinano](analysis/grafica/gruppi-civili.png)

*Missione 3. Segui i passanti in verde e in beige nel [filmato di 11,5 secondi](analysis/grafica/gruppi-civili.mp4). Un terzo passante si unisce a loro prima di un colpo ravvicinato simulato. Dopo l’allarme, tra i turni 220 e 236, la distanza tra i primi due scende da 390 a 156 unità di mappa. Il terzo è ancora lontano alla fine della prova.*

**Osserva dove vanno i passanti quando cessano gli spari.** Ciascuno ricorda fino a due zone di pericolo. Può cambiare strada durante la fuga o evitare lo stesso angolo quando riprende a passeggiare. Se quella strada è l’unica via d’uscita, può ancora percorrerla. Ogni civile mantiene lo stesso temperamento per tutta la missione. Il ricordo si attenua nel tempo e la sua durata si conta dall’ultima volta che il passante ha avvertito il pericolo in quel punto.

| Temperamento | Cosa puoi osservare | Memoria in turni di simulazione |
| --- | --- | ---: |
| Prudente | Preferisce una via che metta un muro tra sé e la minaccia. | 224 |
| Impulsivo | Dà più peso alla distanza dal pericolo e dimentica prima il luogo della minaccia. | 112 |
| Esitante | Può immobilizzarsi fino a tre turni se vede qualcuno fuggire o se un proiettile gli passa vicino. Un pericolo immediato interrompe la pausa. | 160 |
| Solidale | Avverte prima i feriti. Una volta al sicuro può rallentare per farsi raggiungere da uno di loro. | 192 |

![Lo stesso passante nello stesso istante, sul percorso abituale a sinistra e dopo la deviazione a destra](analysis/grafica/memoria-civili.png)

*Missione 3, turno 152. A sinistra il passante attraversa la strada normalmente. A destra ha evitato la zona di un colpo simulato al turno 127, deviando di 45° nove turni dopo. In entrambe le prove ha già ripreso a camminare. I ricordi si azzerano al riavvio della missione e non vengono scritti nei salvataggi.*

Nei primi 24 turni di fuga, un passante solidale può ridurre il passo al 75% se un ferito resta indietro. Il ferito deve riuscire a correre da solo e non recupera salute. Prima di sparare ancora, controlla entrambi i lati della strada anche se il primo fuggitivo è già al riparo.

I civili evitano quando possibile i tratti di strada a rischio d’incendio. Se un ostacolo blocca il passo, possono cambiare direzione. In un vicolo cieco possono comunque restare intrappolati. Queste reazioni funzionano anche quando il monitor incendi è spento, senza nuovi tasti né modifiche al formato dei salvataggi. Una normale passeggiata a tempo può essere interrotta. Sono esclusi i persuasi, chi è a bordo di un veicolo, i passanti con vincoli di movimento o ordini condizionati e le persone o i gruppi identificati negli obiettivi di missione. Le partite in rete e i replay conservano il comportamento originale.

### Una missione a Londra

| Parete danneggiata | Crollo progressivo |
| --- | --- |
| ![Locali esposti e facciata superstite](analysis/grafica/vga-ala-144.png) | ![Polvere e detriti durante il cedimento](analysis/grafica/vga-ruin-130.png) |

Con `--ambiente` prova a perforare due punti vicini alla base dello stesso muro lungo. Lascia un intervallo tra gli impatti. I colpi successivi attraverso lo stesso foro non lo allargano. Attendi il distacco del pannello, poi assegna un punto di arrivo a terra oltre la breccia. Un’apertura utile per il tiro può essere ancora troppo stretta per attraversarla.

**Incendi stradali e brecce.** Con `--ambiente` un muro intatto può proteggere dalle fiamme un impianto carico sull’altro lato. Una breccia può aprire una strada sia alla squadra sia al fuoco. Ogni cella in fiamme tenta di propagare l’incendio una sola volta, dopo 12 turni di simulazione. Il vento stabilisce l’ordine delle quattro celle vicine. Se trova un muro, il fuoco cerca un’altra direzione e può raggiungere fino a due celle, una sola sotto la pioggia. La breccia deve essere già aperta dove la linea fra i centri delle celle incontra la parete. A una scintilla basta meno spazio che a un agente. [Incendio stradale a Londra](analysis/grafica/vga-incendio-strada.png) · [Risultati delle prove](analysis/opengl/prove/incendi.txt)

**Passaggio dopo un incendio.** Dal primo turno senza fiamme, il pianificatore e le guardie in ritirata possono tornare a usare quel tratto di strada. Ogni cella brucia per 48 turni sotto la pioggia, 60 sulla neve o 92 all’asciutto. La traccia scura resta per altri 50 turni e impedisce la riaccensione immediata. Le macerie rallentano ancora il passo e le lastre possono chiudere il passaggio. Un’onda di pressione secondaria lascia all’edificio almeno un punto di salute. Un incendio prolungato può comunque far crollare una struttura indebolita.

![Strada di Londra ai turni 90 e 120, con sette focolai a sinistra e quattro a destra](analysis/grafica/vga-riapertura.png)

**Controlla la strada prima di muoverti.** In una missione in singolo con `--ambiente`, premi **Ctrl + Maiusc + F** per attivare **FUOCO**. Premi di nuovo per passare a **URGENZE**, che nasconde solo i dischi degli incendi con più di 12 turni residui. Alla terza pressione il monitor si spegne. La scelta si azzera a ogni missione e non entra nei salvataggi. Il monitor è disattivato in rete e nei replay.

**12T** indica i prossimi 12 turni di simulazione. A guide spente la riga sotto i monitor mostra la legenda dei segni sulla strada.

| Segno | Come leggerlo |
| --- | --- |
| **FIAMMA** · Bordo corallo | Il numero nel disco indica quanti turni mancano allo spegnimento. |
| **RISCHIO** · Targhetta ambra con angoli smussati | Il numero indica tra quanti turni la cella potrebbe prendere fuoco. Due barre chiare ai lati segnalano un impianto carico che potrebbe esplodere. |
| **SPENTO** · Spunta turchese | Per 12 turni dopo lo spegnimento la spunta indica il tratto anche se resta del fumo. Un trattino ambra in basso segnala che le macerie rallentano ancora il passo. Gli ostacoli solidi possono ancora bloccare il passaggio. |

![Previsione degli incendi stradali a Londra con conti alla rovescia e segni sui focolai appena spenti](analysis/grafica/vga-previsione-incendi.png)

Leggi ogni riga da sinistra a destra. Al turno 14 le due celle con impianti carichi potrebbero incendiarsi dopo sei turni. Al 60 bruciano sette celle. Al 90 **URGENZE** mostra solo il focolaio a cui restano dieci turni. La riga in basso segue la stessa strada ai turni 100, 116 e 124. La prima spunta compare nel fumo. Gli ultimi quattro focolai si spengono insieme e su due delle quattro celle restano macerie.

**Confronta le vie prima di cambiare ordine.** Premi **Maiusc + F7** per l’agente controllato o **Ctrl + F7** per la squadra. Premi **Ctrl + Maiusc + 9** per chiedere le stime. **ORDINI** controlla il percorso residuo dalla posizione di ciascun agente. **STIME** controlla ogni alternativa valida dal punto di partenza della stima, anche senza cornice bianca. La cifra identifica un agente il cui percorso attraversa una cella a rischio. Il trattino indica che per quel posto non ci sono avvisi.

![Quattro esempi del monitor incendi con la legenda o gli avvisi distinti per ordini e stime](analysis/grafica/dossier-esiti-fuoco.png)

Sono quattro esempi distinti della stessa riga. Nel terzo, `ORDINI -2-4` segnala i percorsi attuali degli agenti 2 e 4, mentre `STIME 1-3-` segnala le alternative di 1 e 3. Nella guida di squadra premi **Ctrl + Maiusc + 8** per esaminare le alternative disponibili una alla volta. Il monitor verifica dove passano i percorsi senza stimare quando gli agenti arriveranno sul posto. Gli ordini di movimento e le prenotazioni ai varchi restano invariati.

La previsione segue gli incendi stradali già in corso. Tiene conto di raffiche, meteo, dislivelli, muri, aperture previste delle brecce e limite di 32 focolai simultanei. Nuove esplosioni o incendi provenienti dagli edifici possono cambiare la situazione.

Uzi, minigun e fucile di precisione perdono energia con la distanza. Materiali, angolo e munizioni cambiano la risposta della superficie. I vetri producono schegge e i colpi possono rimbalzare. Un secondo urto da crollo entro 48 turni provoca il 50% di danni aggiuntivi su edifici standard con al massimo il 75% di salute. L’onda secondaria conserva almeno un punto di salute.

La ricerca locale A* considera brecce, pendenze, fuoco, arredi caduti e lastre atterrate.

**Superare un incendio stradale.** Con `--ambiente`, ordina a un agente a piedi di raggiungere un punto sicuro oltre le fiamme. Il pianificatore locale può scegliere una strada laterale anche senza brecce. Se dopo una ricerca fallita divampa un nuovo incendio sulla linea diretta, l’agente può cercare subito una deviazione. Per reindirizzarlo cambia la destinazione. Gli ordini fuori dall’intervallo di 160–3.072 unità, le destinazioni in fiamme e i casi senza una deviazione praticabile restano al sistema originale.

![L’agente passa sotto l’incendio e poi cambia lato quando le fiamme si propagano](analysis/grafica/deviazione-incendio.svg)

**Quando il fuoco si propaga.** Il pianificatore controlla i tratti ancora da percorrere. Se prende fuoco una strada più avanti, l’agente può cambiare lato prima di arrivare alla svolta bloccata. La destinazione rimane la stessa. La squadra condivide due ricerche per turno, quindi un compagno potrebbe dover aspettare. Se entrambe le strade sono chiuse, scegli un’altra meta.

Nella [prova registrata](analysis/opengl/prove/navigazione.txt), la traccia ciano passa sotto il primo incendio nel riquadro 01. Quando la strada prende fuoco nel riquadro 02, il percorso si sposta sopra le fiamme. Il tratteggio indica le alternative bloccate. Ogni quadrato grande misura 256 unità di mappa per lato.

**Supera un crollo.** Con `--ambiente`, indica un punto sicuro oltre una lastra caduta o un oggetto pesante che si è fermato in strada. Un agente a piedi può imboccare una via laterale anche senza incendi o brecce. Se un secondo oggetto cade più avanti sul percorso, la guida nasconde la traccia bloccata e l’agente può cambiare strada prima di raggiungere l’ostacolo. La meta resta la stessa.

![Due percorsi registrati da A a B. Il primo aggira una lastra. Il secondo evita anche un oggetto pesante caduto sulla prima deviazione.](analysis/grafica/deviazione-detriti.svg)

Le macerie sparse rallentano il passo. Solo un ostacolo solido sul tragitto può attivare questa deviazione. Funziona anche a guida spenta e condivide il limite di due ricerche per turno. Vale lo stesso intervallo di 160–3.072 unità. Se la meta è ostruita, indica un punto libero nelle vicinanze.

**Passaggi in diagonale.** Con `--ambiente` il pianificatore locale controlla ogni cella attraversata, anche quando il percorso taglia un solo angolo. Un incendio sul tratto successivo può interrompere l’avvicinamento a una breccia. Un agente già tra le fiamme può uscire dalla cella. Se il percorso tocca soltanto un vertice, la diagonale resta disponibile quando muri, detriti e terreno lo consentono.

**Strade libere.** Nella versione OpenGL il controllo delle collisioni riparte senza contatti a ogni cella. In precedenza una cella vuota poteva fermare un agente per più passi durante un cambio di direzione. La correzione vale anche per il movimento ordinario fuori dal pianificatore locale.

**Segui la deviazione.** In giocatore singolo con `--ambiente`, premi **Maiusc + F7** per vedere da quale breccia passerà l’agente che controlli o da che lato aggirerà un incendio o un oggetto caduto. Le frecce pulsanti color ciano portano al rombo dorato. La traccia si aggiorna quando l’agente trova una deviazione e scompare finché il tragitto è bloccato. I movimenti ordinari e i piani nemici restano nascosti. La guida parte spenta a ogni missione. Ripeti il comando per nasconderla. F7 da solo ripristina lo zoom.

![Esercitazione a Londra con percorso fino al lato opposto del bersaglio virtuale arancione](analysis/grafica/percorso-tattico.png)

**Confronta i percorsi della squadra.** Con `--ambiente` premi **Ctrl + F7** per vedere chi passerà dalla stessa breccia o da quale lato ciascuno aggirerà un incendio. Segui le frecce fino alle mete numerate. L’agente 1 usa il ciano, il 2 l’ambra, il 3 il rosa e il 4 il verde lime. Se più agenti condividono la meta, i numeri appaiono affiancati. Puoi cambiare agente senza perdere la vista d’insieme. **Maiusc + F7** torna al percorso del singolo agente. Ripeti il comando attivo per nascondere la guida.

![Quattro percorsi colorati con mete numerate durante la prova di formazione a Londra](analysis/grafica/percorsi-squadra.png)

Entrambe le viste leggono i percorsi locali già calcolati. Non impartiscono ordini e non avviano nuove ricerche. I percorsi attivi dei quattro agenti condividono 64 indicatori. Sui tratti lunghi le frecce si diradano per lasciare spazio a tutte le mete. L’esercitazione londinese usa un bersaglio virtuale per mostrare insieme i quattro percorsi. In partita compaiono solo gli ordini validi sul terreno gestiti dal pianificatore locale.

**Distingui i compagni all’uscita di un vicolo.** Se due mete appaiono molto vicine sullo schermo, i cerchi numerati si separano in orizzontale. Ciascuno conserva il suo colore e la sua profondità. Se più agenti condividono un punto, leggi i numeri in ordine da sinistra a destra. Le frecce continuano a indicare le mete effettive. Puoi così chiedere una deviazione al compagno giusto anche quando tutti convergono sullo stesso ingresso.

![Quattro numeri distinti sopra le frecce convergenti nella prova londinese con mete virtuali ravvicinate](analysis/grafica/mete-vicine.png)

**Segui una meta al bordo dello schermo.** Con **Ctrl + F7** osserva le frecce mentre sposti la telecamera. Finché la meta è in campo, il suo numero rientra dal margine superiore o inferiore. Se il pannello della squadra copre il cerchio, il gioco cerca uno spazio libero nelle vicinanze. Le frecce continuano a puntare alla destinazione originale. Quando la meta esce dall’inquadratura, il numero scompare.

Nella prova di Londra vedi a sinistra il bordo superiore e a destra quello inferiore, entrambi ingranditi due volte. Il numero 1 scende sotto il pannello dell’arma e il 2 trova spazio accanto. Edifici, veicoli e pannelli estesi possono ancora nascondere un numero.

![Due coppie di mete numerate vicino ai bordi superiore e inferiore dello schermo](analysis/grafica/mete-bordi.png)

**Leggi i numeri accanto al radar.** Quando due mete raggiungono il margine destro del radar o la barra verticale a sinistra, i cerchi possono scorrere insieme verso destra. Leggili nello stesso ordine da sinistra a destra, poi segui le punte delle frecce per capire dove si fermeranno gli agenti. Gli anelli colorati identificano sempre gli stessi compagni.

Il primo ritaglio mostra 1 e 2 accanto alla barra di stato. Nel secondo, 3 e 4 affiancano il radar. Se una meta è molto all’interno del radar, il numero può restare nascosto. Sposta la telecamera per scoprirlo.

![I numeri della squadra rimangono in ordine accanto alla barra di stato e al radar](analysis/grafica/mete-radar.png)

**Anticipa le macerie.** Nell’immagine segui la traccia ciano da destra verso sinistra. **Una barra ambra** avverte che incontrerai detriti entro la prossima freccia o la meta. **Due barre** indicano macerie proprio sotto la freccia. La punta conserva il colore dell’agente. Sul terreno sgombro la traccia pulsa come di consueto.

Entrambe le guide seguono le curve tra le frecce anche quando gli indicatori si diradano nella vista di squadra. L’avviso si aggiorna quando i detriti compaiono o vengono rimossi. Un breve tratto tra l’agente e la prima freccia può ancora rimanere senza avviso. Se il fuoco interrompe il percorso, la traccia scompare finché torna disponibile una via sicura.

![Una barra anticipa il tratto con due barre lungo il percorso ciano verso la meta 1](analysis/grafica/percorso-macerie.png)

**Valuta il tempo di attraversamento.** Un passo che inizia sulle macerie copre tre quarti della distanza abituale prima del controllo delle collisioni. Vale anche per un agente in deviazione e per una guardia in ritirata, a guida spenta o accesa. La strada libera può essere più veloce anche se è più lunga. Il monitor confronta le distanze in unità di mappa, quindi controlla le frecce prima di scegliere.

![Lo stesso istante a Londra. A sinistra sulla strada libera l’agente 1 è più vicino alla meta che a destra sulle macerie](analysis/grafica/passo-macerie.png)

**Cambia strada senza cambiare meta.** Se la traccia porta sotto il tiro nemico, lascia la guida accesa e premi **Ctrl + Maiusc + F7** prima di raggiungere l’ostacolo. Se una cella in fiamme blocca la linea diretta, l’agente cerca un passaggio dal lato opposto del fuoco. Davanti a un muro cerca un’altra breccia. Anche nella vista di squadra il comando vale solo per l’agente che controlli.

**Scegli il lato dopo un crollo.** Se la prima deviazione espone un agente al tiro di un cecchino, chiedi un’altra via prima che superi la lastra. Il pianificatore prova ad aggirare dal lato opposto l’ostacolo solido più vicino che blocca la linea diretta verso la meta. Hanno precedenza un incendio su quella linea o una breccia ancora da attraversare. Il pianificatore verifica se la via è percorribile. La scelta del lato che offre riparo spetta a te.

Le frecce cambiano se il pianificatore trova un percorso praticabile. Se il secondo varco è troppo stretto o ostruito, resta il percorso precedente. Una nuova destinazione sostituisce la richiesta. Tenere premuti i tasti non avvia altre ricerche. Se un nuovo incendio o un oggetto appena caduto blocca il tragitto, la deviazione di sicurezza ha la precedenza. Il comando esclude il movimento ordinario e le manovre di combattimento.

![Due ordini sul terreno. La linea continua aggira il fuoco dall’altro lato o attraversa la seconda breccia per raggiungere B](analysis/grafica/percorso-alternativo.svg)

**Cambia il percorso di un compagno mentre copri la strada.** In giocatore singolo con `--ambiente`, apri la guida di squadra con **Ctrl + F7**. Mantieni il controllo dell’agente 1 e premi **Ctrl + Maiusc + 3** per chiedere al 3 un’altra via verso la stessa meta. Usa il numero accanto alla destinazione, da **1 a 4** sulla fila superiore o sul tastierino numerico. Puoi inviare una richiesta distinta per ciascun agente. La squadra continua a condividere due ricerche per turno.

La selezione rimane invariata. Se il posto è vuoto, l’agente è incosciente o manca un percorso tattico attivo verso un punto, il comando non ha effetto. Rilascia il numero prima di ripetere la richiesta.

**Leggi l’esito della richiesta.** Per entrambi i comandi guarda sotto i riquadri degli innesti e dell’arma. **IN CODA** indica che l’agente attende una ricerca. **ALTRO LATO** conferma il cambio di lato attorno al fuoco o a un ostacolo solido. **NUOVO VARCO** conferma il cambio di breccia. **VIA INVARIATA** indica che l’agente conserva il percorso attuale.

**Quanto tempo guadagni?** Quando l’agente cambia strada, **T** confronta il tempo stimato sul nuovo percorso con quello sul precedente. Le distanze in unità di mappa (**U**) partono dalla stessa posizione. L’agente 02 percorre ancora 1.168 unità, ma evita 256 unità di macerie. **T-7%** indica che dovrebbe impiegare circa il 7% in meno. L’agente 03 passa per un’altra breccia e aggiunge 55 unità al tragitto. **T+4%** indica che impiegherà un po’ di più.

La stima di un cambio di strada usa il terreno al momento della ricerca e presume un passo costante, ridotto a tre quarti sulle macerie. **T 0%** indica tempi equivalenti dopo l’arrotondamento. Ferite, code ai varchi e nuovi crolli possono cambiare il tempo effettivo. La barra si accorcia per 32 turni di simulazione. La guida di squadra mostra un esito per agente.

![Quattro esempi con richiesta in coda, cambio di lato più rapido del 7%, altra breccia più lenta del 4% e percorso invariato](analysis/grafica/dossier-esiti-percorso.png)

**Confronta due strade prima di dare l’ordine.** Premi **Ctrl + Maiusc + 9** sulla fila superiore o sul tastierino. Con **Maiusc + F7** confronti le vie dell’agente controllato. Con **Ctrl + F7** confronti quelle della squadra. Gli agenti proseguono sulla strada attuale. Le frecce continuano a indicare la via che stanno seguendo.

**STIMA LATO** confronta i due lati di un incendio o di un ostacolo solido. **STIMA V 0>1** confronta due varchi e conta gli altri agenti diretti verso ciascuno. Nell’esempio il 02 potrebbe risparmiare il 4% del tempo, ma raggiungerebbe il varco del primo agente. Il 03 potrebbe guadagnare il 7% aggirando il fuoco dall’altro lato.

La stima resta visibile fino a 32 turni di simulazione. Per cambiare strada puoi usare **Ctrl + Maiusc + F7** o, nella guida di squadra, **Ctrl + Maiusc + 1–4**. Il nuovo ordine ricalcola il tragitto dalla posizione raggiunta nel frattempo. Una richiesta di stima lascia in coda gli ordini già impartiti.

![Tre stime prima di cambiare strada. Due varchi con un compagno sul passaggio alternativo e un cambio di lato più rapido del 7%](analysis/grafica/dossier-esiti-stima.png)

**Segui i compagni diretti alle brecce.** Nell’anteprima con **Ctrl + Maiusc + 9** il numero a sinistra conta i compagni che devono ancora attraversare il tuo varco. Quello a destra conta chi è diretto al varco alternativo. I valori cambiano quando un compagno passa, cambia ordine o non può più proseguire. Contano solo gli ordini attivi. Puoi confrontare le due vie senza prenotare passaggi.

Segui l’agente 02 in tre momenti. **0>1** in arancione segnala che il varco più rapido è anche il più affollato. Quando il compagno passa, **0>0** in bianco indica che entrambi i varchi sono liberi da altri agenti della squadra. Un altro compagno si dirige verso il varco attuale del 02 e **1>0** in ciano favorisce l’alternativa. **T-4%** resta invariato perché misura il tempo di cammino ed esclude le attese.

![Tre letture per l’agente 02. Un compagno sul varco alternativo, entrambi liberi, poi un compagno sul varco attuale](analysis/grafica/dossier-esiti-flusso.png)

Nella guida di squadra prova **Ctrl + Maiusc + 1** mentre osservi il 02. Se il primo agente cambia varco, i numeri del secondo si aggiornano senza far ripartire il conto alla rovescia. Nella prova con due brecce, cambiando due volte la strada del primo agente, il 02 passa da **0>1** a **1>0** e poi di nuovo a **0>1**.

**Guarda la deviazione sulla strada.** Attiva la guida singola con **Maiusc + F7**, poi premi **Ctrl + Maiusc + 9**. Le frecce ciano indicano l’ordine attivo. I punti avorio tracciano l’alternativa dalla posizione in cui hai chiesto la stima. La destinazione è la stessa. Nella guida di squadra le stime compaiono inizialmente nei messaggi individuali.

I punti scompaiono alla scadenza della stima o se una delle due vie si blocca. Ripeti il confronto dopo esserti spostato per aggiornarlo. Le frecce, gli avvisi di macerie e la meta hanno la precedenza. Se gli effetti della scena occupano lo spazio rimasto, i punti possono diradarsi o mancare. L’[esercitazione a Londra](analysis/opengl/prove/percorso-stima.txt) mostra due vie attorno allo stesso punto.

![Le frecce ciano indicano il percorso attivo e i punti avorio mostrano una seconda via verso la stessa meta](analysis/grafica/percorso-stima.png)

**Prima di svoltare, controlla il fondo stradale.** Sulla via proposta un **anello ambra** avverte che incontrerai macerie nel tratto verso il prossimo punto o la meta. Un **disco ambra pieno** indica che proprio lì il passo scende a tre quarti. I simboli si aggiornano anche se il crollo avviene dopo il confronto.

![Un anello ambra precede i dischi pieni sulle macerie lungo la deviazione a sinistra. Le frecce ciano continuano sulla destra](analysis/grafica/percorso-stima-macerie.png)

**Esamina l’alternativa di un compagno senza prenderne il controllo.** Attiva i percorsi di squadra con **Ctrl + F7** e chiedi un confronto con **Ctrl + Maiusc + 9**. Quando compaiono le stime premi **Ctrl + Maiusc + 8** per tracciare una deviazione sulla strada. Una cornice bianca evidenzia il numero dell’agente nel messaggio. Ogni pressione passa al numero successivo saltando le stime in coda, quelle scadute e le vie bloccate. Dopo l’ultimo risultato premi ancora per nascondere i punti. Funziona anche sul tastierino.

![La cornice bianca attorno a 02 indica la proposta in esame. Le tre stime rimangono visibili](analysis/grafica/dossier-esiti-scelta.png)

**Ritrova lo stesso agente sulla strada.** Cerca il numero scuro su un disco avorio alla meta. Il bordo conserva il colore delle frecce dell’agente. Nell’esempio di Londra segui il bordo ciano attorno al numero **1**. Gli altri tre numeri restano bianchi su dischi scuri. L’evidenziazione segue la proposta in esame e si spegne alla fine del confronto.

La meta resta evidenziata anche quando mancano i punti. Se la destinazione è fuori schermo, la cornice nel messaggio identifica l’agente. Scorrere le proposte conserva la scadenza e le assegnazioni ai varchi senza avviare altre ricerche. **Ctrl + Maiusc + 9** ripete il confronto e nasconde la linea tratteggiata. Per chiedere un cambio di strada usa **Ctrl + Maiusc + 1–4** con il numero dell’agente desiderato.

![Il disco avorio con bordo ciano indica la meta 1. Le altre mete conservano il fondo scuro](analysis/grafica/percorso-stima-squadra.png)

Sui percorsi lunghi puoi seguire la deviazione anche quando la squadra usa tutti i 64 indicatori. La guida può aggiungere fino a 63 punti sotto le frecce. Nella prova di Londra qui sotto, segui la curva a sinistra dell’agente 1 oltre le macerie. Le frecce sono più ravvicinate solo in questa prova.

![Quattro percorsi con 64 indicatori attivi e una deviazione di 18 punti verso la meta 1](analysis/grafica/percorso-stima-densa.png)

**Trova il maggior risparmio di tempo.** Nella guida di squadra, dopo **Ctrl + Maiusc + 9**, premi **Ctrl + Maiusc + 6** sulla fila superiore o sul tastierino. La cornice passa alla proposta valida con il maggior risparmio percentuale. Il confronto include le deviazioni attorno agli ostacoli ed esclude i varchi dove si incontrerebbero più compagni. A parità di risparmio prevale il numero di agente più basso. Se nessuna via idonea fa guadagnare tempo alla precisione mostrata, la cornice e i punti scompaiono. Le stime restano visibili.

Qui il 03 risparmierebbe il 7% aggirando le macerie. Il 02 guadagnerebbe il 4% ma troverebbe un compagno in più al varco. Ripeti **Ctrl + Maiusc + 6** per confrontare i valori aggiornati. Fra due confronti la cornice rimane sullo stesso agente finché la proposta è valida. Per chiedere una nuova ricerca solo per lui premi **Ctrl + Maiusc + 7**.

![La cornice evidenzia il 03 con un risparmio del 7%. Il 02 troverebbe un varco più affollato](analysis/grafica/dossier-esiti-vantaggio.png)

**Cerca un varco meno affollato.** Se due agenti puntano alla stessa apertura, puoi separarli anche a costo di far camminare un po’ di più uno dei due. Nella guida di squadra (**Ctrl + F7**) chiedi le stime con **Ctrl + Maiusc + 9**, poi premi **Ctrl + Maiusc + 5** sulla fila numerica o sul tastierino. La cornice e la linea a punti indicano chi eviterebbe più compagni cambiando varco. A parità di compagni evitati prevale la variazione percentuale di tempo più bassa, poi il numero di agente inferiore.

Nell’esempio il 01 e il 02 potrebbero entrambi passare da un varco condiviso a uno libero (**1>0**), camminando il **4%** in più. La cornice sceglie il 01. La deviazione più veloce del 03 aggira un ostacolo e lascia invariata la coda. Per mandare il 01 dall’altra parte premi **Ctrl + Maiusc + 1**. L’ordine cerca di nuovo la via dalla posizione attuale. Prima di deviare anche un altro compagno ricontrolla il traffico.

**Ctrl + Maiusc + 5** seleziona solo una stima. Ripeti il comando per confrontare i conteggi aggiornati. Se nessuna proposta valida riduce l’affollamento, la cornice scompare. Restano invariati ordini, prenotazioni, agente controllato e scadenza delle stime.

![Il 01 e il 02 potrebbero evitare un compagno con il 4% di tempo in più. A parità di condizioni la cornice va al 01](analysis/grafica/dossier-esiti-coda.png)

**Separa gli agenti solo se il secondo varco è ancora meno affollato.** Nella guida di squadra incornicia una stima fra due varchi e premi **Ctrl + Maiusc + meno** sulla tastiera o sul tastierino. Il pianificatore cerca di nuovo la via per il solo agente in esame. Può accettare un tragitto più lungo, ma solo se al momento della ricerca ci sono meno compagni diretti alla seconda apertura. Con una stima di aggiramento, una previsione scaduta o nessuna cornice il comando non impartisce ordini.

Nell’esempio **VARCO 1>0** conferma che il 01 ha cambiato percorso. Il tempo di cammino aumenta del **4%**. Il 02 prosegue sulla strada iniziale. La sua stima ora indica **ORA V 0>1** perché cambiando lato tornerebbe dietro al 01. Se il compagno avesse già superato il varco prima del controllo, **CODA 0>0** avrebbe lasciato il 01 sulla strada iniziale. I numeri contano gli altri agenti in avvicinamento al varco. La stima del cammino esclude le attese.

Se chiedi due separazioni nello stesso turno, il secondo controllo tiene conto del nuovo tragitto del primo agente. Così due compagni possono dividersi senza finire entrambi all’altro varco. Durante l’attesa, una nuova stima o una ricerca per velocità lascia in coda la richiesta. Un ordine diretto con **Ctrl + Maiusc + 1–4** per lo stesso agente ha la precedenza.

![Il 01 cambia varco, il 02 vede invertirsi la coda e il 03 conserva la stima di aggiramento](analysis/grafica/dossier-esiti-separa.png)

**Quanta strada faresti sulle macerie?** Con una delle due guide attive chiedi una stima con **Ctrl + Maiusc + 9**. Premi **Ctrl + Maiusc + R** per alternare la distanza totale (**U**) e quella sulle macerie (**M**), entrambe in unità di mappa. A sinistra leggi la via attuale, a destra la proposta. Per il 03 **256 > 0 M** in ciano significa che la deviazione eviterebbe tutte le 256 unità sulle macerie. Il rosso segnala un aumento, il bianco la parità.

Le misure partono dal punto iniziale del confronto. Se cambia il terreno, la stima si aggiorna senza spostare la scadenza. Nella vista **M** compare **ORA** anche quando cambia una delle due distanze sulle macerie. **T** continua a confrontare il tempo di cammino sull’intero percorso, escluse le attese ai varchi. Chiudendo la guida si torna a **U**.

![Tre stime con più macerie, la stessa distanza sulle macerie e meno macerie. Il 03 potrebbe evitarne 256 unità](analysis/grafica/dossier-esiti-macerie.png)

**Trova il compagno che eviterebbe più macerie.** Premi **Ctrl + Maiusc + M** nella guida di squadra. La guida esclude i varchi più affollati e incornicia la stima valida con la maggiore riduzione di **M**. A parità prevale la percentuale **T** più bassa, poi il numero di agente inferiore. Se trova una proposta, la guida passa alla vista **M**. Se nessuna via soddisfa i criteri, la cornice scompare. Ripeti il comando per confrontare i dati aggiornati. Gli ordini restano invariati.

![La cornice bianca indica il 03, l’unico che percorrerebbe meno strada sulle macerie](analysis/grafica/dossier-esiti-filtro.png)

**Cambia strada solo se attraversi meno macerie.** Con una stima valida premi **Ctrl + Maiusc + più**. Con gli stessi modificatori funzionano anche il tasto **=** e il **+** del tastierino. Nella guida di squadra il comando riguarda solo l’agente incorniciato, nella guida singola quello controllato. Il pianificatore ripete la ricerca dalla posizione attuale. Accetta anche una via più lenta se la distanza arrotondata sulle macerie diminuisce e l’affollamento al varco non aumenta.

Qui il 03 vede **MENO DETRITI** e cambia lato. Per il 01 e il 02 **SCARTATA** indica che sulla nuova via la distanza sulle macerie sarebbe uguale o maggiore. Se la deviazione evitasse macerie ma portasse a un varco più affollato, **CODA 0>1** lascerebbe l’agente sulla sua strada. **VIA INVARIATA** indica che la ricerca non ha trovato alternative.

![Il 01 e il 02 mantengono la loro strada. Il 03 passa sul lato sgombro dalle macerie e risparmia il 7% del tempo di cammino](analysis/grafica/dossier-esiti-pulito.png)

**Controlla quale ricerca è in attesa.** Accanto a **IN CODA** leggi il tipo di richiesta. Per lo stesso agente prevale quella con priorità maggiore. In ordine decrescente trovi **ALTERNATIVA** (ordine diretto), **MENO CODA** (varco meno affollato), **MENO DETRITI** (meno macerie), **MENO TEMPO** (via più rapida) e **STIMA** (confronto).

![Quattro ricerche in attesa per una stima, una via più rapida, un varco meno affollato e un percorso con meno macerie](analysis/grafica/dossier-esiti-richieste.png)

**Ritira una ricerca in attesa.** Premi **Ctrl + Maiusc + Backspace** per annullare le richieste in coda dell’agente controllato nella guida singola o di tutti gli agenti nella guida di squadra. Vale per le stime, le vie più rapide, i percorsi con meno macerie, i varchi meno affollati e la richiesta diretta di un percorso alternativo. Gli agenti continuano a muoversi. Le stime pronte conservano la scadenza e i cambi di percorso già eseguiti restano validi. Se la coda è vuota, il comando non ha effetto.

Il gioco può eseguire due ricerche per turno. Qui il 01 e il 02 hanno già ricevuto le stime quando premi la combinazione. Solo il 03 mostra **RICERCA ANNULLATA**, con una barra bianca che si esaurisce in 32 turni di simulazione.

![Il 01 e il 02 conservano le stime mentre il 03 ritira la ricerca in attesa](analysis/grafica/dossier-esiti-annulla.png)

**Cerca una via più rapida solo per l’agente incorniciato.** Nella guida di squadra confronta le vie con **Ctrl + Maiusc + 9**, evidenzia un compagno con **Ctrl + Maiusc + 8** e premi **Ctrl + Maiusc + 7** per chiedere una nuova verifica solo per lui. Funzionano la fila superiore e il tastierino. Mantieni il controllo del tuo agente. Gli altri conservano gli ordini e le loro stime proseguono fino alla scadenza iniziale. Senza cornice o con una stima ormai scaduta o impraticabile il comando non impartisce ordini.

L’agente continua a camminare mentre la richiesta è in coda. La ricerca riparte dalla posizione attuale e verifica di nuovo fondo stradale e affollamento. Il percorso cambia solo se il tempo diminuisce alla precisione mostrata e i compagni diretti alla seconda breccia non superano quelli diretti alla prima. Nell’esempio il 02 risparmierebbe il 4%, ma **CODA 0>1** indica che raggiungerebbe un compagno all’altro varco. Il 02 resta sulla sua strada. Se il compagno libera il varco prima della verifica, lo stesso risparmio può far cambiare percorso. Per controllare tutta la squadra usa **Ctrl + Maiusc + 0**.

![Solo il secondo agente riceve l’avviso di coda. Il primo e il terzo mantengono le stime](analysis/grafica/dossier-esiti-mirato.png)

**Il vantaggio può cambiare mentre cammini.** Durante l’anteprima con **Ctrl + Maiusc + 9**, la guida singola e quella di squadra aggiornano **T** se compaiono o spariscono macerie su una delle due vie. **ORA LATO** e **ORA V** segnalano una variazione della percentuale arrotondata o del numero di compagni in coda. Se per aggirare un incendio si passa da un altro varco, la guida ricontrolla entrambe le code anche durante la stima di lato. Nella vista **M** anche il cambiamento di una delle due distanze sulle macerie attiva **ORA**. Quando i valori tornano quelli iniziali ricompare **STIMA**.

Nell’esempio segui l’agente 03 in tre momenti diversi. Le due vie misurano entrambe 1.168 unità. Con le macerie sulla strada attuale la deviazione fa risparmiare il 7%. A strade libere i tempi si equivalgono. Con le macerie solo sulla deviazione servirebbe il 7% in più.

![Tre istanti della stessa anteprima del 03. Il tempo passa da T−7% a T 0% e poi a T+7%, a parità di distanza](analysis/grafica/dossier-esiti-fondo.png)

La guida confronta sempre i due tragitti dal punto della richiesta. Ripeti il comando per partire dalla posizione attuale. Il confronto dura al massimo 32 turni e scompare se una via si blocca o se il tuo agente ha già attraversato la breccia attuale. Gli ordini eseguiti o scartati conservano i valori della decisione.

**Cambia strada solo se risparmi tempo.** Dopo un crollo, premi **Ctrl + Maiusc + 0** sulla fila superiore o sul tastierino. Con la guida singola (**Maiusc + F7**) il comando riguarda l’agente controllato. Con la guida di squadra (**Ctrl + F7**) ciascun agente con una deviazione attiva verso un punto confronta il proprio percorso con un’alternativa. La squadra conserva le destinazioni e la selezione attuale.

Un agente cambia lato o varco solo se **T** mostra un risparmio di almeno l’1% dopo l’arrotondamento. **SCARTATA** indica che ha tenuto la strada attuale. La seconda distanza e **T** descrivono l’alternativa scartata. Nell’esempio il 02 evita un cambio inutile e il 03 evita di allungare il tragitto. Il 04 prende il varco più vicino. Se preferisci una deviazione per evitare il tiro nemico, usa **Ctrl + Maiusc + F7** o **Ctrl + Maiusc + 1–4**. Una richiesta manuale in coda ha la precedenza.

![Confronto dei tempi per quattro agenti. Il primo e il quarto cambiano percorso, gli altri mantengono la via attuale](analysis/grafica/dossier-esiti-tempo.png)

**Tieni liberi i varchi.** Con **Ctrl + Maiusc + 0**, l’agente conserva la strada attuale se il varco più rapido è già sulla rotta di più compagni. **CODA 0>1** significa che nessun altro deve attraversare il suo varco e un compagno deve ancora passare da quello proposto. Nell’esempio il percorso alternativo del 02 richiederebbe il 4% di tempo in meno a strada libera. Il 02 resta sul proprio lato e lascia la breccia più vicina al primo agente.

A parità di compagni conta il tempo. Se due agenti puntano alla stessa breccia, riprova dopo che il primo è passato. Per usare comunque il passaggio condiviso puoi chiedere un cambio manuale, anche dalla guida di squadra con **Ctrl + Maiusc + 2** per il secondo agente.

![Due varchi distinti. Il primo agente rifiuta il percorso più lento, il secondo evita il passaggio già scelto dal primo](analysis/grafica/dossier-esiti-varchi.png)

**Movimento di squadra.** Se ordini a due agenti di superare un muro, il secondo può scegliere una breccia vicina per evitare la coda. Se resta un solo varco praticabile possono condividerlo. Chi aspetta riparte appena si libera il passaggio. Un compagno privo di sensi o su un altro piano non trattiene la fila. Se cambi destinazione, il pianificatore può cercare un altro passaggio al primo turno disponibile anche dopo una ricerca fallita.

**Combattenti fuori gioco.** Una guardia priva di sensi o fuori mappa non reagisce a una breccia, non arretra e non spara attraverso il varco. Un agente in queste condizioni lascia liberi entrambi i posti disponibili per la ricerca dei percorsi a ogni turno. Quando torna operativo, il pianificatore può valutare l’ordine ancora valido senza il ritardo di un tentativo fallito durante l’incoscienza.

**Apertura di un passaggio.** Puoi dare un ordine di movimento mentre si apre una breccia. Se la prima ricerca fallisce e l’ordine resta attivo, il pianificatore riprova appena si apre un varco vicino abbastanza largo per l’agente. Chi ha già un percorso valido lo mantiene.

Fino a quattro avversari della stessa fazione possono attaccare dai fianchi e alle spalle un bersaglio già acquisito. Un difensore a un terzo della salute o meno confronta tre direzioni di ritirata. Preferisce una diagonale sgombra alle macerie alle sue spalle. A parità di terreno arretra in linea retta. I compagni con armi automatiche possono coprire lo spostamento con raffiche brevi se il bersaglio è in gittata e la linea di tiro è libera.

[Balistica](analysis/grafica/coperture.mp4) · [Ritirata](analysis/grafica/tattica.mp4) · [Accerchiamento](analysis/grafica/aggiramento.mp4)

I filmati usano dimostrazioni guidate. Il segnalino arancione rappresenta un bersaglio virtuale. Le decisioni autonome vengono provate anche su mappe controllate.

### Grafica e atmosfera

La modalità VGA riconduce la scena a 256 colori. Il backend combina quattro campioni per pixel, attenuazione dei bordi e materiali procedurali. Gli agenti mantengono gli impermeabili. Le pose seguono corsa, mira, rinculo, frenate, cadute e ripresa. Bossoli, scintille, vetri, polvere e impronte reagiscono agli eventi della missione. I generatori [Sagome](analysis/opengl/sagome.c), [Metro](analysis/opengl/metro.c) e [Neon](analysis/opengl/neon.c) ricostruiscono i pacchetti in locale.

**Aggiornamento degli sprite.** Il motore conserva sulla GPU due mappe per tenute, pose e dettagli dei veicoli. Dopo il primo fotogramma aggiorna le aree occupate dagli sprite nella posizione attuale e in quella precedente, in fasce alte al massimo 32 righe. Così un agente che passa dietro un muro scompare anche dalla sua ultima posizione visibile. Nella [prova di rotazione a 960 × 540](analysis/opengl/prove/mappe-sprite.txt) i dati inviati per le due mappe scendono da 489,37 MB a 16,26 MB. Il risparmio dipende dallo spazio occupato dai personaggi. La misura riguarda i dati delle texture, esclude le letture diagnostiche e non permette di prevedere i fotogrammi al secondo.

| Pioggia | Neve |
| --- | --- |
| ![Londra sotto la pioggia](analysis/grafica/dossier-pioggia.png) | ![La stessa strada durante una nevicata](analysis/grafica/dossier-neve.png) |

Nelle missioni terrestri il tempo segue lo scenario. I lampioni illuminano le precipitazioni e i passi sollevano neve o spruzzi d’acqua. La pioggia si inclina nella direzione del vento che sposta fumo e polvere. La lunghezza delle scie segue la velocità apparente delle gocce. Le gocce vicine lasciano scie più lunghe, che si accorciano quando il vento rallenta la caduta. La neve cade più lentamente. I fiocchi seguono la stessa brezza, ma oscillano a due ritmi diversi, ciascuno con una fase propria e un lieve movimento verticale. Nelle missioni lunghe entrambi gli strati di precipitazioni continuano a scorrere quando il ciclo di animazione riparte. Sulla strada bagnata la prima increspatura parte dal tallone. Gli spruzzi sollevati dallo stivale ricadono seguendo la pendenza della strada. Dove atterra la goccia più alta si forma un piccolo anello che si allarga e svanisce in quattro passi di simulazione. A parità di gravità, le gocce più basse toccano terra prima di quelle lanciate più in alto. Le gocce si allungano lungo la direzione del moto sullo schermo e tornano più tonde quando rallentano. Quando il peso passa sulla punta, da lì si allarga un secondo anello più piccolo e tenue. Entrambi seguono la pendenza della strada bagnata, l’inclinazione e lo zoom della telecamera. Cambiare direzione di marcia non allunga le onde. Sui percorsi tattici e durante il movimento manuale sotto pioggia o neve, le impronte seguono la distanza effettivamente percorsa dopo gli urti. I piedi si alternano anche quando un movimento rapido copre due passi. Chi aspetta davanti a una breccia non lascia altre impronte. Sulle rampe tacco e punta seguono separatamente la pendenza del terreno. Sul bordo di un dislivello brusco l’impronta resta alla quota del tacco. Sulla neve, la polvere sollevata dietro lo stivale rallenta e segue il vento presente al momento del contatto. Al suolo un bordo chiaro evidenzia il tacco e la punta impressi nella neve. Le impronte restano orientate sulla strada quando ruoti la telecamera e svaniscono in un tempo doppio rispetto a quelle ordinarie. Sono indizi visivi per il giocatore. Il motore conserva gli ultimi 64 appoggi. Le immagini mostrano le due condizioni forzate per la prova grafica.

**Leggere il fumo.** Con `--ambiente` il fumo degli incendi stradali segue il vento durante la salita. Quando cambia la brezza, le volute già in aria continuano a spostarsi. Sotto la pioggia restano più basse. Appena le fiamme si spengono puoi attraversare la strada mentre il fumo si disperde. Le macerie possono ancora rallentarti.

![Londra ai turni 90, 124 e 151. Le fiamme lasciano posto al fumo che si dirada sopra le macerie.](analysis/grafica/vga-fumo-stradale.png)

Esegui `./analysis/cattura-fumo.sh` per riprodurre la [sequenza di Londra](analysis/opengl/prove/fumo-stradale.txt). Il riquadro centrale mostra il primo turno con tutti e sette i focolai spenti. Ogni voluta dura al massimo 27 turni di simulazione dalla sua emissione.

**Fuoco e lampioni.** In questa scena di prova il bagliore arancione a sinistra viene da un incendio. L’aria calda sopra le fiamme deforma l’immagine della strada. A destra un lampione illumina la pioggia. La foschia nel cono di luce e la distorsione dovuta al calore ora scorrono senza lo scatto che si ripeteva ogni 256 secondi di animazione. Quando il fuoco si spegne, la distorsione svanisce e il lampione continua a illuminare la pioggia.

Quando sposti la telecamera o cambi lo zoom, il bagliore arancione di un veicolo in fiamme resta alla quota del fuoco. I lampi sulla strada seguono la pendenza del terreno. La modifica riguarda solo l’illuminazione. I danni e la durata dell’incendio restano invariati.

| Lampione e incendio | Veicolo in fiamme in modalità VGA |
| --- | --- |
| ![Riflesso arancione sulla strada e pioggia nella luce del lampione](analysis/grafica/ottica-pioggia.png) | ![Bagliore del fuoco sul veicolo danneggiato a 960 × 540](analysis/grafica/vga-fuoco-veicolo.png) |

### Dossier, carriera e officina

Premi **Maiusc + F9** alla base o durante una missione in singolo. Con **Tab** avanzi di una scheda, con **Maiusc + Tab** torni alla precedente e con **Esc** chiudi il Dossier. Da Traguardi, Maiusc + Tab apre direttamente Officina. Le schermate di gestione originali restano disponibili.

**Navigazione con il mouse.** Fai clic sinistro su una scheda, categoria o medaglia per selezionarla. Un clic sulla scheda attiva conserva il preventivo di acquisto, cura o riparazione. Cambiare scheda annulla la conferma in sospeso. Gli spazi tra i pulsanti e le righe e le bande nere attorno al pannello ignorano i clic. Lo scorrimento orizzontale lascia invariata la selezione. Se stai modificando il nome in codice, premi Invio per confermare o Esc per annullare prima di cambiare scheda.

**La squadra a colpo d’occhio.** In Squadra, Carriera, Innesti e Officina fai clic sinistro su **01–04** per esaminare un altro agente nella stessa scheda. La croce indica un trauma locale, la clessidra la convalescenza. Possono comparire insieme. Il trattino indica un posto vacante. Il numero evidenziato seleziona l’agente del Dossier. In missione mantieni il controllo dello stesso personaggio.

![L’agente 01 ha un trauma ed è in convalescenza. Gli altri tre mostrano i colori della divisa.](analysis/grafica/dossier-agenti.png)

**Fai clic destro su un posto occupato** per aprire Innesti sul trauma più grave di quell’agente. A parità di gravità vale l’ordine delle zone anatomiche. In assenza di traumi si apre il torace. Con **G** puoi scorrere gli altri traumi della squadra. Il cambio di agente o l’apertura della diagnosi annulla il preventivo in sospeso senza addebiti e conserva le bozze.

| Carriera | Officina |
| --- | --- |
| ![Promozione prevista di Vespero a Elite con 1100 XP](analysis/grafica/dossier-carriera.png) | ![Preventivo per due armi dello stesso agente](analysis/grafica/dossier-revisione.png) |

**Traguardi** raccoglie 88 obiettivi in 11 categorie. **Squadra** conserva tre piani per ciascuna delle quattro posizioni. Le configurazioni del posto restano disponibili quando cambi agente. Acquisti e interventi consumano crediti della campagna.

**Avvisi in coda.** Se più medaglie si sbloccano durante uno scontro, apri Traguardi e premi **D** per chiudere insieme l’avviso visibile e quelli in attesa. Il contatore in basso indica quanti ne restano. In missione gli indicatori di ricarica, raffreddamento e inceppamento restano visibili sotto la notifica. Quando la coda si svuota tornano in alto. Il numero in **T** indica quanti passi di simulazione mancano prima di poter sparare, compresa l’eventuale ricarica in coda. La barra segue la fase in corso. Le medaglie restano consultabili con **N** e gli sblocchi successivi generano nuovi avvisi.

**Medaglie della sessione.** In Traguardi una **N** gialla identifica gli sblocchi ottenuti da quando hai avviato il gioco. Il contatore in basso li include anche dopo la scomparsa delle notifiche. Premi **N** per scorrerli a ritroso in ordine di notifica, tornando al più recente dopo il primo. Se parti da una medaglia di una sessione precedente o da un riquadro riservato, inizi dal più recente. Al riavvio il contatore riparte da zero e le medaglie restano nel profilo.

**Cronologia degli sblocchi.** In Traguardi premi **U** per ritrovare l’ultima medaglia dopo una notifica. **J** torna alla precedente e **K** passa alla successiva, anche tra categorie diverse. Da un riquadro riservato entrambi partono dall’ultimo sblocco. La voce SBLOCCO indica la posizione tra le medaglie ottenute, dalla più vecchia alla più recente. A parità di secondo vale il numero della medaglia. La navigazione si ferma agli estremi e usa le date già registrate nel profilo locale.

![Squadra con un piano salvato, una seconda bozza e i crediti mancanti](analysis/grafica/dossier-squadra.png)

**Confrontare dotazioni alternative.** In Squadra scegli l’agente con ← o →. Premi 1, 2 o 3 oppure fai clic sinistro su un profilo. Finché il Dossier resta aperto, ciascuno dei 12 profili conserva la propria bozza e la cronologia delle modifiche, anche se cambi agente da un’altra scheda. **BOZZA** in giallo indica un piano modificato. **BOZZE 01/12** segnala una sola bozza da salvare in tutta la squadra. Cambiare profilo annulla una conferma di acquisto in sospeso. Un clic sul profilo attivo o fra i pulsanti lascia intatta la bozza.

Premi **L** per ripristinare il piano salvato o, per un profilo libero, la dotazione di partenza. Z annulla anche il ripristino. **S** salva solo il profilo attivo. Salva ogni bozza che vuoi conservare prima di chiudere il Dossier. Alla chiusura perdi le modifiche non salvate e le cronologie.

**Condividere una bozza.** In Squadra premi B per copiare il piano e le quantità, comprese le modifiche non salvate. Scegli la destinazione con ← o → e 1, 2 o 3, poi premi V per sostituire la bozza. Puoi incollarla su altri agenti finché il Dossier resta aperto. Il preventivo tiene conto della dotazione del destinatario. Incollare annulla un acquisto in attesa di conferma e lascia invariati profili salvati, armi e crediti. Premi S per salvare il profilo di destinazione. Alla chiusura del Dossier la copia viene cancellata.

**Annullare le modifiche alla bozza.** In Squadra premi Z per annullare fino a 16 modifiche e Y per ripeterle. Puoi recuperare la bozza precedente dopo aver incollato un piano, applicato un suggerimento o cambiato le quantità. Una nuova modifica elimina i passaggi da ripetere. Z annulla una conferma in sospeso, ma non revoca un acquisto né sovrascrive un profilo salvato.

**Controllare il piano prima dell’acquisto.** In Squadra un + giallo indica che manca almeno un pezzo. Il numero accanto è la quantità desiderata. SLOT conta tutti i tipi di arma che l’agente porterebbe, inclusi quelli conservati fuori dalla bozza (EXTRA). Un 7/6 in rosso avverte che devi prima liberare un posto. RESIDUO indica i crediti che resterebbero dopo l’acquisto delle mancanze. MANCANO indica quanti crediti servono ancora. Restano validi i vincoli di ricerca e i limiti delle scorte.

**Adattare il piano al budget.** In Equipaggiamento apri Squadra, evidenzia un’arma della bozza e premi F. Il sistema riserva crediti e spazio prima per quell’arma, poi per le altre richieste in ordine di catalogo. Riduce le quantità impossibili da acquistare, anche per ricerca incompleta, e conserva gli oggetti richiesti già in dotazione. Non vende né acquista nulla. Premi Z per annullare, S per salvare il profilo adattato o Invio due volte per acquistare le mancanze.

**Carriera** segue invece la persona. A fine missione vinta, chi torna con il 50% di salute o meno necessita di una vittoria per guarire. Al 25% o meno ne servono due. È possibile schierare comunque l’agente, con una penalità al passo di sei punti percentuali per vittoria residua, tre per un veterano di Infiltrazione. Il recupero avanza anche in riserva.

A 650 XP si raggiunge il grado Veterano. Assalto aumenta il raffreddamento delle automatiche, Infiltrazione dimezza la penalità da convalescenza e Supporto raddoppia il recupero della squadra se lo specialista sopravvive. Tiratore porta al 70% la soglia d’usura per il rischio di inceppamento del fucile. Sabotaggio elimina l’usura aggiuntiva delle cariche speciali.

**Promozione prevista.** In missione apri **Carriera** e scegli un agente con ← o →. La parte tratteggiata della barra indica gli XP in gioco. **SE VINCI ORA** mostra il totale che l’agente conserverebbe se sopravvivesse, con il nuovo grado o gli XP ancora necessari per raggiungerlo. Nell’immagine Vespero parte da 974 XP. Con due eliminazioni valide e una persuasione guadagnerebbe 126 XP, esattamente quanto serve per raggiungere Elite. I bonus del nuovo grado si attivano dopo la vittoria.

**Danni per tipo di arma.** In Carriera premi **D** per vedere come il ruolo e il modulo attivi al grado attuale modificano i danni inflitti e subiti. Cambia agente con ← o →. Alla base puoi anche provare altri ruoli con **R** e moduli con **M**. Un Tiratore veterano con Ottica infligge il 25% in più col fucile di precisione, ma subisce il 5% in più da Uzi e minigun. La tabella esclude innesti, traumi e regolazioni dell’Officina. Premi di nuovo **D** per tornare alle statistiche.

![Danni inflitti e subiti da Vespero con il modulo Ottica](analysis/grafica/dossier-danni.png)

**Previsione di convalescenza.** In missione, Carriera mostra la salute dell’agente e quante vittorie servirebbero ancora per recuperare se vincessi adesso. Un veterano di Supporto superstite riduce di due passi anziché uno la convalescenza già in corso. Le nuove ferite vengono considerate dopo le cure. Concludere al 25% di salute lascia quindi due passi di recupero anche con il veterano. La previsione non modifica le condizioni dell’agente.

**Officina** gestisce sei famiglie di armi. Gli accessori modificano dissipazione, capacità o potenza. Le cariche cambiano il rendimento su persone, edifici e veicoli. In Equipaggiamento usa R per la revisione singola o T per tutte le armi usurate dell’agente. Il preventivo indica il totale e contrassegna le armi con REV. Invio conferma, una freccia annulla. Se il saldo è insufficiente, l’intero intervento viene annullato.

**Arma in mano.** Dopo aver confrontato più armi in missione, premi **U** in Officina o fai clic su **IN MANO** in alto a destra per tornare alla scheda dell’arma impugnata dall’agente selezionato. Funziona anche durante una ricarica o un inceppamento. Il comando sposta solo il cursore. Se l’agente è disarmato o impugna un’arma non gestita dall’Officina, il pulsante mostra tre trattini e la selezione resta invariata. Alla base rimangono visibili i crediti.

**Quanti colpi restano prima di una pausa?** In missione singola premi **Maiusc + F4** per mostrare o nascondere il riquadro dell’arma. Segue l’agente che controlli anche se il monitor degli innesti è fissato su un compagno. Ogni segmento vale un colpo o una carica. La tacca bianca sulla barra del calore indica il 60%. I comandi disponibili si accendono in azzurro. Durante il raffreddamento **+** permette di accodare la ricarica e **−** di annullarla.

Con 14 colpi su 16 e il 69% di calore, l’Uzi indica **RAFFICA 4**. Il quarto colpo porta al blocco se spari senza lasciare raffreddare l’arma. **DOPO 11 COLPI** è la raffica prevista alla fine della manutenzione in coda, a parità di bonus di raffreddamento. Durante un tiro in carica appare invece **CARICA** su 15. Il riquadro si nasconde se impugni un’arma che l’Officina non gestisce e riparte spento a ogni missione.

![Uzi con 14 colpi, raffica prevista di quattro e previsione di undici dopo la manutenzione](analysis/grafica/dossier-arma.png)

**Manutenzione senza pausa.** In missione singola **Maiusc + F5** avvia il raffreddamento anticipato dal 60% di calore. **Maiusc + F6** ricarica un caricatore o una cella parzialmente consumati. Durante il raffreddamento premi **Maiusc + F6** per accodare la ricarica e ripeti il comando per annullarla se ti serve l’arma prima. A caricatore vuoto la ricarica resta automatica. I comandi seguono l’agente che controlli anche se nel Dossier hai selezionato un compagno.

Il contatore indica l’attesa totale. Nell’esercitazione di Londra l’Uzi comincia a raffreddarsi per 20 passi. Dopo sei passi, aggiungendo i 18 della ricarica, l’attesa residua sale a 32. **RAFFR. + RIC.** indica che seguirà la ricarica. La barra segue la fase in corso.

![Contatore dell’Uzi a inizio raffreddamento, dopo aver accodato la ricarica e durante la ricarica](analysis/grafica/dossier-manutenzione.png)

**Manutenzione con il mouse.** In missione fai clic su **IN MANO** e confronta i tempi sui pulsanti sotto il pannello dell’arma. **F** avvia la ricarica, **V** il raffreddamento e **C** entrambi in sequenza. Il tempo in **T** indica la durata totale dell’operazione in passi di simulazione. La seconda riga di ogni pulsante mostra i colpi stimati della prossima raffica (**RAFFICA**) e il calore residuo (**CAL.**) alla ripresa. Confronta i valori prima di impegnare l’arma per capire se una sosta più lunga permette di sparare più colpi. Appaiono solo le azioni disponibili. Un clic sinistro avvia subito l’operazione e i pulsanti scompaiono fino alla fine del blocco.

Nell’esempio della minigun al 69% di calore, il raffreddamento richiede 20 passi e permette una raffica stimata di otto colpi. Con la sola ricarica bastano 30 passi per nove colpi. Combinando le due operazioni servono 50 passi per dieci colpi. La stima presuppone che i bonus di raffreddamento restino attivi durante la manutenzione e che tra i colpi non ci sia dissipazione.

**[Officina in sola consultazione](analysis/grafica/dossier-consultazione.png).** Se l’agente è privo di sensi o fuori mappa, puoi ancora ispezionare le armi e premere **U** per trovare quella in mano. La riga sotto il pannello spiega perché i comandi **F**, **V**, **C** e **Q** sono sospesi. Il calore continua a scendere e gli interventi già avviati, compresa una ricarica in coda, proseguono senza mostrare gesti di manutenzione. Quando l’agente torna operativo a piedi, puoi di nuovo intervenire sull’arma impugnata.

**[Colpo in carica](analysis/grafica/dossier-carica.png).** Quando un laser, un elettrolaser o un fascio sta caricando un colpo, premi **U** in **05 Officina** per leggere la carica su una barra di 15 segmenti e controllare l’energia rimasta all’agente. Il Dossier mette in pausa l’azione. Premi **Esc** per tornare in missione e completare il tiro. **F**, **V** e **C** restano sospesi finché il gioco non ha elaborato lo sparo, anche se hai già rilasciato il grilletto. Consultare la barra conserva la carica e non costa energia. Sulle armi automatiche puoi ancora avviare la manutenzione tenendo premuto il grilletto.

**Ricarica tattica.** Prima di lasciare un riparo, apri **05 Officina** in missione, seleziona l’arma contrassegnata da **USO** e premi **F**. Il caricatore o la cella si riempie dopo il normale tempo di ricarica indicato in passi di simulazione. Il caricatore maggiorato aggiunge sette passi. Il conto alla rovescia parte alla ripresa del gioco e nel frattempo l’arma resta bloccata. L’agente deve essere a piedi e aver già sparato con quell’arma. La ricarica non interrompe il raffreddamento e non risolve gli inceppamenti. La ricarica automatica resta disponibile.

**Raffreddamento anticipato.** Dal 60% di calore, se l’agente è a piedi, seleziona l’arma contrassegnata da **USO** in Officina e premi **V**. L’arma resta bloccata per 20 passi di simulazione e alla fine il calore scende al 17,5% o meno. Puoi così sfruttare una pausa nel combattimento per evitare il blocco automatico di 32 passi al 100%. Restano invariati munizioni, usura e rischio di inceppamento accumulato. Il comando non interrompe altre operazioni sull’arma.

**Raffreddamento con ricarica.** Se hai tempo al riparo, premi **C** in Officina con l’arma in uso, a piedi, dal 60% di calore e con almeno un colpo o una cella consumata. Il pannello mostra la durata complessiva prima del comando. Dopo 20 passi di raffreddamento parte la ricarica normale. Una minigun standard richiede 50 passi in tutto, 57 con il caricatore maggiorato. L’arma rimane bloccata fino alla fine di entrambe le fasi. Usura e rischio di inceppamento accumulato restano invariati.

**Ricarica in coda.** Durante il raffreddamento manuale o automatico, a piedi e con l’arma in mano, premi **Q** o fai clic sul pulsante nel disegno dell’arma per aggiungere o annullare la ricarica successiva. Il pulsante indica quanti passi aggiungi o risparmi. Se devi tornare a sparare, puoi così terminare il raffreddamento e usare subito i colpi rimasti. Il comando richiede un caricatore o una cella parzialmente consumati. Non interrompe il raffreddamento, la ricarica obbligatoria ad arma scarica o una ricarica già iniziata.

**Confronto delle armi in missione.** In Officina, accanto all’usura di ogni arma in dotazione, leggi la raffica stimata senza dissipazione. `1 COLPO` in giallo indica che il prossimo tiro provocherebbe un blocco. Per le armi già bloccate, `42 T` in rosso indica 42 passi residui, compresa la ricarica successiva se prevista. Puoi così confrontare le alternative senza scorrere tutte le schede. La selezione in Officina non cambia l’arma in mano.

**Stima della raffica.** In missione seleziona un’arma in dotazione in Officina. L’ultima riga stima quanti colpi puoi sparare prima del primo blocco se l’arma non ha tempo di dissipare calore tra un tiro e l’altro. Il conteggio include il colpo che provoca il blocco. Il pannello indica la causa e la durata totale in passi di simulazione, compresa l’eventuale ricarica successiva. Se l’arma è già bloccata mostra il tempo residuo. La cadenza effettiva e il raffreddamento possono cambiare il risultato.

**Ripresa del fuoco.** Durante un blocco, l’ultima riga dell’Officina mostra [come sarà l’arma alla ripresa](analysis/grafica/dossier-ripresa.png). Dopo il tempo residuo leggi i colpi o le celle disponibili, il calore previsto, la lunghezza della prossima raffica e la causa del blocco successivo. La stima mantiene costanti i bonus di raffreddamento durante il blocco e suppone che non ci sia dissipazione tra i colpi della raffica. Durante il raffreddamento puoi premere **Q** per confrontare la previsione con e senza ricarica.

**Revisione parziale.** In Equipaggiamento apri Officina, seleziona un’arma in dotazione e premi **S**. Il [preventivo](analysis/grafica/dossier-parziale.png) include solo l’usura oltre la soglia di inceppamento. Per riportare una minigun dal 60% al 55% spendi 100 crediti. Per il fucile di precisione di un Tiratore veterano la soglia sale al 70%. Conferma con **Invio** o annulla con le frecce. Già dal prossimo colpo l’usura può superare di nuovo la soglia. Con **R** puoi ancora azzerarla.

**Più armi con pochi crediti.** In Equipaggiamento apri Officina e premi **B** o fai clic su **RIDUCI ENTRO BUDGET**. L’officina propone di riportare alla soglia di inceppamento il maggior numero possibile di armi dell’agente. Parte dagli interventi meno costosi. A parità di prezzo preferisce l’arma evidenziata, poi segue l’ordine della lista. Nel preventivo vedi il prezzo parziale di ogni arma oltre soglia. **LIM** indica quelle incluse.

Con 110 crediti puoi scegliere fra la sola minigun da 100 e due interventi da 40 e 60. La proposta iniziale include l’Uzi e il fucile di precisione del Tiratore veterano, con 10 crediti residui. Se preferisci la minigun, premi **1**, **3** e **2** o fai clic destro sulle stesse righe. Anche con la selezione vuota resti in modalità parziale. **B** ricalcola, una freccia annulla e **Invio** paga solo se il saldo copre tutte le righe LIM. Un preventivo troppo caro resta modificabile.

![Due armi su tre alla soglia per 100 crediti, con 10 residui](analysis/grafica/dossier-budget.png)

**Preventivo personalizzato.** Apri Officina da Equipaggiamento. Ogni arma usurata mostra il prezzo della revisione. Con il **tasto destro** sulla riga o i numeri **1–6** puoi aggiungerla o toglierla dalla revisione completa senza spostare la selezione. Il clic sinistro seleziona la riga e annulla il preventivo. Puoi anche partire da **R**, **G** o **T**. Per esempio, premi **T** e poi **2** per escludere la minigun se è marcata REV. Il preventivo mostra il saldo residuo o i crediti mancanti. **Invio** conferma le righe REV e una freccia annulla tutto. Entrambi i comandi ignorano le armi assenti o integre e lasciano invariato un preventivo parziale aperto con **S**.

**Revisione prioritaria.** In Equipaggiamento apri Officina e premi **G** per includere nel preventivo solo le armi dell’agente selezionato che superano la soglia di usura per gli inceppamenti. La soglia è del 55%, oppure del 70% per il fucile di precisione di un Tiratore veterano. Un’arma esattamente alla soglia resta esclusa. Controlla le righe REV e il totale prima di premere Invio. Una freccia annulla il preventivo. Se i crediti non bastano, l’intero intervento viene annullato.

### Clinica e laboratorio

| Diagnostica posteriore | Laboratorio e ottiche |
| --- | --- |
| ![Circuiti dorsali e guasto al braccio](analysis/grafica/dossier-innesti.png) | ![Profilo dello scheletro e ramo oculare](analysis/grafica/dossier-laboratorio.png) |

Apri il criolaboratorio e seleziona **04 Innesti**. I cinque circuiti nativi alimentano otto rami. Occhi e neurale condividono il circuito cerebrale. Colonna e sangue dipendono dal torace. Ogni 16 passi il sistema verifica la richiesta energetica e conserva una riserva iniziale del 10%. ON indica la richiesta del giocatore, ATTIVO indica il funzionamento effettivo.

**Priorità energetica.** In missione apri Innesti, seleziona un circuito ON e premi **P**. Puoi assegnare la seconda priorità a un altro circuito ON con **2** o con un clic destro sul pulsante della priorità sotto la diagnostica. I numeri accanto a ON indicano l’ordine scelto per l’agente. I segni `+` e `-` indicano quali circuiti riceverebbero energia al prossimo impulso.

Se il margine sopra la riserva è insufficiente per tutti i circuiti pronti, l’agente prova ad alimentare la coppia, poi il primo circuito da solo, infine il secondo da solo. Per esempio, assegna la prima priorità al torace con batteria e la seconda al neurale con visione notturna. Nella configurazione mostrata, con 19 unità funzionano entrambi, con 11 il torace e con 9 soltanto la visione notturna. Lo sconto della batteria si applica solo quando il torace riceve energia. Appena il margine lo permette, si riattiva il gruppo completo.

![Impulso di emergenza da 19 unità per torace e neurale su 39 unità richieste](analysis/grafica/dossier-priorita.png)

Premi di nuovo **2** sul secondo circuito per rimuoverlo o **P** per invertire l’ordine. **P** sul primo circuito annulla entrambe le priorità. Spegnere un circuito con Spazio cancella la sua priorità e, se era il primo, anche la seconda. L’isolamento continua a limitare l’alimentazione a un solo circuito. Ogni agente ricomincia senza priorità nella missione successiva.

**Riserva regolabile.** In missione premi **B** in Innesti per passare dal 10% al 25%, poi al 50% e di nuovo al 10%. La scelta vale per il singolo agente e si azzera a fine missione. Alza la soglia per conservare energia per le armi. Anche il circuito prioritario rispetta la soglia. Con capacità 1.000, energia 270 e riserva al 25%, restano 20 unità per gli innesti. Il margine cambia subito, il consumo dal prossimo impulso. La riserva limita solo gli innesti.

**Come leggere il minimo.** In missione, sotto l’energia, **MIN** indica quante unità intere gli innesti devono lasciare disponibili. Il gioco arrotonda la riserva per eccesso. Con una capacità di 1.536, il 10% protegge 154 unità. A 161 il circuito toracico di livello 1, che ne richiede 8, resta in attesa. A 162 può attivarsi e lasciarne esattamente 154. Il limite vale anche per priorità, isolamento e impulso singolo. Se un altro dispositivo porta l’energia sotto questo minimo, la riserva diventa arancione e gli innesti restano in attesa.

![Torace in attesa con 161 unità di energia, 154 riservate e 7 disponibili per un impulso da 8](analysis/grafica/dossier-riserva.png)

**Segui un agente sul campo.** In missione apri Innesti o Moduli e premi **M** oppure fai clic sinistro sull’energia in alto a destra. Chiudi il Dossier per seguire il prossimo impulso dell’agente anche mentre ne controlli un altro. Il monitor compare sotto gli avvisi delle medaglie e i tempi delle armi. Premi ancora **M** sullo stesso agente per nasconderlo o su un altro per trasferirlo. Ogni missione inizia con il monitor spento.

![Tempo al prossimo impulso, consumo previsto ed energia residua sotto il tempo dell’arma](analysis/grafica/dossier-monitor.png)

Nell’esempio **19/39** indica che l’agente può spendere 19 delle 39 unità richieste. **DOPO 100** è il saldo previsto. Le cinque sigle indicano gambe, braccia, torace, neurale e pelle. Un `+` prevede alimentazione, un `-` indica una richiesta che resterà in attesa. Una sigla senza segno indica un circuito spento o assente. **SOSPESO** indica la sospensione e **SINGOLO** un impulso in coda. Sparare prima del prossimo controllo può cambiare la previsione.

**Gestisci gli innesti di un compagno senza pausa.** Prendi il controllo dell’esploratore e premi **Maiusc + F1** per fissare il suo monitor. Passa a un altro agente per coprirlo. **Maiusc + F2** ora sospende o riattiva i circuiti dell’esploratore dal prossimo impulso. Quando leggi **SOSPESO**, premi **Maiusc + F3** per prenotare un solo impulso. Ripeti il comando prima della fine del conto alla rovescia per annullarlo. Se riattivi il funzionamento continuo, la prenotazione viene annullata.

Controlla il numero sul monitor. **Maiusc + F2** e **Maiusc + F3** agiscono solo sull’agente indicato. A monitor nascosto non hanno effetto. **Maiusc + F1** sullo stesso agente nasconde il monitor, su un altro lo trasferisce. Spostare o nascondere il monitor conserva gli ordini di ciascuno. I comandi delle armi continuano a seguire l’agente che controlli.

Le quattro immagini della [prova a Londra](analysis/grafica/dossier-notifica.mp4) mostrano il funzionamento normale, la sospensione, l’impulso prenotato e il ritorno in sospensione. Con 119 unità di energia e 100 di riserva, batteria toracica e circuito neurale si dividono le 19 disponibili. L’energia scende solo al momento dell’impulso. Se la riserva impedisce l’attivazione, la prenotazione scade.

![Monitor degli innesti in funzione, sospeso, con impulso prenotato e di nuovo sospeso con 100 unità residue](analysis/grafica/dossier-impulso.png)

**Alimentazione con il mouse.** In missione seleziona con un clic sinistro una zona in Innesti o un ramo in Moduli, poi usa i pulsanti sotto il pannello diagnostico. **P** assegna la priorità, **I** isola il circuito, **B** cambia la riserva e **S** sospende o riattiva l’alimentazione. **U** diventa disponibile durante la sospensione. I pulsanti evidenziati indicano le impostazioni attive. I pulsanti rimangono utilizzabili anche quando compare un avviso di salvataggio.

**Commutazione diretta.** In missione fai clic destro su una riga di Innesti o Moduli per selezionarla e commutare il circuito, come con **Spazio**. I rami che condividono il circuito cambiano insieme. Per esempio, spegnere Occhi toglie corrente anche al ramo neurale. Lo spegnimento è immediato e annulla priorità e isolamento della zona. La riaccensione richiede corrente al prossimo impulso utile. Il clic destro sulla figura anatomica seleziona soltanto la zona. Nel criolaboratorio il clic destro sulla riga continua ad aprire il confronto delle cure.

**Sospensione dei circuiti.** In missione apri Innesti e premi **S** per sospendere tutti i circuiti opzionali dell’agente selezionato al prossimo impulso. Puoi così risparmiare energia durante uno spostamento, rinunciando temporaneamente anche ai moduli oculari e ai bonus di movimento. Le richieste ON restano memorizzate. Puoi modificare la riserva, la priorità e l’isolamento durante la pausa. Premi di nuovo **S** per riprendere al prossimo impulso con le impostazioni correnti, nei limiti dell’energia disponibile e dello stato dei circuiti. La sospensione termina a fine missione.

**Anteprima della riattivazione.** Durante la sospensione, nell’elenco delle zone di Innesti la riga **SE RIATTIVI** mostra cosa accadrebbe premendo **S** ora. Leggi il consumo previsto rispetto alla richiesta al prossimo impulso, l’energia residua e se la zona selezionata riceverebbe corrente. Puoi provare riserve e priorità diverse prima di riattivare i circuiti. La stima usa l’energia attuale e tiene conto di guasti e recuperi in scadenza entro l’impulso. Consultarla non consuma energia.

![Circuiti sospesi con anteprima della riattivazione](analysis/grafica/dossier-sospensione.png)

**Impulso singolo.** Durante la sospensione premi **U** in Innesti per autorizzare solo il prossimo impulso. Ripeti **U** per annullarlo o premi **S** per tornare all’alimentazione continua. Per una breve occhiata al buio, isola il circuito neurale con visione notturna e prenota un impulso. I circuiti disponibili ricevono corrente per un massimo di 16 passi di simulazione. Restano valide le regole su riserva, priorità, isolamento e guasti. Se nessun circuito può essere alimentato, la richiesta scade senza addebiti né nuovi tentativi automatici.

**Isolamento temporaneo.** In missione seleziona un circuito ON in Innesti e premi **I**. Dal prossimo impulso solo quella zona e i moduli collegati potranno consumare energia. Per esempio, durante una ricognizione puoi tenere la visione notturna senza alimentare le gambe. Se il circuito è guasto o il margine è insufficiente, tutti i circuiti opzionali restano spenti. Premi **I** su un’altra zona ON per trasferire l’isolamento o sulla stessa per tornare al gruppo. Anche spegnere la zona isolata con Spazio annulla l’isolamento. Le richieste ON e la priorità restano memorizzate durante l’isolamento. Ogni agente inizia la missione in modalità gruppo.

**Anteprima energetica.** In missione apri Innesti e prova diverse combinazioni a gioco sospeso. **IMPULSO TRA** indica quanti passi mancano al prossimo controllo. Accanto a ON, `+` indica che il circuito dovrebbe ricevere energia a quel controllo, `-` che resterà spento. Se mancano 5 passi, la previsione include un circuito che termina il recupero fra 5 passi ed esclude quello che ne richiede 6. Dopo il conto alla rovescia leggi il consumo previsto e la richiesta totale, incluso lo sconto della batteria. Con 109 unità di energia e 100 di riserva, `9 / 44` indica che funzionerebbe solo il circuito prioritario e resterebbero 100 unità. L’anteprima non consuma energia. Le condizioni possono cambiare prima del prossimo impulso.

**Confronto tra moduli.** Nel laboratorio usa + o − per confrontare il consumo dell’intero circuito ogni 16 passi. Con torace di livello 1 e Cuore, selezionando Nanoriparazione vedrai `12 > 17` perché i due moduli condividono il circuito toracico. Se serve un potenziamento, l’anteprima presume il livello minimo richiesto. Il prezzo riguarda il solo modulo. Consultare l’anteprima non consuma crediti o componenti.

**Pianificare la ricerca.** Seleziona un progetto incompleto per vedere il primo prerequisito mancante, il costo totale degli stadi ancora da sviluppare fino al progetto scelto e quanti componenti mancano. Se hai già sviluppato Termografia, per ottenere Ingranditore servono ancora Notturna (3) e il progetto finale (5). Con cinque componenti in deposito ne mancano tre. Nel criolaboratorio seleziona ogni stadio separatamente e premi E, poi Invio. Per i prototipi esclusivi di un’altra fazione compare la restrizione al posto del costo di ricerca.

**Stress dei circuiti.** In missione ogni segmento sotto il livello di un innesto vale un punto di stress. La barra diventa ambra al 50% e arancione al 75%. Seleziona una zona per leggere il valore esatto. Ai livelli da 1 a 4 la soglia è rispettivamente di 12, 15, 18 e 21 punti. Quando la raggiungi, il circuito si guasta temporaneamente, aumenta l’usura e lo stress si azzera. Con 15/18 sul circuito neurale, altri tre punti disattiverebbero le ottiche alimentate. A fine missione lo stress si azzera e l’usura rimane.

Per il primo intervento completa la ricerca nativa del torace. Seleziona il livello con + o − e premi due volte Invio. Dopo una vittoria, apri il laboratorio con L. Scegli Torace e Cuore, premi E e conferma con Invio. Installa il modulo con due pressioni di Invio. Quando è alimentato, il cuore ripristina un punto salute ogni 32 passi fino al 60% del massimo.

Ogni vittoria assegna un componente alla squadra. Ogni agente schierato può ottenerne fino a quattro in più con eliminazioni valide o persuadendo membri di fazioni provenienti da altri gruppi. Contano agenti, zeloti, alti sacerdoti e punk. I civili non forniscono componenti. La pagina **Carriera** mostra la quota prevista per ciascun agente. Per esempio, se persuadi tre bersagli validi senza sparare e gli altri agenti non contribuiscono, alla vittoria ottieni quattro componenti.

I progetti appartengono alla campagna. Gli stadi di ciascun ramo costano 1, 3 e 5 componenti e richiedono lo stadio precedente. Per installare il primo progetto serve un innesto di livello 1, per i successivi almeno il livello 2. L’installazione costa anche crediti. La posizione 0 rimuove il modulo senza rimborso. L’installazione o la rimozione richiedono almeno 32 passi di recupero.

| Ramo | Primo progetto | Secondo progetto | Prototipo |
| --- | --- | --- | --- |
| Gambe | Ammortizzatori, gravità del trauma dimezzata | Scatto, +12% al passo sopra metà energia | Passo felpato, nessuna traccia visiva |
| Braccia | Stabilizzatori, recupero dal rinculo più rapido | Servomotori, +8% ai danni delle automatiche contro le persone | — |
| Torace | Cuore, recupero di 1 PV ogni 32 passi sotto il 60% di salute | Batteria, −20% al costo degli altri circuiti | Reattore EuroCorp, raffreddamento più rapido delle armi |
| Neurale | Coprocessore, −10% al costo della persuasione | Riflessi, −25% alla durata dei guasti da stress | — |
| Pelle | Piastre reattive, −18% ai danni RAP | Isolante, −10% ai danni da fasci | Mimetismo della Chiesa, riflessi attenuati sulla tuta |
| Occhi | Termografia delle sagome visibili | Visione notturna | Ingranditore centrale 2× |
| Colonna | Interfaccia, stress neurale dimezzato | Coordinazione, +5% al passo con le gambe alimentate | — |
| Sangue | Nanoriparazione, −1% di usura ogni 64 passi sui circuiti recuperabili | Filtro ionico, durata delle interferenze dimezzata | — |

**Visore sul campo.** In missione premi **Maiusc + F10** per alternare il modulo Occhi dell’agente che controlli e la vista normale senza aprire il Dossier. Per esempio, con la lente 2× puoi controllare i fianchi e poi tornare sul bersaglio. Il monitor degli innesti può restare su un compagno. Serve un modulo Occhi installato. Tieni premuto il tasto e la visuale cambia una sola volta. F10 da solo cambia il colore degli impermeabili e Ctrl + F10 mostra o nasconde il pannello di gioco.

**Preparare un compagno.** In Innesti o Moduli seleziona l’agente e premi **O** oppure fai clic sul pulsante accanto al nome. **VISTA BASE** nasconde il filtro termico, la visione notturna o la lente 2×. Premi di nuovo O per ripristinare il visore. **IN ATTESA** indica che hai scelto il visore ma il circuito neurale non è alimentato. **VISORE ON** indica che è pronto. La visuale segue l’agente controllato. Ogni agente ricorda la propria scelta fino alla fine della missione. Il comando lascia invariati i consumi e gli altri effetti neurali.

![Tre stati del visore con il pulsante accanto al nome dell’agente](analysis/grafica/dossier-visore.png)

| Termografia | Visione notturna | Lente centrale |
| --- | --- | --- |
| ![Sagome evidenziate](analysis/grafica/dossier-ir.png) | ![Ombre amplificate](analysis/grafica/dossier-night.png) | ![Dettaglio ingrandito al centro](analysis/grafica/dossier-scope.png) |

I visori seguono l’agente controllato. Le catture usano modalità di prova forzate. La termografia evidenzia le sagome visibili. Rileva anche mercenari, poliziotti, zeloti e alti sacerdoti quando il gioco usa i loro sprite originali. Se un edificio copre una persona, il visore evidenzia solo la parte rimasta in vista e lascia intatta l’interfaccia. Per ingrandire il centro della scena con la lente 2× installa il terzo progetto del ramo Occhi su un innesto neurale di livello 2 o 3. Al suo interno ogni pixel della scena occupa un blocco di 2 × 2 pixel prima del retino VGA. Le quattro tacche sono allineate al centro della visuale. Gli elementi dell’interfaccia mantengono posizione e dimensioni anche quando attraversano la lente. Il mimetismo attenua i riflessi della tuta e il passo felpato elimina le tracce grafiche. Entrambi lasciano invariata la percezione dei nemici.

**Traumi della squadra.** In Innesti premi **G** per scorrere le zone ferite dal grado 3 al grado 1, anche in missione. A parità di grado contano prima il numero dell’agente e poi l’ordine delle zone sullo schermo. Dal pannello Moduli o da una zona sana parti dal trauma più grave. Da una zona ferita passi al trauma successivo e dopo l’ultimo riparti dal primo. Il comando annulla il preventivo aperto senza spendere crediti.

**Triage della squadra.** Nel criolaboratorio apri **Innesti** o **Moduli** e premi **D**. Puoi anche fare clic su **Triage** accanto al nome quando non hai un preventivo aperto. Le cinque colonne mostrano il grado del trauma in ciascuna zona. **FISIO** indica le sedute necessarie per completare la convalescenza. Il costo di ogni agente comprende tutte le zone a 600 crediti per grado e 900 per seduta. La fisioterapia si conta una volta sola per agente. La stima esclude riparazioni e impianti. Nell’esempio servono 9.300 crediti per tutte le cure e ne mancano 4.800.

Premi **1–4** o fai clic su un nome per aprire il piano della zona più colpita. A parità di grado prevale la prima zona da sinistra. Per trattare un trauma diverso fai clic sul suo grado. Se resta solo la convalescenza, scegli il nome per aprire la fisioterapia dal torace. I posti vuoti e gli agenti sani restano inattivi.

Con **D** torni al piano conservando quantità, limite, previsione e cronologia. Scegliendo un altro paziente o un’altra zona tramite nome, numero o grado del trauma apri un piano vuoto. Il triage annulla le richieste di conferma degli interventi singoli e blocca **Invio**. Per pagare devi prima uscire dalla tabella e confermare la cura.

![Triage di quattro agenti con traumi in più zone, sola convalescenza e un agente in salute](analysis/grafica/dossier-triage.png)

**A chi conviene dare la precedenza?** Nella tabella dei traumi del triage premi **5** per il passo o **6** per il danno contro le persone. I pulsanti indicano agente, guadagno immediato in punti percentuali e costo. La clinica confronta tutti i posti occupati rispettando i crediti disponibili e il limite dell’eventuale piano aperto. Sceglie il miglior recupero per un singolo agente. A parità di risultato preferisce la spesa minore, poi più gradi di cura locale e infine il numero di posto più basso. Per il passo considera gambe e fisioterapia, compresa la penalità ridotta degli Infiltratori veterani. Per il danno valuta i traumi alle braccia.

Con un limite di 1.500 crediti, l’agente 01 può recuperare otto punti di passo per 1.500 crediti. L’agente 02 può recuperare quattro punti di danno per 1.200. Fai clic su una proposta o premi il suo tasto per aprire un piano modificabile. Se cambi paziente o zona tramite una proposta, il nuovo piano conserva il limite e inizia una cronologia propria. **8** annulla le quantità suggerite. Solo **Invio** nel piano autorizza il pagamento. Lì **5** e **6** regolano il limite. Se stai confrontando le vittorie, premi prima **7** per rivedere le proposte.

![Due proposte di cura per gli agenti 01 e 02 con un limite di 1.500 crediti](analysis/grafica/dossier-triage-priorita.png)

**Scegli chi curare.** Nel triage premi **8** o fai clic su **Confronta**. Il primo agente può recuperare otto punti di passo con 1.500 crediti. Se nella prossima missione è l’agente 03 a dover tenere il passo, con una seduta di fisioterapia gli restituisci sei punti per 900 crediti. Scegliendo il terzo agente ti restano 600 crediti in più. Ogni proposta è un piano separato con lo stesso limite di spesa.

Fai clic su una proposta oppure usa **Sinistra** per il passo o **Destra** per il danno, poi **1–4** per scegliere l’agente. Le barre hanno una scala di 18 punti percentuali per il passo e sei per il danno. **GRADI** indica quanti gradi di trauma curi alle gambe o alle braccia. **FISIO** conta le sedute. Con **MAX**, **5** e **6** scelgono il recupero maggiore nella rispettiva colonna. Con **8** torni ai traumi, con **D** riprendi la bozza invariata. Conferma con **Invio** solo dopo aver controllato il piano individuale.

![L’agente 03 può recuperare sei punti di passo per 900 crediti, accanto alle proposte per 01 e 02](analysis/grafica/dossier-triage-confronto.png)

**Quanti crediti vuoi tenere per la missione?** Nel confronto dell’esempio precedente premi **−** due volte per passare da 1.500 a 1.200 e poi a 900 crediti. La clinica salta gli importi intermedi che lascerebbero invariate tutte le proposte. L’agente 01 ora recupera sei punti di passo con una seduta di fisioterapia, contro gli otto del trattamento combinato. L’agente 02 può recuperare due punti di danno per 600. Con 4.500 crediti disponibili, **RISERVA 3600 CR** indica il saldo minimo dopo una delle cure proposte. Se scegli 02 te ne restano 3.900.

Con **+** rialzi il limite, con **B** ripristini quello iniziale. I tre pulsanti funzionano anche con il mouse. Puoi provare diversi importi anche senza una bozza. Il confronto rispetta sia i fondi disponibili sia il limite del piano aperto. Scegliendo una proposta trasferisci il limite mostrato al piano. Se esci dal confronto senza scegliere, il limite di prova si azzera. Sulla stessa bozza, **8** annulla insieme il nuovo limite e le quantità. Su una nuova bozza, annullando azzeri le quantità e conservi il limite. Consultare la tabella non comporta spese.

![Con un limite di 900 crediti ne restano almeno 3.600 in riserva. Per il secondo agente ne bastano 600](analysis/grafica/dossier-triage-riserva.png)

**Chi può tornare al passo normale?** Nel triage premi **8** e leggi **PENALITÀ** da sinistra a destra. Il primo valore indica la penalità di oggi, il secondo quella che resterebbe dopo la cura. La parte ciano della barra mostra i punti recuperabili, quella arancione la perdita residua. Il calcolo considera i traumi e la convalescenza, compresa la penalità ridotta degli Infiltratori veterani. I bonus di armi e innesti si applicano separatamente.

Con un limite di 900 crediti, sia il primo sia il terzo agente recupererebbero sei punti di passo. Il primo resterebbe più lento del 12%. Il terzo tornerebbe a camminare senza penalità. Per aiutare il 03 a tenere il passo, premi **Sinistra** e poi **3** e controlla il piano prima di pagare.

Abbassa il limite a 600 crediti. **MINIMO 900 CR** indica il prezzo della prima cura utile per il passo del 03. Con **+** puoi tornare a 900 se lo consentono i fondi e il piano iniziale. **NESSUNA PENALITA** significa che in quella colonna l’agente non subisce penalità. Nessuna delle due caselle apre un piano. Se appare **PIANO CAMBIATO**, la bozza non corrisponde più al paziente o alla diagnosi. Torna indietro con **D** e verifica il paziente prima di preparare un altro piano.

![Con 600 crediti il primo agente può ridurre la penalità al passo dal 18% al 16%. Per la fisioterapia del terzo servono almeno 900 crediti](analysis/grafica/dossier-triage-soglia.png)

**Ripristinare il passo o il danno di un agente.** Nel triage premi **8**, poi **9** o fai clic su **OBIETTIVO MAX** per passare a **ZERO**. Con lo stesso limite di 1.500 crediti, **5** propone ora l’agente 03. Bastano 900 crediti per eliminare la penalità al passo. Per il primo agente ne servono 3.600. **MANCANO 2100 CR** indica quanto manca rispetto al limite, anche se la squadra ha più fondi. Per ripristinare il danno contro le persone dell’agente 02 servirebbero 1.800 crediti, quindi **6** resta inattivo.

**ZERO** mantiene solo le offerte che annullano la penalità scelta. Per il passo possono servire sia cure alle gambe sia fisioterapia. Per il danno basta curare le braccia. **5** e **6** propongono la cura meno costosa. A parità di prezzo prevale il recupero maggiore, poi il maggior numero di gradi curati localmente, infine l’ordine in squadra. Puoi sempre scegliere un altro agente idoneo. **−** e **+** scorrono i prezzi delle cure complete. Premi di nuovo **9** per confrontare anche i recuperi parziali mantenendo limite e colonna. Riaprendo il confronto riparti da **MAX**. Nel piano individuale **9** continua a ripetere una modifica annullata.

![Con un limite di 1.500 crediti solo l’agente 03 può azzerare una penalità. Al primo mancano 2.100 crediti e al secondo 300](analysis/grafica/dossier-triage-zero.png)

**Conviene aspettare la prossima vittoria?** Nel confronto aperto con **8**, premi **V** o fai clic su **Attesa**. A sinistra trovi il costo per eliminare la penalità al passo, a destra quella al danno. Leggi ogni gruppo da sinistra a destra. **OGGI** indica il costo attuale, **VITTORIA** la spesa dopo una vittoria normale, **SUPPORTO** quella dopo una vittoria con un veterano di Supporto schierato e sopravvissuto. Le barre mostrano la frazione della spesa di oggi ancora da pagare. Il prezzo in bianco rientra nel budget, quello arancione lo supera. **0 CR** in ciano indica che basterebbe il recupero naturale.

Con un limite di 1.500 crediti, la cura per il passo dell’agente 01 scende da 3.600 a 2.100 dopo una vittoria normale. Con il veterano ne basterebbero 600. All’agente 02 basterebbero 1.200 crediti dopo una vittoria normale per recuperare tutto il danno. L’agente 03 tornerebbe al passo normale senza spese. Ogni stima è indipendente e presuppone fondi invariati, nessuna cura prima della partenza, nessuna nuova ferita e salute sufficiente per recuperare. Sono escluse le lesioni che non incidono sulla voce scelta. La previsione non verifica lo schieramento del veterano.

Premi di nuovo **V** per ritrovare colonna, obiettivo e limite di spesa. Durante la consultazione non puoi acquistare cure o modificare il piano. Con **7** puoi vedere la spesa di tutta la squadra per tutte le zone del corpo.

![Dopo una vittoria la cura alle braccia del secondo agente rientra nel budget e il terzo recupera il passo senza spese](analysis/grafica/dossier-triage-attesa.png)

**Il budget basta per recuperare la stessa capacità in tutta la squadra?** In **Attesa** leggi una colonna dall’alto in basso. **SQUADRA CR** somma le cure per eliminare quella penalità per tutti gli agenti inclusi. **SALDO BUDGET** sottrae il totale ai crediti disponibili per le cure, tenendo conto dei limiti del piano e del confronto. Il ciano indica quanto avanzerebbe, l’arancione quanto mancherebbe. La previsione non spende crediti.

Dopo una vittoria normale, con un limite di 1.500 crediti ne mancherebbero 600 per restituire il passo normale a tutti. Ripristinando invece il danno contro persone ne avanzerebbero 300. Per provare un limite più stretto, torna con **V**, seleziona **MAX** con **9** se necessario, scendi a 600 con **−** e premi ancora **V**. Sotto **SUPPORTO** entrambi i saldi indicano **+0**. Ciascun obiettivo consumerebbe tutti i 600 crediti.

**Puoi permetterti entrambi gli obiettivi?** Leggi **PASSO + DANNO** in fondo ad **Attesa**. Per ogni scenario trovi il costo complessivo in oro seguito dal saldo con segno. Le cure alle gambe, la fisioterapia e le cure alle braccia attingono allo stesso budget. Ogni seduta conta una volta sola. Con il veterano di Supporto, **1200 −600** indica che per recuperare entrambe le capacità mancherebbero ancora 600 crediti. Le altre lesioni restano fuori dal calcolo.

![Con 600 crediti e il veterano ciascun obiettivo è raggiungibile da solo. Per entrambi mancano 600 crediti](analysis/grafica/dossier-triage-saldo.png)

**Pianifica le cure per un gruppo.** In **Attesa** premi **1–4** sulla fila numerica o sul tastierino, oppure fai clic su un nome. Ogni pressione o clic alterna **INCLUSO** ed **ESCLUSO** per quell’agente. Restano visibili tutti i prezzi individuali. Solo gli agenti inclusi contribuiscono ai totali separati e congiunti. Premi **0** o fai clic su **Tutti** per includere di nuovo l’intera squadra. I posti vacanti vengono ignorati.

Per esempio, con 1.500 crediti premi **1** e **4** per valutare insieme il 02 e il 03. **2 SU 4** indica che il preventivo comprende due agenti su quattro. Ripristinare il passo di entrambi oggi costerebbe 900 crediti e ne lascerebbe 600. Per azzerare la penalità al danno servirebbero 1.800 crediti oggi oppure 1.200 dopo una vittoria normale. La cura congiunta costerebbe 2.700 crediti oggi, 1.200 dopo una vittoria normale o 600 con il veterano di Supporto.

Premi **V** per regolare il limite fra le proposte e ancora **V** per ritrovare lo stesso gruppo. Il filtro riguarda solo la previsione. Conserva le offerte di cura, la bozza aperta e le assegnazioni di missione. Uscendo dal confronto si torna alla squadra completa.

![Previsione per il 02 e il 03. Per il passo avanzano 600 crediti oggi, per il danno ne mancano 300](analysis/grafica/dossier-triage-gruppo.png)

**Mantieni le esclusioni quando il gruppo costa troppo.** In **Attesa** scegli gli agenti, l’obiettivo e lo scenario da confrontare. **G** considera solo gli agenti contrassegnati come **INCLUSO**. Premi **G** o fai clic su **RIDUCI** per tenere il maggior numero di agenti entro il limite. A parità di numero la clinica preferisce il costo minore, poi i numeri di agente più bassi. **M** continua a cercare fra tutti i membri della squadra.

Nell’esempio sopra, curare oggi entrambe le penalità per il 02 e il 03 costerebbe 2.700 crediti. Con un limite di 1.500, **G RIDUCI A 1/2** mantiene il 03 per 900 crediti e ne lascia 600. Il 04 resta escluso anche se non richiede cure.

**GRUPPO OK** indica che il gruppo rientra nel limite. **FUORI BUDGET** significa che il limite è insufficiente per ciascuno degli agenti scelti. **GRUPPO VUOTO** indica che hai escluso tutti. In questi tre casi **G** lascia invariata la selezione. Il comando interviene solo sulla previsione. Puoi sempre modificare il gruppo con **1–4** o ripristinare tutti con **0**.

![Dopo G resta solo il 03 per 900 crediti. Il pulsante M propone ancora due agenti sull’intera squadra](analysis/grafica/dossier-triage-ridotto.png)

**Rivaluta un gruppo in un altro scenario.** In **Attesa** premi **Z** o fai clic su **ANNULLA** per tornare alla selezione precedente. Con **Y** o **RIPETI** ripristini quella successiva. I numeri sui pulsanti indicano quanti passi hai a disposizione in ciascuna direzione. La clinica ricorda le ultime 16 modifiche apportate con **1–4**, un clic sui nomi, **0**, **G** o **M**. Un comando che lascia invariato il gruppo non consuma un passo.

Dopo aver tenuto solo il 03 con **G**, scegli **VITTORIA** e premi **Z**. La previsione riporta il 02 accanto al 03 e mantiene selezionata **VITTORIA**. Le cure per entrambi costerebbero 1.200 crediti e ne avanzerebbero 300 sul limite di 1.500. Con **Y** puoi confrontare di nuovo il solo 03.

La clinica ricalcola il preventivo con l’obiettivo, lo scenario e il limite attuali. Puoi tornare alle proposte con **V**, cambiare il limite e riaprire la previsione senza perdere i passi. Se dopo un annullamento scegli un gruppo diverso, cancelli i passi ripetibili. La cronologia del gruppo si azzera quando esci dal confronto. La bozza delle cure, la sua cronologia e i crediti restano invariati.

![Annulla ripristina il 02 e il 03 nello scenario Vittoria, con 300 crediti residui, due passi annullabili e uno ripetibile](analysis/grafica/dossier-triage-annulla.png)

**Quanti agenti possono recuperare entrambe le capacità prima di partire?** In **Attesa**, con **OGGI** selezionato nella riga **PASSO + DANNO**, premi **M** o fai clic su **MAX OGGI**. Il pulsante indica quanti agenti al massimo potrebbero avere passo e danno contro persone senza penalità con il budget di oggi. Il calcolo considera tutta la squadra, anche chi avevi escluso. Chi ha già raggiunto entrambi gli obiettivi conta a costo zero. A parità di numero la clinica sceglie il gruppo meno costoso e, in caso di ulteriore parità, preferisce i numeri di agente più bassi.

Con 1.500 crediti, **2 SU 4** seleziona il 03 e il 04. Il 04 ha già raggiunto entrambi gli obiettivi. Una seduta di fisioterapia da 900 crediti restituirebbe il passo normale al 03 e lascerebbe 600 crediti. Con il limite a 600 rientra solo il 04. Il pulsante si illumina quando il gruppo coincide con la proposta. Dopo aver modificato il limite, premi ancora **M** per applicare la nuova proposta. Usa **1–4** per ritoccare il gruppo o **0** per includere tutti. La previsione non spende crediti e non assegna agenti alla missione.

![Max oggi include il 03 e il 04. Le cure congiunte oggi costano 900 crediti e ne lasciano 600](analysis/grafica/dossier-triage-massimo.png)

**Aspettando, ci sarebbe posto per un terzo agente?** In **Attesa** usa **← / →** o fai clic su uno scenario nella riga **PASSO + DANNO**. Il bordo si sposta e il pulsante **M** anticipa quanti agenti rientrerebbero nel limite. Il gruppo attuale rimane selezionato, così puoi leggerne il costo nelle tre colonne prima di decidere. Premi **M** o fai clic sul pulsante per applicare la proposta. Con **V** puoi tornare alle offerte e riaprire la previsione conservando scenario e gruppo. Quando esci dal confronto, la clinica ripristina **OGGI** e include di nuovo tutti.

Con gli stessi 1.500 crediti, **VITTORIA** aggiunge il 02 al gruppo. Il 03 recupererebbe naturalmente e al 02 servirebbero 1.200 crediti per le braccia. Con **SUPPORTO** rientra anche il 01. Al 01 e al 02 basterebbero 600 crediti ciascuno, lasciandone 300 per altre spese. Entrambe le stime presuppongono una vittoria senza nuove ferite. Per il Supporto occorre anche che il veterano schierato sopravviva.

![Dopo una vittoria normale il gruppo comprende il 02, il 03 e il 04. Le cure costano 1.200 crediti](analysis/grafica/dossier-triage-vittoria-max.png)

![Con il veterano di Supporto rientrano tutti e quattro gli agenti e restano 300 crediti](analysis/grafica/dossier-triage-supporto-max.png)

**Se per la prossima missione conta soprattutto la velocità?** In **Attesa**, partendo da **PASSO + DANNO**, premi **↑** per il passo o **↓** per il danno contro persone. I due tasti scorrono i tre obiettivi. Usa **← / →** per cambiare scenario. Un clic su uno dei nove totali o sul suo saldo sceglie insieme obiettivo e scenario. La cornice indica quale spesa considera la clinica. Il pulsante **M** anticipa quanti agenti possono raggiungere l’obiettivo. Premi **M** o fai clic sul pulsante per includerli.

Con 1.500 crediti, **M PASSO OGGI 3/4** seleziona il 02, il 03 e il 04. Il 02 può muoversi a velocità piena anche con le braccia ferite. Solo il 03 ha bisogno di cure per il passo. Il totale incorniciato è di 900 crediti e ne restano 600. Il preventivo congiunto mostra ancora 2.700 crediti perché comprende anche le braccia del 02.

![Passo di oggi per il 02, il 03 e il 04. Il totale evidenziato lascia 600 crediti, mentre la cura congiunta supera il limite](analysis/grafica/dossier-triage-passo-max.png)

Per **DANNO** prova **VITTORIA**. Dopo una vittoria normale senza nuove ferite, tutti e quattro potrebbero infliggere danno pieno alle persone. Curare il 02 costerebbe 1.200 crediti e ne resterebbero 300. Il 01 potrebbe ancora muoversi più lentamente. Torna a **PASSO + DANNO** per includere entrambe le penalità nel calcolo. Con **V** puoi cambiare il limite e ritrovare obiettivo, scenario e gruppo. Uscendo dal confronto si riparte dall’obiettivo congiunto. La previsione non acquista cure.

![Dopo una vittoria tutti e quattro potrebbero recuperare il danno pieno con 300 crediti residui. Il passo ha un costo separato](analysis/grafica/dossier-triage-danno-max.png)

**Quanto risparmia la squadra dopo una vittoria?** Nel triage premi **7** o fai clic su **Previsione squadra**. Leggi ogni riga da sinistra a destra per confrontare le cure complete oggi, dopo una vittoria normale e dopo una vittoria con un veterano di Supporto schierato e sopravvissuto. **GRADI** somma i gradi di trauma residui nelle cinque zone. Ogni zona guarisce separatamente. **FISIO** conta le sedute residue. La barra indica quale frazione della spesa di oggi resterebbe da pagare per quell’agente.

Con 4.500 crediti alla squadra dell’esempio ne mancano 4.800 per curare tutti oggi. Dopo una vittoria normale le cure costerebbero 5.100 crediti e ne mancherebbero 600. Con il veterano costerebbero 1.800 crediti e ne resterebbero 2.700. Le previsioni suppongono di rinviare tutte le cure, evitare nuove ferite e mantenere invariati i fondi. La colonna del Supporto è sempre ipotetica e non controlla chi partirà in missione. Un nuovo colpo può impedire il recupero della zona colpita e la salute bassa può prolungare la convalescenza.

Premi ancora **7** per tornare alle singole zone. I nomi e i tasti **1–4** aprono sempre il piano di oggi per il trauma più grave. Un clic sulle cifre lascia inattive le zone coperte dalla tabella. **D** riporta alla bozza con la sua previsione individuale, se era aperta.

![Tre colonne confrontano il costo delle cure oggi con i due possibili saldi dopo la vittoria](analysis/grafica/dossier-triage-vittoria.png)

**Gravità e conseguenze.** Nella lista di Innesti, una croce e da una a tre tacche sotto il nome della zona indicano il grado del trauma, anche senza un impianto. Seleziona le gambe per leggere la penalità al passo o le braccia per quella ai danni contro persone. Ogni tacca vale due punti percentuali. La penalità locale è separata dai bonus dei circuiti e dalla convalescenza. I traumi a torace, neurale e pelle hanno solo valore diagnostico.

**Confronto delle cure.** Nel criolaboratorio apri Innesti e premi **Q** per confrontare un grado di terapia locale (**T**), una seduta di fisioterapia (**F**) e la cura completa della zona selezionata e della convalescenza (**H**). Ogni riga indica il costo, i punti percentuali recuperati sul passo e sui danni e i crediti residui o mancanti. Con un trauma di grado 3 alle gambe e due vittorie di convalescenza, un agente senza specializzazioni può recuperare 2 punti per 600 crediti, 6 per 900 o tutti e 18 per 3.600. Aprire il confronto annulla il preventivo in corso. **Invio** è disabilitato durante il confronto. Scegli una cura per aprire il preventivo o premi di nuovo **Q** per tornare indietro.

**Comandi con il mouse.** Fai clic destro su una zona nell’elenco Innesti o su un ramo in Moduli per confrontare le cure di quella parte del corpo. Un clic sinistro su una riga evidenziata apre il preventivo. Se la cura è superflua o mancano i crediti, il confronto resta aperto. Solo **Invio** sul preventivo autorizza il pagamento.

![Confronto delle cure per un agente con trauma alle gambe](analysis/grafica/dossier-confronto-cure.png)

**Piano di cura personalizzato.** Nel criolaboratorio scegli una zona in Innesti o un ramo in Moduli. Premi **P** oppure fai clic su **Piano cure** nel confronto. Il preventivo parte vuoto. Con **1** scegli quanti gradi di trauma locale trattare e con **2** quante sedute di fisioterapia fare. Superato il massimo, ciascun tasto riparte da zero. Puoi anche fare clic sui pulsanti **−** e **+** di ogni riga.

Con 2.400 crediti puoi curare due gradi di trauma alle gambe e fare una seduta per 2.100. Un agente ordinario recupera 10 punti percentuali di velocità e restano 300 crediti. **Invio** paga entrambe le voci in una sola operazione. Se il piano è vuoto o mancano i fondi, puoi continuare a modificarlo. Premi ancora **P** o cambia agente o zona per annullare. In missione **P** mantiene la priorità energetica.

![Preventivo combinato per due gradi di trauma alle gambe e una seduta di fisioterapia](analysis/grafica/dossier-piano-cure.png)

**Scegli l’obiettivo delle cure.** Con il piano aperto, premi **3** per recuperare velocità di movimento oppure **4** per ripristinare il danno inflitto alle persone. Puoi anche fare clic su **PASSO** o **DANNO**. Il numero sul pulsante è il massimo recuperabile con i crediti disponibili per la zona selezionata. Il pulsante viola indica che il preventivo coincide con la proposta. Se vedi due trattini, nessuna cura entro il budget migliora quel valore. In questo caso il piano resta invariato. A parità di recupero il piano preferisce la spesa minore. Se anche il prezzo coincide, privilegia la cura locale perché un nuovo trauma può interrompere la guarigione di quella zona.

Con 1.500 crediti, un trauma di grado 3 alle braccia e due vittorie di convalescenza residue, un agente ordinario può recuperare 6 punti di velocità con una seduta da 900 crediti oppure 4 punti di danno curando due gradi per 1.200 crediti. Ogni proposta sostituisce le due quantità. Puoi ancora modificarle con **1** e **2** prima di pagare con **Invio**.

![Con 1.500 crediti, in alto la proposta per il passo e in basso quella per il danno](analysis/grafica/dossier-obiettivi-cure.png)

**Conserva crediti per il resto della squadra.** Premi **5** per abbassare il limite di spesa, **6** per alzarlo o **B** per rimuoverlo. Puoi anche fare clic con il tasto sinistro sui tre pulsanti accanto a **LIMITE**. A ogni pressione scorri solo i totali raggiungibili con le cure disponibili. **RISERVA** indica quanti crediti ti resteranno come minimo dopo l’acquisto. Il limite si azzera quando apri un nuovo piano, salvo quando lo trasferisci tramite una proposta del triage. In missione **B** mantiene la sua funzione di gestione dell’energia.

Quando cambi il limite, le proposte si aggiornano e le quantità che hai scelto restano invariate. Se superi il limite, la clinica indica di quanto e blocca il pagamento. Con 2.400 crediti, abbassa il limite a 1.500 e premi **3**. Il nuovo piano restituisce 8 punti di velocità e lascia 900 crediti per altre necessità. Premi **Invio** per pagare.

![In alto il piano da 2.100 crediti supera il limite di 600. In basso il piano aggiornato lascia 900 crediti](analysis/grafica/dossier-limite-cure.png)

**Curare subito o aspettare una vittoria?** Premi **7** o fai clic su **Previsione** nel piano di cura. La tabella confronta l’attesa (**ATTENDI**) con il pagamento delle cure selezionate (**PIANO**). L’ipotesi è una vittoria senza nuove ferite. L’ultima colonna indica quanto costerebbe completare le cure della zona selezionata e la convalescenza dopo quella vittoria. La spesa di oggi resta separata, in basso. Modifica le quantità per aggiornare il confronto. Premi di nuovo **7** per tornare all’elenco delle zone o dei moduli.

Una vittoria normale riduce di un grado i traumi preesistenti e di un passo la convalescenza. Con un veterano di Supporto schierato e sopravvissuto, la riduzione sale a due per entrambi. Un nuovo trauma impedisce alla zona colpita di guarire in quella vittoria. Concludere la missione a metà salute o meno può prolungare la convalescenza. Con trauma di grado 3 alle gambe e due passi residui, se aspetti restano 2.100 crediti di cure dopo una vittoria normale. Spendendo oggi 1.500 crediti recuperi otto punti di velocità per la prossima missione. Resterebbero da spendere 600 crediti dopo una vittoria normale o zero con il veterano di Supporto.

![La clinica confronta l’attesa e il piano da 1.500 crediti dopo una vittoria con e senza un veterano di Supporto superstite](analysis/grafica/dossier-previsione-cure.png)

**Annullare una modifica al piano.** Premi **8** per tornare alla scelta precedente o **9** per ripeterla. Puoi usare anche il tastierino numerico o i pulsanti in basso a sinistra. I numeri accanto a **ANNULLA** e **RIPETI** indicano quanti passi hai a disposizione. La clinica conserva le ultime 16 modifiche a quantità e limite. Se scegli **Passo** o **Danno**, puoi annullare in un solo passo tutte le variazioni della proposta.

La previsione resta aperta e si aggiorna mentre torni sui tuoi passi. Se ripristini un totale di 2.100 crediti con un limite di 1.500, il pagamento resta bloccato. Una modifica diversa cancella i passi che potevi ripetere. **P** scarta tutto il piano. La cronologia termina alla chiusura del piano o al pagamento con **Invio**. Non viene salvata e non permette di annullare una cura già pagata.

![Piano ripristinato con due modifiche ripetibili e 600 crediti oltre il limite](analysis/grafica/dossier-cronologia-cure.png)

**Fisioterapia.** Nel criolaboratorio apri Innesti e premi **F**. Il preventivo mostra le vittorie di convalescenza prima e dopo la seduta e il guadagno sul passo. **Invio** sottrae una vittoria per 900 crediti. Recuperi sei punti percentuali di passo, tre per un veterano di Infiltrazione. I traumi locali restano invariati. Puoi così curare la convalescenza anche se vuoi rimandare la terapia della zona selezionata.

![Preventivo della fisioterapia nel criolaboratorio](analysis/grafica/dossier-fisioterapia.png)

**Terapia mirata.** Nel criolaboratorio, apri Innesti e seleziona la zona. **T** mostra il grado di trauma prima e dopo il trattamento. **Invio** rimuove un solo grado per 600 crediti. Puoi così recuperare due punti percentuali di passo alle gambe o di danno alle braccia, lasciando invariati convalescenza generale, cicatrici e usura. Le frecce annullano il preventivo. Con **H** resta disponibile la terapia completa della zona e della convalescenza.

I guasti da stress aumentano l’usura. Al 100% il circuito opzionale richiede una riparazione. La riparazione costa 12 crediti per punto di usura. Un colpo che toglie almeno il 15% della salute massima dopo le riduzioni locali aggiunge un grado di trauma, fino a tre per zona. Ogni grado toglie due punti percentuali al passo per le gambe o ai danni contro le persone per le braccia. R prepara la riparazione, H prepara la terapia della zona e della convalescenza generale. Controlla il costo prima di confermare. Il [manuale della clinica](analysis/INNESTI.md) spiega costi, consumi, sinergie e limiti.

### Comandi e opzioni

| Tasto | Azione |
| --- | --- |
| Rotella oppure Home / Fine | Zoom |
| F7 / F8 | Ripristina zoom automatico / alterna panoramico e 640 × 480 |
| Canc / Pagina giù | Rotazione della scena |
| Ins / Pagina su | Inclinazione della visuale |
| Maiusc + F9, Esc | Apri e chiudi il Dossier |
| Tab / Maiusc + Tab | Scheda successiva / precedente del Dossier |
| Clic sinistro / destro sul numero di un agente | Seleziona un agente / apri Innesti sul trauma più grave |
| ← / → in Squadra, Carriera, Innesti o Officina | Cambia agente |
| ↑ / ↓ o rotella in Squadra, Innesti o Officina | Scegli arma, zona o ramo |
| R / P / C in Squadra | Cambia piano / genera una proposta / copia la dotazione attuale nella bozza |
| + o − in Squadra, poi Invio due volte da Equipaggiamento | Cambia la quantità, controlla il preventivo e acquista i pezzi mancanti |
| 1, 2, 3 o clic sinistro su un profilo in Squadra | Passa a un’altra bozza dell’agente selezionato |
| L / S in Squadra | Ripristina il piano iniziale o salvato / salva il profilo attivo |
| Clic sinistro / destro sul catalogo di Squadra | Aggiungi / togli un pezzo dalla bozza. La riga resta ferma per i clic ripetuti. |
| Z / Y in Squadra | Annulla / ripeti una modifica alla bozza |
| F in Squadra da Equipaggiamento | Adatta la bozza al budget dando priorità all’arma evidenziata |
| B / V in Squadra | Copia / incolla una bozza di equipaggiamento |
| Q / E o Pagina su / Pagina giù in Traguardi | Cambia categoria |
| D in Traguardi | Chiudi l’avviso attuale e quelli in coda |
| N in Traguardi | Scorri le medaglie della sessione |
| U / J / K in Traguardi | Ultimo sblocco / precedente / successivo |
| N in Carriera, poi Invio o Esc | Modifica il nome in codice, poi conferma o annulla |
| V / T / D in Carriera | Cambia volto / colore / mostra o nascondi la tabella dei danni |
| R / M in Carriera alla base | Cambia specializzazione / modulo |
| C in Officina durante la missione | Raffredda e poi ricarica l’arma in mano |
| V in Officina durante la missione | Raffredda l’arma in mano dal 60% di calore |
| U in Officina durante la missione | Mostra la scheda dell’arma in mano |
| Q in Officina durante il raffreddamento | Accoda o annulla la ricarica successiva |
| F in Officina durante la missione | Ricarica anticipata dell’arma in mano |
| A / M in Officina | Accessorio / carica |
| S, poi Invio in Officina | Riduci l’usura alla soglia di inceppamento dell’arma selezionata |
| B in Officina, poi Invio | Calcola gli interventi alla soglia entro il budget e conferma le righe LIM |
| 1–6 o clic destro in Officina | Modifica la proposta di B o scegli le armi da revisionare completamente |
| G, poi Invio in Officina | Revisiona le armi in dotazione oltre la soglia di inceppamento |
| R / T, poi Invio in Officina | Revisiona l’arma scelta / tutte le armi usurate dell’agente |
| V / C / Z | Vista anatomica / strato / ingrandimento |
| Clic sinistro / destro sul modello anatomico | Alterna lo zoom 2× / seleziona il punto diagnostico più vicino, anche con lo zoom attivo |
| L in Innesti / E poi Invio nel laboratorio | Cambia pannello / sviluppa un progetto |
| + o −, poi Invio due volte in Innesti | Cambia livello o modulo, prepara e conferma |
| Maiusc + F1 sul campo | Fissa, trasferisci o nascondi il monitor degli innesti dell’agente controllato |
| Maiusc + F2 sul campo | Sospendi o riattiva i circuiti dell’agente sul monitor dal prossimo impulso |
| Maiusc + F3 sul campo | Prenota o annulla un singolo impulso per l’agente sospeso sul monitor |
| Maiusc + F4 sul campo | Mostra o nasconde munizioni, calore, raffica prevista e comandi disponibili |
| Maiusc + F5 sul campo | Raffredda l’arma dell’agente controllato dal 60% di calore |
| Maiusc + F6 sul campo | Ricarica oppure aggiungi o annulla la ricarica durante il raffreddamento |
| Ctrl + Maiusc + F sul campo | Con `--ambiente` alterna FUOCO, URGENZE e monitor spento. Con una guida attiva confronta gli avvisi di incendio per ordini e stime |
| Maiusc + F7 sul campo | Mostra o nasconde il percorso tra brecce e incendi con `--ambiente` |
| Ctrl + F7 sul campo | Mostra o nasconde le deviazioni della squadra con mete numerate in `--ambiente` |
| Ctrl + Maiusc + F7 sul campo | Con una delle due guide attive, chiedi all’agente controllato di cambiare lato attorno al fuoco o a un ostacolo solido, oppure di cambiare breccia |
| Ctrl + Maiusc + 1–4 nella guida di squadra | Chiedi all’agente indicato di cambiare percorso mantenendo il controllo di quello attuale |
| Ctrl + Maiusc + 9 con guida attiva | Confronta distanza, tempo e compagni diretti ai varchi mantenendo gli ordini attuali |
| Ctrl + Maiusc + 8 nella guida di squadra | Scorri le proposte sulla strada. Dopo l’ultima nascondi i punti |
| Ctrl + Maiusc + 6 nella guida di squadra | Evidenzia il maggior risparmio percentuale senza aumentare la coda al varco. Nessun ordine |
| Ctrl + Maiusc + 5 nella guida di squadra | Evidenzia il cambio di varco che evita più compagni, anche se richiede più tempo. Nessun ordine |
| Ctrl + Maiusc + meno nella guida di squadra | Ricontrolla la stima incorniciata e cambia varco solo se evita compagni |
| Ctrl + Maiusc + R con guida attiva | Alterna nelle stime la distanza totale (U) e quella sulle macerie (M) |
| Ctrl + Maiusc + M nella guida di squadra | Evidenzia chi evita più macerie senza aumentare la coda al varco. Gli ordini restano invariati |
| Ctrl + Maiusc + più, = o + del tastierino | Con una stima valida ricontrolla la via dell’agente incorniciato o del singolo controllato. Cambia solo con meno macerie e senza aumentare la coda al varco |
| Ctrl + Maiusc + Backspace | Ritira le ricerche in attesa del solo agente controllato nella guida singola o di tutti nella guida di squadra. Gli agenti proseguono |
| Ctrl + Maiusc + 7 nella guida di squadra | Cerca una via più rapida solo per il numero incorniciato, evitando varchi più affollati |
| Ctrl + Maiusc + 0 con guida attiva | Valuta una deviazione per ciascun agente della guida e seguila solo se più rapida e senza aumentare la coda al varco |
| Maiusc + F10 sul campo | Alterna visore e vista normale per l’agente controllato |
| O o pulsante del visore in Innesti o Moduli durante la missione | Alterna visore e vista normale per l’agente selezionato |
| U in Innesti durante la sospensione | Prenota o annulla un singolo impulso |
| S in Innesti durante la missione | Sospendi o riattiva i circuiti opzionali dell’agente |
| I in Innesti durante la missione | Isola un circuito ON o ripristina il gruppo |
| B in Innesti durante la missione | Cambia la riserva energetica del singolo agente fra 10%, 25% e 50% |
| M o clic sinistro sull’energia in Innesti o Moduli | Mostra, trasferisci o nascondi il monitor di un agente sul campo |
| P in Innesti durante la missione | Assegna la prima priorità, scambia l’ordine o annulla entrambe sul primo circuito |
| 2 o clic destro sul pulsante della priorità | Assegna o annulla la seconda priorità in Innesti o Moduli durante la missione |
| G in Innesti | Scorri i traumi della squadra per gravità |
| D in Innesti o Moduli nel criolaboratorio | Apri il triage della squadra. Usa 1–4 o fai clic sul trauma per aprire il piano |
| 5 / 6 nella tabella dei traumi del triage | Proponi la cura con il miglior recupero di passo / danno per un agente entro il budget |
| 7 nel triage | Confronta la spesa di oggi con due scenari di recupero dopo una vittoria |
| 8 nel triage | Confronta le cure individuali. Scegli passo o danno con Sinistra o Destra, poi premi 1–4 |
| 9 nel confronto delle cure | Alterna recupero massimo e penalità zero al minor costo per ogni voce |
| V nel confronto delle cure | Mostra costi individuali, totali di squadra e saldo per ogni ipotesi di recupero. Premi ancora V per tornare |
| 1–4 o clic su un nome in Attesa | Includi o escludi un agente dai totali della previsione. Premi 0 o fai clic su Tutti per includere tutti |
| ↑ / ↓ e ← / → in Attesa | Scegli passo, danno o entrambi, poi lo scenario. Un clic su un totale o un saldo sceglie entrambi in una volta |
| G o clic su Riduci in Attesa | Mantieni il gruppo più numeroso possibile fra gli agenti inclusi. Conserva la selezione se nessuno rientra nel limite |
| M o clic sul pulsante M in Attesa | Seleziona il gruppo più numeroso che può raggiungere l’obiettivo entro il limite nello scenario scelto. Solo previsione |
| Z / Y in Attesa | Annulla o ripeti una modifica del gruppo mantenendo obiettivo, scenario e limite attuali |
| − / + / B nel confronto delle cure | Riduci, aumenta o ripristina il limite di prova |
| P in Innesti o Moduli nel criolaboratorio | Apri o annulla il piano di cura. Scegli i gradi con 1 e le sedute con 2. Usa 3 per il passo o 4 per il danno entro il budget. Invio paga il totale |
| 5, 6, B nel piano di cura | Abbassa, alza o rimuovi il limite di spesa. Ripeti 3 o 4 per applicare la proposta aggiornata |
| 7 nel piano di cura | Confronta le cure residue dopo una vittoria se aspetti o se paghi oggi. Ripeti per tornare all’elenco |
| 8 e 9 nel piano di cura | Annulla e ripeti fino a 16 modifiche prima del pagamento |
| Q in Innesti nel criolaboratorio | Confronta costi, benefici e disponibilità di crediti |
| F e Invio in Innesti | Riduci la convalescenza di una vittoria per 900 crediti |
| T e Invio in Innesti | Cura un grado di trauma locale per 600 crediti |
| Spazio in Innesti | Attiva o disattiva il potenziamento selezionato |
| R / H, poi Invio in Innesti | Ripara il circuito / cura i traumi della zona e la convalescenza |

Usa `--vga` per palette, modelli, effetti e antialiasing. Aggiungi `--ambiente` per la simulazione urbana in singolo, incluse le [reazioni dei civili](#civili-in-pericolo). Con `--hd` carichi Neon, con `--aa` attenui i bordi. `--texture=NOME` e `--sprite=NOME` selezionano pacchetti locali in `mods`. `--af=8` richiede il filtraggio anisotropico 8×. `--compatto` riduce l’HUD e `--testo-grande` ingrandisce le etichette. Per le altre opzioni esegui `./avvia-gl.sh --help`.

### Salvataggi e compatibilità

Prima di usare una nuova build, conserva una copia del profilo e della campagna. Il launcher GL usa `analysis/work/profiles-gl` per la configurazione. Il Dossier usa normalmente `~/.local/share/Melchior/SyndWars/`. Copia insieme il salvataggio, `dossier.dat` e il file `dossier.dat.agents-N` dello slot. Lo slot zero corrisponde alla modalità mortale.

Il formato del gioco rimane invariato. Il file complementare SWID005 conserva laboratorio, moduli, traumi, cicatrici e usura. Legge SWID001–004. I dati mancanti partono da valori neutri. Le build precedenti non leggono SWID005. Salva la campagna dopo acquisti e modifiche.

**Avvisi di salvataggio.** La fascia sotto le cinque schede indica lo slot della carriera interessata. `DATI CARRIERA NON DISPONIBILI` indica un problema di lettura. `CARRIERA NON SALVATA` indica che la scrittura del file complementare è fallita. Lo slot 0 è quello della modalità mortale. Un messaggio separato distingue il profilo in attesa di salvataggio da un profilo illeggibile con scrittura bloccata. Entrambi gli avvisi possono comparire insieme.

![Simulazione di due avvisi con i pulsanti di alimentazione ancora disponibili](analysis/grafica/dossier-avviso-carriera.png)

Se dopo il caricamento il Dossier segnala `DATI CARRIERA NON DISPONIBILI`, conserva lo slot originale. La campagna base può caricarsi anche quando il file complementare non supera i controlli. Progetti sconosciuti, ricerche prive di prerequisiti o più di 9.999 componenti invalidano il file. In questo caso il Dossier parte con i dati di carriera azzerati. Prima di sovrascrivere lo slot, ripristina la campagna e il relativo file `.agents-<slot>` dalla stessa copia di sicurezza.

**Protezione della carriera.** Se salvi di nuovo nello slot di un file rifiutato durante la sessione, il Dossier conserva il vecchio file con un suffisso come `.rejected-1` prima di sostituirlo. Un salvataggio in un altro slot lascia attiva la protezione. Le copie esistenti restano intatte. Se il disco impedisce di creare il collegamento fisico, il vecchio file resta al suo posto e il Dossier segnala l’errore. La campagna nativa viene salvata separatamente e può essere già cambiata. Per recuperare i dati serve ancora una copia della campagna corrispondente.

### Verifiche e limiti

Dopo la compilazione esegui [`./analysis/verifica-civili.sh`](analysis/verifica-civili.sh) dalla radice del progetto per controllare le reazioni dei passanti su una mappa isolata. Con i dati del gioco e FFmpeg installati, esegui [`./analysis/cattura-civili.sh`](analysis/cattura-civili.sh) per ripetere le prove con la pioggia e sull’asciutto nella missione 3. Lo script controlla che i tre passanti si spostino di almeno 64 unità di mappa e si trovino più lontani dalle fiamme. Confronta anche lo stesso percorso con e senza un colpo simulato. Una prova isolata verifica il passo del civile solidale accanto a un ferito. Servono circa 800 MiB per i fotogrammi temporanei. Consulta il [registro dell’evacuazione](analysis/opengl/prove/evacuazione-civili.txt) e le [regole di fuga](analysis/NAVIGAZIONE.md#civili-in-pericolo).

Esegui [`./analysis/cattura-gruppi.sh`](analysis/cattura-gruppi.sh) per riprodurre la scena del gruppo. Lo script verifica che gli stessi passanti camminino insieme, si avvisino e si riavvicinino a 960×540, 1280×720 e 1920×1080. Il [registro dei gruppi](analysis/opengl/prove/gruppi-civili.txt) riporta posizioni e distanze. I passanti sono già presenti in missione. La prova aggiunge un incendio e simula il passaggio ravvicinato di un proiettile senza infliggere danni. La reazione alla morte di un compagno si verifica separatamente sulla mappa isolata.

Anche prima di compilare puoi eseguire `python3 analysis/verifica-avvio.py` dalla radice del progetto. La [prova dei due script di avvio](analysis/verifica-avvio.py) usa file temporanei ed eseguibili simulati. Puoi eseguirla senza i dati del gioco.

Dopo la preparazione esegui [`./analysis/verifica-icona.sh`](analysis/verifica-icona.sh) per provare il [caricamento dell’icona](analysis/opengl/window_icon.h) con una finestra SDL nascosta e immagini sintetiche. Verifica trasparenza, aggiornamenti ripetuti, magenta nei BMP e PNG assenti, troppo grandi o troncati. Funziona senza dati del gioco e senza sessione grafica.

Dopo la compilazione esegui `./analysis/verifica-gpu.sh` sotto X11 per controllare la [superficie della finestra SDL2 a 32 bit](analysis/sdl-probe.c). Lo strumento indica quale renderer espone SDL con le impostazioni correnti, con la presentazione software e con la richiesta di OpenGL. Non misura i fotogrammi al secondo.

**Esaminare i cedimenti della facciata.** Con i dati del gioco installati, esegui [`./analysis/cattura-cedimenti.sh`](analysis/cattura-cedimenti.sh) sotto X11 con OpenGL, Python 3, FFmpeg con libx264 e ffprobe. Apri `analysis/grafica/cedimenti.html` nel browser. Sposta il cursore per confrontare la parete integra al fotogramma 60 con i fotogrammi 120, 180 e 240. Il [visualizzatore bilingue](analysis/cedimenti.html) funziona offline e incorpora le quattro immagini e un dettaglio video senza audio di circa sei secondi. I contatori indicano quanti frammenti sono in volo e quanti sono a terra nella prova simulata.

![Confronto locale della facciata prima e dopo la caduta del terzo pannello](analysis/grafica/confronto-cedimenti.png)

Esegui `./analysis/cattura-cedimenti.sh --esporta` per ricostruire la pagina dai 95 file BMP in `analysis/work/gl/1280x720` senza avviare il gioco. Se manca un fotogramma, l’esportazione precedente rimane intatta. Per acquisire una nuova sequenza esegui il comando senza opzioni.

**Seguire un colpo mentre si muove la telecamera.** Esegui [`./analysis/cattura-impronte.sh`](analysis/cattura-impronte.sh) per confrontare vetro, cemento e metallo sulla stessa parete di Londra. Ogni riga segue un unico punto d’impatto. La prima colonna coglie il lampo. Le successive mostrano il segno dopo uno, due e tre colpi. Un quarto colpo raggiunge un altro punto per verificare che le impronte restino separate. La scena di prova cambia il materiale senza alterare la salute dell’edificio.

![Dall’alto, vetro, cemento e metallo. Il lampo iniziale e le tre fasi di danno restano al centro durante il movimento della telecamera](analysis/grafica/impronte-confronto.png)

**[Guarda le schegge dei tre materiali a confronto](analysis/grafica/impronte-confronto.mp4)** · 7,6 secondi · senza audio · titoli in italiano e inglese

Quando un colpo raggiunge una facciata, il vetro si apre a ventaglio. I frammenti di cemento cadono vicino alla parete e rimbalzano poco. Il metallo gira più in fretta e scivola più lontano dopo il contatto col suolo. Osserva il profilo sottile delle schegge di vetro e metallo mentre ruotano verso la telecamera. Un’esplosione imprime una spinta iniziale più forte. Il neon segue il comportamento del vetro e i pannelli elettronici quello del metallo.

**Riflessi sulle schegge in rotazione.** Osserva la base della parete durante la caduta. Sul vetro compare un riflesso stretto e brillante, sul metallo un chiarore più largo e tenue. Entrambe le facce possono prendere luce. Quando ruoti la telecamera, lo stesso angolo regola la larghezza apparente e la luminosità del frammento. Il riflesso si attenua durante lo scivolamento. Il cemento resta opaco e le schegge incandescenti conservano il bagliore arancione finché si raffreddano. Il motore simula una striscia di cielo sulle particelle esistenti, senza riprodurre la città sulla superficie.

**Osserva il marciapiede sotto le schegge.** Al primo piano della parete il frammento di metallo a destra è ancora in aria. La sua ombra è visibile poco più in basso. Si avvicina e si scurisce all’impatto, si allarga e si attenua durante il rimbalzo, poi svanisce in sei turni quando la scheggia si ferma. Se una nuova esplosione la risolleva, l’ombra riappare. Vetro, cemento e metallo seguono la stessa regola ad altezze diverse.

![Primo piano delle ombre sul terreno sotto le schegge di vetro, cemento e metallo in caduta](analysis/grafica/impronte-ombre.png)

Queste ombre di contatto seguono la quota locale del terreno e usano al massimo 48 posti liberi fra gli effetti al suolo. Le macerie più grandi hanno la precedenza. Movimento, danni e spazio per le guide tattiche restano invariati. Le [prove degli spari](analysis/opengl/test-shots.c) coprono 8.120 combinazioni di altezza, dimensioni e tempo. Le [prove di Londra](analysis/opengl/prove/ombre-schegge.txt) misurano i pixel modificati prima della conversione in tavolozza per tutti e quattro gli impatti e controllano le maschere di visibilità, dei personaggi e dell’interfaccia.

Le prove degli spari controllano 1.280 campioni di luce su cinque materiali, compresi un giro completo della telecamera, le facce opposte, il raffreddamento e il contatto col suolo. Lo script di cattura campiona i primi tre impatti in 11 istanti per materiale. Verifica che i riflessi siano intermittenti su vetro e metallo e assenti sul cemento.

Al distacco, il motore grafico controlla la traiettoria di ciascun frammento rispetto agli ostacoli statici. Esclude la parete di origine e i passaggi aperti. Le schegge rallentano a terra e una nuova esplosione può risollevarle. L’effetto visivo lascia invariati i danni delle armi, le coperture tattiche e i salvataggi. I frammenti non collidono tra loro o con i personaggi in movimento.

**Confronta lo stesso istante sui tre materiali.** Nella prova nascosta di Londra la telecamera segue la stessa traiettoria dal fotogramma 60 al 110 a ogni ripresa. Guarda il lampo al fotogramma 80, mentre la parete si sposta ancora sullo schermo, poi confronta i danni ai fotogrammi 110, 150 e 190. La telecamera si ferma sul primo dettaglio. Al termine di ogni passaggio di disegno il gioco ripristina la visuale. Comandi in missione, danni e salvataggi restano invariati.

Dopo la cattura dei tre materiali, esegui `./analysis/cattura-impronte.sh --confronto` per generare il video affiancato con FFmpeg, il filtro `drawtext` e un carattere a spaziatura fissa. Il filmato usa un fotogramma ogni due. Se il terreno corrisponde ancora alla posizione precedente della telecamera, la cattura attende il disegno successivo. I ritagli seguono il punto d’impatto proiettato sullo schermo. Lo zoom iniziale del gioco e il traffico possono variare leggermente fra le riprese. Le [prove degli spari](analysis/opengl/test-shots.c) verificano 8.320 traiettorie con e senza calore, davanti a un ostacolo solido, un varco aperto e la parete di origine.

Il [controllo della parete](analysis/verifica-ancora.py) confronta la proiezione del bersaglio originale con quella del segno e rilegge le coordinate dalla scheda grafica in 17 istanti dal fotogramma 80 al 240. Basta uno scarto di un pixel per fallire la prova anche con la telecamera in movimento. Con `--glide` verifica anche le coordinate della telecamera a ogni campione e richiede tre proiezioni in movimento seguite da una posizione fissa. La [prova della clinica](analysis/opengl/prove/scala-clinica.txt) ripete il controllo in modalità VGA alle tre risoluzioni. La rilettura avviene solo nella prova nascosta.

Dopo una modifica ai sorgenti chiudi il gioco ed esegui `./analysis/compila-gl.sh`. Se mancano materiali o sprite, usa `./analysis/genera-materiali.sh`. Per mappe o lingue mancanti controlla il collegamento `analysis/work/port`. Per errori di collegamento verifica le librerie i386.

Dopo la compilazione esegui `./analysis/verifica-ottica.sh` per [controllare la continuità delle animazioni](analysis/opengl/prove/continuita-ottica.txt) su un’immagine di prova di 480 × 270 pixel. Il test usa X11 e lo shader OpenGL del gioco. Controlla 13 passaggi per effetto, compresi il vecchio azzeramento e il ritorno a zero del contatore completo. Verifica anche che l’immagine resti identica in pausa e cambi in movimento. Per riprodurre la scena dell’incendio e del lampione con i dati installati esegui `SWFX_GL_CAPTURE=1 ./analysis/verifica-gl.sh 960x540 ottica`. Le immagini si trovano in `analysis/work/gl/960x540`.

Lo stesso script di verifica ottica usa la proiezione nativa per controllare i centri luminosi su una strada in pendenza e su un fuoco rialzato con 1.152 configurazioni della telecamera. Per osservare un veicolo danneggiato in movimento esegui `SWFX_VGA_CAPTURE=1 SWFX_VGA_TEST=1 ./analysis/verifica-gl.sh 960x540 usura`. La prova forza i danni visivi e verifica che la sorgente luminosa e il fuoco si proiettino sullo stesso pixel. Salva il fotogramma 120 in `analysis/work/gl/960x540/vga-sprite.bmp`.

Per confrontare ogni byte esegui `SWFX_MAP_TEST=1 SWFX_VGA_TEST=1 ./analysis/verifica-gl.sh 960x540 giro`. Dopo ogni aggiornamento la prova in finestra nascosta rilegge le due mappe da OpenGL e le confronta con le immagini complete in memoria. Sostituisci `giro` con `passeggio` per i pedoni o con `usura` per i veicoli. Lo script di verifica ottica controlla anche la scomparsa degli sprite, i fotogrammi vuoti e i cambi di risoluzione su immagini sintetiche.

Con `./analysis/verifica-meteo.sh all` puoi ripetere le [prove di pioggia e neve](analysis/opengl/prove/meteo.txt) alle tre risoluzioni.

Esegui `./analysis/cattura-percorso.sh` per ripetere la [prova della guida](analysis/opengl/prove/percorso-tattico.txt) a 1280 × 720 ed esportare il ritaglio qui sopra. L’esercitazione nascosta mostra un aggiramento programmato attorno a un bersaglio virtuale. I test tattici verificano gli ordini del giocatore e la scorciatoia.

Con `./analysis/cattura-percorso.sh --squadra` riproduci la [vista dei quattro agenti](analysis/opengl/prove/percorsi-squadra.txt). Le prove tattiche controllano le mete condivise, il cambio di agente e 284 combinazioni di numero di percorsi e spazio disponibile. La prova a Londra confronta gli spostamenti con guida spenta, singola e di squadra.
La prova assegna per un istante ai quattro agenti ordini verso un punto e simula ogni scorciatoia numerica. Controlla la coda e il controllo diretto, poi ripristina gli ordini prima di misurare gli spostamenti. Le prove tattiche coprono anche il tastierino, i tasti tenuti premuti e tre richieste in due turni.

Con `./analysis/cattura-percorso.sh --mete` riproduci la [prova delle mete vicine](analysis/opengl/prove/mete-vicine.txt). Le quattro mete virtuali distano dieci unità di mappa l’una dalla successiva. La prova conta le sovrapposizioni prima e dopo la disposizione dei cerchi, verifica la maschera dell’interfaccia e misura gli spostamenti per il confronto con la prova ordinaria. La verifica tattica copre 30.720 disposizioni con entrambe le dimensioni dei cerchi.

Con `./analysis/cattura-percorso.sh --bordi` riproduci la [prova dei margini](analysis/opengl/prove/mete-bordi.txt). Due coppie di mete virtuali partono ai bordi opposti. La prova legge 60 celle delle cifre a ciascuna delle tre risoluzioni. Le verifiche tattiche coprono 32.768 disposizioni ai bordi e 308 spessori dei pannelli.

Con `./analysis/cattura-percorso.sh --radar` riproduci la [prova del radar](analysis/opengl/prove/mete-radar.txt). La prova colloca due mete virtuali sul margine sinistro e altre due appena dentro il radar. Controlla le quattro cifre alle tre risoluzioni. Le verifiche tattiche coprono 304 disposizioni della barra, ordine invertito dei posti e spazio insufficiente per spostare una coppia.

Esegui `./analysis/cattura-percorso.sh --macerie` per la [prova sulle macerie](analysis/opengl/prove/percorso-macerie.txt). I detriti compaiono dopo la pianificazione. A tre risoluzioni, il primo controllo mostra un preavviso e cinque frecce sulle macerie. Al fotogramma 180 l’agente ha superato il preavviso e restano due o tre frecce sulle macerie. Le prove tattiche coprono 1.458 contatti con un vertice e 85.344 combinazioni di spaziatura e posizione dell’avviso.

Con `./analysis/cattura-percorso.sh --passo` ripeti due volte lo stesso avvicinamento. L’agente 1 ha raggiunto la meta in 78 spostamenti sulla strada libera e in 84 con i detriti, di cui 26 a passo ridotto. Le due immagini mostrano il fotogramma 198. La prova tattica confronta anche una guardia in ritirata e un agente in deviazione prima, durante e dopo il rallentamento.

La [prova dei detriti solidi](analysis/opengl/prove/deviazione-detriti.txt) registra i due percorsi dello schema. Sulla mappa isolata sono serviti 50 passi per ciascuno. A Londra la prova usa ostacoli temporanei e agenti simulati. In otto direzioni il pianificatore ha trovato una via attorno alla lastra e poi una seconda via dopo il blocco della svolta. Una prova separata verifica il cambio di lato prima che cada il secondo oggetto. La verifica tattica copre sia il comando numerato sia quello per l’agente controllato. Esegui `./analysis/verifica-tattica.sh` e `SWFX_VGA_TEST=1 ./analysis/verifica-gl.sh 960x540 ambiente`.

Il [registro dei percorsi alternativi](analysis/opengl/prove/percorso-alternativo.txt) contiene le quattro tracce dello schema. Con `./analysis/verifica-tattica.sh` controlli la scorciatoia, gli spostamenti, le alternative impraticabili e tre richieste simultanee. Nella scena nascosta di Londra il pianificatore ha trovato il lato opposto per tutti gli otto avvicinamenti simulati a una cella in fiamme a ciascuna risoluzione.

La [prova di Londra](analysis/opengl/prove/percorso-stima-macerie.txt) modifica il terreno dopo la ricerca. Al fotogramma 60 il tempo in più per la deviazione passa dal 12% al 15%. Quando la strada torna libera la stima ritorna al 12%. Il [controllo del pannello](analysis/opengl/prove/scala-clinica.txt) verifica scritte, tempi, distanze e conto alla rovescia a tre scale. La prova tattica controlla tutte le 27 combinazioni dei tre compagni tra prima breccia, seconda breccia e nessun passaggio, su strada libera e sulle macerie. La prova del pannello verifica i tre colori del conteggio separatamente dal tempo di percorrenza.

La [prova del confronto di squadra](analysis/opengl/prove/percorso-stima-squadra.txt) verifica 16 combinazioni di posti disponibili e tasti della fila superiore o del tastierino. A Londra il fotogramma 60 mostra 35 indicatori attivi e 18 punti della proposta, fra cui un anello ambra e due dischi pieni. I quattro agenti compiono lo stesso numero di passi con e senza anteprima. La prova separata dei messaggi controlla i 54 pixel della cornice attorno al numero 02. La prova stradale verifica il bordo ciano e il contrasto delle 15 celle del numero durante la proposta e dopo la scadenza. Per riprodurre la vista stradale usa `./analysis/cattura-percorso.sh --stima-squadra`. Con `--stima-densa` la prova ravvicina le frecce per riempire tutti i 64 posti. Al fotogramma 60 della ripresa a 1280×720 il gioco disegna prima i 18 punti e poi i 64 indicatori attivi. A 960×540 il totale può variare di una freccia. Restano visibili tutte e quattro le mete. Al fotogramma 120 il gioco invia tutti i 51 indicatori alla GPU in un solo blocco. La selezione per risparmio copre 4.096 combinazioni, comprese le parità. Prove separate verificano la scadenza, il fuoco e un varco che si libera al passaggio di un compagno. La prova del varco meno affollato confronta altre 4.096 combinazioni. Segue il 02 mentre un compagno cambia due volte varco e verifica la cornice, i conteggi e i colori dei tempi alle tre risoluzioni. La prova di separazione controlla entrambi i tasti meno, le 27 distribuzioni di tre compagni su due fondi e un passaggio che si libera durante l’attesa. La prova di annullamento verifica 40 combinazioni di richieste in coda e la conservazione di due stime pronte quando si ritira la terza ricerca.

La [prova delle macerie](analysis/opengl/prove/percorso-stima-squadra.txt) misura 4.096 segmenti e verifica 4.096 combinazioni per la scelta dell’agente. Confronta i due lati di un incendio e controlla come le macerie e la coda al varco influiscono sulla decisione quando le condizioni cambiano durante l’attesa. La [prova grafica](analysis/opengl/prove/scala-clinica.txt) verifica distanze, colori, cornice, esiti e diciture delle richieste in coda a tre risoluzioni.

La prova della richiesta individuale controlla i quattro posti a Londra. In una prova separata su due brecce, il primo agente conserva la stima mentre il secondo mantiene il percorso se trova un compagno in più al varco alternativo e cambia strada se il passaggio si libera prima della ricerca.

La [verifica grafica](analysis/opengl/prove/scala-clinica.txt) confronta quattro messaggi di esempio alle tre risoluzioni, comprese le barre della durata. Controlla anche che i pixel della medaglia, del contatore dell’arma e dei due monitor soprastanti rimangano identici. Il banco tattico verifica separatamente il calcolo delle distanze, la coda e la scadenza.

Esegui `./analysis/cattura-previsione-incendi.sh` per riprodurre la [previsione degli incendi stradali](analysis/opengl/prove/previsione-incendi.txt) a Londra. La prova usa la palette VGA. Il monitor funziona anche senza `--vga`. La [verifica grafica](analysis/opengl/prove/scala-clinica.txt) controlla la legenda e i numeri degli agenti per ordini attivi e stime.

Per controllare le [deviazioni a Londra](analysis/opengl/prove/deviazione-incendio.txt) esegui `SWFX_VGA_TEST=1 ./analysis/verifica-gl.sh 960x540 ambiente`. La scena nascosta prova otto percorsi al turno 8 e li ricontrolla alla prima propagazione del turno 20. Cinque itinerari cambiano, due destinazioni prendono fuoco e un percorso resta libero. Il test tattico segue separatamente l’ordine passo per passo e verifica il limite di due ricerche per turno con tre ordini simultanei.

La [prova di manutenzione sul campo](analysis/opengl/prove/dossier.txt) usa eventi di tastiera simulati per le sei armi supportate. Verifica il controllo diretto, i blocchi e la sequenza dei due comandi. Il [controllo grafico](analysis/opengl/prove/scala-clinica.txt) confronta i tre stati del contatore e sei catture del riquadro dell’arma a 1×, 2× e 3×. Controlla che restino visibili 14 colpi fino al termine della ricarica e che la barra del calore si accorci mentre l’Uzi si raffredda.

La prova dell’Officina confronta la proposta di B con tutte le 64 combinazioni di armi per ciascun saldo da 0 a 303 crediti. Verifica modifiche manuali, annullamento, cambi di dotazione e pagamento con la soglia del veterano.

La [prova del piano di cura](analysis/opengl/prove/dossier.txt) verifica 600 preventivi, 6.000 combinazioni di obiettivo e budget e 2.640 casi con un limite di spesa su cinque zone, compresa la penalità ridotta al passo degli Infiltratori veterani. Verifica 2.400 previsioni e confronta i due ritmi di recupero con gli esiti di missione. Controlla anche annullamento, cambio di diagnosi, un credito mancante e pagamento unico a saldo esatto. Dopo 21 modifiche annulla e ripete le ultime 16 scelte. La prova grafica confronta nove pannelli nativi delle cure e dodici comandi a tre risoluzioni. Il triage verifica 3.072 diagnosi, tutte le 60 tacche dei traumi, la scelta del paziente e il blocco dei pagamenti. Altre 6.144 proiezioni verificano il recupero su tutte le zone. Il test nel gioco confronta le due previsioni con il calcolo effettivo a fine missione, comprese le riserve. La prova grafica legge le 12 barre di costo, i totali e i saldi con segno. Altri 300 confronti verificano chi trae il maggior beneficio, incluse le parità e la soglia del grado Veterano. La prova controlla anche il limite dopo il cambio di paziente, l’annullamento e il pagamento unico. Su 1.200 proposte il confronto verifica le penalità prima e dopo la cura e la spesa minima utile. Controlla anche che una casella disattivata lasci intatti bozza e saldo. La prova grafica legge quantità, prezzi, penalità e barre bicolori delle otto caselle alle tre risoluzioni con limiti di 1.500, 900 e 600 crediti. Altre 1.950 combinazioni verificano le soglie del limite di prova in entrambe le direzioni, con e senza il vantaggio degli Infiltratori veterani.

La prova di **ZERO** confronta 300 scelte di squadra con un calcolo indipendente. Quella di **Attesa** verifica 144 prezzi per le singole penalità, legge nove cifre di spesa con le relative barre nel gioco e controlla che la previsione conservi bozza, limite e selezione. Altri 900 controlli riguardano totali e limiti di squadra. La prova confronta la previsione con il recupero effettivo dopo entrambi i tipi di vittoria. Alle tre risoluzioni legge i dodici saldi con segno dei due esempi, compresi quelli a zero. La prova del filtro esamina i 16 gruppi possibili con fila numerica, tastierino e mouse. Verifica 288 totali e controlla che i prezzi individuali restino invariati. Per il preventivo congiunto la prova confronta 864 calcoli indipendenti, comprese le spese a saldo zero e il massimo dei crediti. Il controllo a video legge tre prezzi e tre saldi con segno in ciascuna delle tre immagini. Per **MAX OGGI** la prova confronta la proposta con tutti i sottoinsiemi di 625 squadre a nove limiti di spesa. Comprende posti vacanti, parità, agenti che non richiedono cure, tastiera e mouse. La prova degli scenari verifica 15 limiti di spesa per ciascuna delle tre ipotesi. Legge il bordo evidenziato, il gruppo, i prezzi e i saldi alle tre risoluzioni. La prova di un solo obiettivo confronta 11.250 combinazioni di squadra, limite e obiettivo con tutti i sottoinsiemi possibili. Controlla i sei totali separati con il mouse, il cambio di obiettivo con la tastiera e i nove riquadri con prezzi e saldi a tre risoluzioni. La prova di **G** confronta 2.160 casi su 16 selezioni, 15 limiti di spesa, tre obiettivi e tre scenari. Verifica i quattro stati del pulsante, compresi il gruppo vuoto e quello in cui nessun agente rientra nel limite.

La prova della cronologia del gruppo esegue 41 modifiche, verifica i due estremi della cronologia di 16 passi e ripristina una coppia con un limite di spesa diverso. Controlla testi, colori, contatori e bordi dei pulsanti alle tre risoluzioni.

Il test confronta 1.840 combinazioni di priorità ed energia con i consumi attesi con e senza batteria. Controlla la posizione del monitor sotto medaglie e tempi delle armi, la scelta dell’agente, le priorità dei traumi, i posti vacanti, i preventivi in sospeso, le 12 bozze di Squadra, la cronologia fra schede, i bordi dei pulsanti e il salvataggio del singolo profilo. In undici fotogrammi confronta il monitor pixel per pixel a 1×, 2× e 3× durante il raffreddamento e la ricarica dell’Uzi. La [prova dei comandi a distanza](analysis/opengl/prove/dossier.txt) verifica che il monitor resti sull’esploratore quando cambi agente. Una sequenza simulata separata verifica l’impulso da 19 unità e il ritorno in sospensione. Con tutti e tre i visori verifica Maiusc + F10 con un altro agente selezionato, la ripetizione del tasto, i modificatori, la perdita di alimentazione neurale e i consumi invariati. Per la [verifica alle tre risoluzioni](analysis/opengl/prove/scala-clinica.txt) esegui `./analysis/verifica-clinica.sh all`. Al fotogramma 60 la [prova termografica](analysis/opengl/thermal_test.inc) confronta la stessa scena con e senza i nuovi segnali termici, sia a colori normali sia con il visore. Al fotogramma 180 la [prova della lente](analysis/opengl/ocular_test.inc) confronta la scena prima e dopo l’ingrandimento, comprese le tacche, l’interfaccia e l’area esterna alla lente. A ogni risoluzione il test controlla la palette VGA su 80 fotogrammi della clinica e 80 dell’officina. Confronta poi ogni pixel del pannello 640 × 360 centrato nella finestra 960 × 540 con i blocchi corrispondenti a 2× e 3× nelle finestre 1280 × 720 e 1920 × 1080. Il confronto usa le immagini senza perdita prima della codifica video. Confronta anche una medaglia sbloccata e una riservata in Traguardi, il ritratto in Squadra, la previsione di promozione in Carriera e la tabella dei danni allo stesso passo di animazione.

Dalla radice del progetto usa `./analysis/verifica-tattica.sh`, `./analysis/verifica-spari.sh` e `./analysis/verifica-macerie.sh` per le prove isolate di navigazione, balistica e detriti. Per ripetere la [manovra di Londra](analysis/opengl/prove/aggiramento.txt) usa `./analysis/cattura-aggiramento.sh`. La prova controlla anche le diagonali in entrambi i sensi sulla griglia stradale reale, separatamente dalle collisioni con i muri. Il comando rigenera il video in `analysis/grafica` e richiede spazio per i fotogrammi temporanei.

Gli [script di prova](#verification) controllano balistica, tattica, macerie, salvataggi e resa grafica. Le prove OpenGL richiedono dati installati, X11, driver compatibile e FFmpeg. Le immagini di esempio usano squadre e condizioni controllate. I test coprono singole meccaniche e scene. La campagna completa resta da verificare. Per percorsi lunghi, quote elevate e veicoli rimane il comportamento del port. La simulazione urbana aggiuntiva esclude multigiocatore e replay.

Per segnalare un problema indica missione, comando di avvio, risoluzione, driver, passi per riprodurlo e risultato atteso. Evita percorsi personali, file commerciali e salvataggi. Il codice del progetto è GPLv3 o successiva. Consulta [LICENSE](LICENSE) e [NOTICE](NOTICE.md) per attribuzioni, proprietà dei dati e condizioni separate del codice assembly a monte. Grazie a Bullfrog Productions e alla comunità di [SyndWarsFX](https://github.com/swfans/syndwarsfx).

### Manuali tecnici

| Manuale | Contenuto |
| --- | --- |
| [Dossier e carriera](analysis/DOSSIER.md) | Identità degli agenti, configurazioni, traguardi e salvataggi |
| [Clinica cibernetica](analysis/INNESTI.md) | Innesti, diagnostica, recupero e potenziamenti |
| [Officina](analysis/OFFICINA.md) | Accessori, munizioni, surriscaldamento e manutenzione |
| [Balistica](analysis/COPERTURE.md) | Materiali, perforazione, schegge e danni ai veicoli |
| [Varchi](analysis/VARCHI.md) | Aperture pedonali, reazioni e tiro di risposta |
| [Navigazione](analysis/NAVIGAZIONE.md) | Ricerca dei percorsi, aggiramento, accerchiamento e fuga dei civili |

## Contributing

Start with [the renderer](analysis/opengl/renderer.c), [the build overlay](analysis/opengl/extra.mk) and [the movement hooks](analysis/opengl/movement.py). Keep gameplay calculations independent of the current camera. For a bug report, include the mission, launch command, resolution, GPU driver, reproduction steps and expected behaviour. Remove personal paths and never attach game data or saves to a public issue.

## License and credits

The Enhanced project is distributed under [GNU GPL version 3 or later](LICENSE). See [NOTICE](NOTICE.md) for file-level licenses, the original game's ownership and the upstream assembly exception.

Thanks to Bullfrog Productions for Syndicate Wars and to the [SyndWarsFX project](https://github.com/swfans/syndwarsfx) for the Linux port and its ongoing research. This independent modification is maintained by [Indr1d-C0ld](https://github.com/Indr1d-C0ld).
