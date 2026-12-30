# Red test - lights every LED red, to check the wiring.
# micro:bit MicroPython (python.microbit.org). Data on P0.

from microbit import display, Image, pin0
import neopixel

NUM_LEDS = 150         # LEDs on your string(s): 50 per string
RGB_STRIP = True       # True for WS2811 strings that take RGB order; False for WS2812B (GRB)
BRIGHTNESS = 60        # 0-255


def colour(r, g, b):
    """Scale by BRIGHTNESS and put the bytes in the order the strip expects.
    The micro:bit sends each pixel as (G, R, B), so an RGB strip needs red and green swapped."""
    r, g, b = r * BRIGHTNESS // 255, g * BRIGHTNESS // 255, b * BRIGHTNESS // 255
    return (g, r, b) if RGB_STRIP else (r, g, b)


np = neopixel.NeoPixel(pin0, NUM_LEDS)
red = colour(255, 0, 0)
for i in range(NUM_LEDS):
    np[i] = red
np.show()
display.show(Image.HAPPY)
