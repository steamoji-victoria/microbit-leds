# White / red / green Christmas patterns for a micro:bit light station.
# micro:bit MicroPython (python.microbit.org). Data on P0, through a 74AHCT125 level shifter.
#
# Runs by itself - no buttons needed: each pattern plays for PATTERN_MS, then the next.
#   1. Candy cane - red/white/green stripes sliding along the strip
#   2. Sparkle    - green with white and red glints; each glint lingers about a second
#   3. Comet      - a white head with red sides bouncing end to end over green
#   4. Wipe       - red floods the strip, then green, then white, over and over
#   5. Slow swap  - alternating red/green that swap places about every 1.5 s
# No strobing or whole-strip flashing (seizure safety).

from microbit import display, pin0, running_time, sleep
import neopixel
import random

# ---------------- Settings ----------------
NUM_LEDS = 150         # LEDs on your string(s): 50 per string
RGB_STRIP = True       # True for WS2811 strings that take RGB order; False for WS2812B (GRB)
BRIGHTNESS = 90        # 0-255; lower it to save power
STEP_MS = 57           # time per animation step: bigger = slower
PATTERN_MS = 20000     # how long each pattern runs before the next


def colour(r, g, b):
    """Scale by BRIGHTNESS and put the bytes in the order the strip expects.
    The micro:bit sends each pixel as (G, R, B), so an RGB strip needs red and green swapped."""
    r, g, b = r * BRIGHTNESS // 255, g * BRIGHTNESS // 255, b * BRIGHTNESS // 255
    return (g, r, b) if RGB_STRIP else (r, g, b)


W = colour(255, 255, 255)
R = colour(255, 0, 0)
G = colour(0, 255, 0)

# The candy-cane stripe: this group of colours repeats along the strip and slides each step.
# Change it to change the stripes, e.g. [R, W] for thin red/white.
CANDY = [R, R, W, W, G, G, W, W]

np = neopixel.NeoPixel(pin0, NUM_LEDS)
glints = []            # sparkle: [position, colour] pairs


def fill(c):
    for i in range(NUM_LEDS):
        np[i] = c


def candy_cane(t):
    n = len(CANDY)
    shift = n - t % n
    for i in range(NUM_LEDS):
        np[i] = CANDY[(i + shift) % n]


def sparkle(t):
    if not glints:
        for _ in range(20):
            glints.append([random.randint(0, NUM_LEDS - 1), W])
    g = glints[t % len(glints)]            # replace one glint per step
    g[0] = random.randint(0, NUM_LEDS - 1)
    g[1] = W if random.randint(0, 1) == 0 else R
    fill(G)
    for pos, c in glints:
        np[pos] = c


def comet(t):
    span = 2 * NUM_LEDS - 2
    p = (t * 3) % span                     # 3 LEDs per step
    if p >= NUM_LEDS:
        p = span - p
    fill(G)
    np[p] = W
    if p > 0:
        np[p - 1] = R
    if p < NUM_LEDS - 1:
        np[p + 1] = R


def wipe(t):
    cycle = (t * 5 // NUM_LEDS) % 3        # 5 LEDs per step
    pos = (t * 5) % NUM_LEDS
    now, before = [(R, W), (G, R), (W, G)][cycle]
    for i in range(NUM_LEDS):
        np[i] = now if i <= pos else before


def slow_swap(t):
    swap = (t // 25) % 2
    for i in range(NUM_LEDS):
        np[i] = R if (i + swap) % 2 == 0 else G


PATTERNS = [candy_cane, sparkle, comet, wipe, slow_swap]

mode = 0
t = 0
pattern_start = running_time()
display.show(str(mode + 1))
while True:
    frame_start = running_time()
    if frame_start - pattern_start > PATTERN_MS:
        mode = (mode + 1) % len(PATTERNS)
        t = 0
        pattern_start = frame_start
        display.show(str(mode + 1))
    PATTERNS[mode](t)
    np.show()
    t += 1
    sleep(max(0, STEP_MS - (running_time() - frame_start)))
