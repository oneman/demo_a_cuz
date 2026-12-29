# How to run it

One rig, two programs. Both read the same model and answer the same commands.

- **Web page:** open `web/index.html` in a browser. There is nothing to install or build. `make web` serves it at http://localhost:8000 if you would rather have an address.
- **C / XCB program:** `make run`. It needs a C compiler, `libxcb1-dev` and the X core fonts (`xfonts-base`). Commands can go on the command line: `./build/demo "venue airport" "look chart" "mode larry"`.

![The room, with the feedback tunnel on the Trinitron](img/web-room.png)

## Modes

| Mode | What it does |
|---|---|
| Party | The default. The rig is up, and Carlton breaks something now and then. |
| Larry | Everything starts unplugged. A 27-step checklist says what to plug in, in what order, and how long each step takes. Each step is tested before the next one opens. `crew 3` shows how much faster it goes with help. |
| Ryan | No checklist and no Carlton. Push a camera through its limits, press `jam`, patch anything into anything. |
| Carlton | A board of failures that go off at random. Tap a lamp to cause one or to fix it. |

`mistakes off` stops Carlton in any mode. `mistakes on` lets him back in.

![Larry mode in the airport hangar, drawn like a sectional chart](img/web-airport-larry.png)

## Views, looks and places

- Views: `view room`, `view plan`, `view wiring`
- Looks: `look party`, `look acad`, `look win31`, `look chart`, `look blueprint`, `look phosphor`
- Places: `venue house`, `venue airport`

![The wiring view as Windows 3.1 icons](img/web-win31.png)

![The C program: AutoCAD plan, Carlton mode](img/xcb-autocad-carlton.png)

## Console

Press `~` to open it. Tab completes, up arrow recalls, `help` lists everything.

```
list gear                   every piece, with watts and whether it has power
info trin                   one piece: size, power, controls, jacks
trace trin                  what the Trinitron is showing, and through which wires
power                       load on each circuit
check                       what is wrong right now

config tunnel               video feedback: the camera looks at its own screen
rot pelco 5                 tilt the camera and the tunnel becomes a spiral
hue pelco 20                shift the color a little on every trip round the loop
route b 3                   put switcher input 3 on output B
aim burle emer              point a camera at another screen

unplug video                pull every video cable
plug video                  put them all back
patch sw.outB trin.vin      move one cable
cowgirls 12                 any number of cowgirls
drones 4                    quadrotors
rofl                        you know what this does
oops magnet                 make Carlton do one mistake on purpose
fix                         clean up after him
```

## Keys in the C program

`1` `2` `3` view, `L` look, `P` place, `M` mode, `F` fit, `Space` next step or jam, arrows and wheel to move and zoom, `Q` quit. Drag boxes in the wiring view to rearrange them.

## Changing the rig

Edit `model/rig.json`, then run `make gen`. That rebuilds `web/rig.js`, `xcb/rig.h` and [WIRING.md](WIRING.md) (the power count, cable list, checklist, things to confirm and parts worth adding). `make test` checks that both programs still answer 182 commands the same way.
