# micro:bit Christmas LEDs

Programmable Christmas lights for Steamoji Victoria: a **micro:bit light station** kids can code, and an **Arduino-driven tree** with a dial panel. Both drive 12 V WS2811 pixel strings.

| Folder | What's in it |
| --- | --- |
| `microbit/` | MicroPython programs for the micro:bit light station |
| `makecode/` | MakeCode programs (JavaScript that converts to blocks): the Christmas patterns, and *O Christmas Tree* with lights that change with the music |
| `arduino/` | Arduino Uno sketches for the tree (one folder per sketch, as the Arduino IDE expects) |

## micro:bit or Arduino?

Either board can run the lights; they suit different jobs.

| | micro:bit | Arduino Uno |
| --- | --- | --- |
| **Hardware** | More parts: its 3.3 V signal needs the 74AHCT125 level shifter, a 5 V supply for the chip and a breadboard | Simpler: its 5 V data pin drives the lights directly through one 330 Ω resistor, and it can run from the 12 V supply |
| **Coding** | Easy: Python or MakeCode blocks in a web browser, made for kids | Harder: C++ in the Arduino IDE, with libraries to install and code to compile |
| **Best for** | A station kids program themselves | A fixed display that grown-ups set up, like the tree with its dial panel |

The micro:bit build is below; the Arduino option is under [Arduino tree](#arduino-tree).

## micro:bit light station

### Parts

| Part | Notes |
| --- | --- |
| BBC micro:bit (V2 recommended) | Wired with ring terminals bolted to P0 and GND (below) |
| 2 × M3 bolts (about 6–8 mm) and 2 × M3 nuts | Bolt the wires to the micro:bit's P0 and GND rings |
| 2 × M3 ring terminals | Crimped or soldered onto the ends of the P0 and GND wires |
| WS2811 12 V pixel string(s), 50 LEDs each | Wires: printed = 12 V+, plain black = DATA, dotted = GND. Data enters at the input (DI) end (Amazon Link: https://link.amazon/B0iIteKgA) |
| 12 V power supply, 5 A | Sized for the strings (Amazon Link: https://link.amazon/B0c8DSaeE) |
| 5 A blade fuse and holder | On the 12 V+ line to the lights (Amazon Link: https://link.amazon/B08D6gKLy) |
| 12 V → 5 V buck converter | Powers the level shifter chip (Amazon Link: https://link.amazon/B04bLotvq) |
| 3-pin JST SM connectors | Plug the light strings into the station so they can be unplugged (Amazon Link: https://link.amazon/B098AZ4MV) |
| 74AHCT125 level shifter (DIP-14) | Boosts the micro:bit's 3.3 V data signal to 5 V (PiShop.ca link: https://www.pishop.ca/product/74ahct125-quad-level-shifter-3v-to-5v-74ahct125/) |
| 330 Ω resistor | In the data line, close to the chip |
| 100 µF capacitors: 1 for the breadboard, 3 for the lights | Rated 16 V or more (25 V better) on the 12 V line |
| Half-size breadboard and jumper wires | A solderable breadboard makes it permanent |

### Power wiring

- **12 V supply +** → 5 A fuse → lights' **12 V+** (printed wire) and the buck converter's input **+**.
- **12 V supply −** → lights' **GND** (dotted wire) and the buck converter's input **−**.
- **Buck 5 V out +** → breadboard **+ rail**; **buck GND** → breadboard **− rail**.
- **Three 100 µF capacitors** across the lights' 12 V+ and GND where the power goes in, **stripe to GND**.
- **One 100 µF capacitor** across the breadboard rails, or from row 1 (pin 14's strip) to the − rail, **stripe to −**.
- All grounds must meet: power supply −, buck GND, breadboard − rail, lights GND and the micro:bit's GND.

Never connect 12 V, or the breadboard's 5 V, to the micro:bit.

### Breadboard wiring

Put the 74AHCT125 across the centre gap in rows 1–7, notch at row 1: pins 1–7 run down the left side (column e), pins 14–8 run up the right side (column f).

| Chip pin | Name | Connect to |
| --- | --- | --- |
| 1 | 1OE (enable) | − rail (turns channel 1 on) |
| 2 | 1A (input) | **micro:bit P0** |
| 3 | 1Y (output) | 330 Ω resistor → lights' **DATA** (plain black wire) |
| 4, 10, 13 | Unused enables | + rail (switches the unused channels off) |
| 5, 9, 12 | Unused inputs | − rail |
| 6, 8, 11 | Unused outputs | Nothing |
| 7 | GND | − rail |
| 14 | VCC | + rail (5 V). Without this jumper nothing lights |

Join the left and right rails (+ to +, − to −). The **micro:bit** needs only two wires: **P0** to row 2 and **GND** to the − rail. Power the micro:bit from its own USB cable or battery pack.

### Connecting the micro:bit with M3 bolts

Crocodile clips slip off when the station gets bumped. Instead, fit an **M3 ring terminal** to the end of each of the two wires, and bolt them through the micro:bit's large **P0** and **GND** rings with an **M3 bolt and nut**. Tighten them just firmly enough that the terminal can't turn; the rings are copper pads on the circuit board, so don't overtighten. Keep the two bolts from touching anything else metal.

![micro:bit wiring: P0 and GND bolted with ring terminals, 74AHCT125 on the breadboard](docs/images/microbit_wiring.jpg)

*Bench wiring: ring terminals bolted to P0 (white wire to the chip) and GND, the 74AHCT125 level shifter and 100 µF capacitor on the breadboard, and the 5 V supply feeding the rails.*

![The finished station: micro:bit and breadboard in a clear case, taped in place](docs/images/microbit_installed.jpg)

*Installed: the micro:bit and breadboard in a clear box, taped in place out of reach, with the light string's plug coming out the side.*

### Programming in Python

1. Go to **python.microbit.org** and connect the micro:bit by USB.
2. Open `microbit/red_test.py` (**Open** in the editor, or paste it in) and click **Send to micro:bit**. Every LED should turn red.
3. Then send `microbit/xmas_patterns.py` for the Christmas patterns.

Settings at the top of each file:

| Setting | Default | What it does |
| --- | --- | --- |
| `NUM_LEDS` | 150 | Total LEDs: 50 per string |
| `RGB_STRIP` | True | True for WS2811 strings (RGB order). If red shows as green, flip it |
| `BRIGHTNESS` | 90 | 0–255; lower saves power |
| `STEP_MS` | 57 | Time per animation step; bigger is slower |
| `PATTERN_MS` | 20000 | How long each pattern runs (ms) |

`xmas_patterns.py` runs by itself, with no buttons, and shows the pattern number on the micro:bit's display:

| # | Pattern |
| --- | --- |
| 1 | Candy cane: red/white/green stripes sliding along the strip (edit `CANDY` to change them) |
| 2 | Sparkle: green with white and red glints that linger about a second |
| 3 | Comet: a white head with red sides bouncing end to end over green |
| 4 | Wipe: red floods the strip, then green, then white |
| 5 | Slow swap: alternating red/green that swap places about every 1.5 s |

There is no strobing or whole-strip flashing, for seizure safety. Keep any patterns you add below 3 flashes a second.

### Programming in MakeCode

**The Christmas patterns:** `makecode/xmas_patterns.ts` is the same 5 patterns as the Python version (150 LEDs, 20 s each, no buttons, no strobing).

1. **makecode.microbit.org** → **New Project** → **Extensions** → search **neopixel** → add it.
2. Switch to **JavaScript**, delete what's there, and paste in all of `xmas_patterns.ts`.
3. **Download** to the micro:bit. You can switch back to **Blocks** afterwards to see it as blocks.

`NUM`, `STEP_MS` and `PATTERN_MS` at the top match the Python settings. If red shows as green, change `NeoPixelMode.RGB_RGB` to `NeoPixelMode.RGB`.

**Lights with music:** `makecode/o_christmas_tree.ts` plays *O Christmas Tree* on the micro:bit V2's built-in speaker. The chorus switches the whole tree between red, green and white on the beat, and the verse turns red/green stripes one step per note. Paste it in the same way; `beatMs` sets the speed. It needs a **micro:bit V2**, because a V1 has no speaker and its sound would come out of P0, the lights' data pin. The program's `pins.setAudioPinEnabled(false)` line keeps the music off P0 for the same reason.

**Starting from scratch with blocks:** kids can build their own with the same wiring:

1. **makecode.microbit.org** → **New Project** → **Extensions** → search **neopixel** → add it.
2. In **on start**: `set strip to NeoPixel at pin P0 with 50 leds as RGB (RGB format)`. Use the real LED count.
3. Then try `strip show color red`, `strip show rainbow from 1 to 360`, or `strip rotate pixels by 1` + `strip show` inside **forever**.

If colours look mixed up, change the format to **RGB (GRB format)**.

### Troubleshooting

| What you see | Likely cause | Fix |
| --- | --- | --- |
| Nothing lights | No 5 V at the chip, or no shared ground | Check the pin 14 → + rail jumper; check all grounds meet |
| Red shows as green | Colour order | Flip `RGB_STRIP`, or the MakeCode format |
| First LED right, the rest wrong or random | Data at the wrong end, or a bad joint | Data must enter at the string's DI end; check the plug between strings |
| Flicker or random colours | Missing resistor or ground | Add the 330 Ω resistor in the data line; check grounds |
| Works, then stops when touched | Loose micro:bit connection | Bolt ring terminals to P0 and GND with M3 bolts and nuts instead of crocodile clips |
| Far end dim or orange | Voltage drop on long runs | Lower `BRIGHTNESS`, or feed power into both ends |

## Arduino tree

The tree uses an **Arduino Uno R3**, whose 5 V data output drives the strings directly, so no level shifter is needed.

**Wiring:** Uno **pin 6** → 330 Ω → string **DATA**; Uno **GND** → string **GND** (shared with the 12 V supply's −). The Uno can run from the 12 V supply through its barrel jack.

**Dial panel:** GND → GND, B → 13, A → 12, Dial Enter → 11, PWR → 10, GND → 8.

**Libraries** (Arduino IDE → Tools → Manage Libraries): **Adafruit NeoPixel**; **rc-switch** (by sui77) for the doorbell sketches.

| Sketch | What it does |
| --- | --- |
| `tree_rainbow_test` | Moving rainbow to check a string works |
| `tree_controller` | Dial panel control: PWR on/off; press the dial to change mode (ripple, solid colour, rainbow); turn it to change colour or speed |
| `ring_calibrate` | Finds where each ring of lights around the tree starts: turn the dial to each ring's first LED, press to mark it, hold PWR to save to EEPROM |
| `tree_rings` | Ring effects using the saved rings: white/red/green ripples climbing ring by ring, or rings filling red/green. Dial sets the speed (shown in the Serial Monitor) |
| `tree_ripple` | Red and green waves travelling along a white strip |
| `chime_sniffer` | Reads the 433 MHz doorbell's code (receiver DATA → pin 2) |
| `tree_ripple_chime` | Ripples plus a gold sparkle when the doorbell rings |

Set `NUM_PIXELS` in each sketch to your LED count: 50 per string, 150 for three. If red and green are swapped, change `NEO_RGB` to `NEO_GRB`.
