// White / red / green Christmas patterns for a micro:bit light station (MakeCode version).
// MakeCode: New project -> Extensions -> add "neopixel" -> switch to JavaScript -> paste all of this.
// (Switch back to Blocks afterwards if you like - it converts.)
//
// Runs by itself - no buttons needed: each pattern plays for 20 seconds, then the next.
// The micro:bit's display shows the pattern number.
//   1. Candy cane - red/white/green stripes sliding along the strip
//   2. Sparkle    - green with white and red glints; each glint lingers about a second
//   3. Comet      - a white head with red sides bouncing end to end over green
//   4. Wipe       - red floods the strip, then green, then white, over and over
//   5. Slow swap  - alternating red/green that swap places about every 1.5 s
// No strobing or whole-strip flashing (seizure safety).

// ---------------- Settings ----------------
let NUM = 150              // LEDs on your string(s): 50 per string
let STEP_MS = 57           // time per animation step: bigger = slower
let PATTERN_MS = 20000     // how long each pattern runs before the next

// RGB_RGB suits WS2811 strings. If red shows as green, change it to NeoPixelMode.RGB.
let strip = neopixel.create(DigitalPin.P0, NUM, NeoPixelMode.RGB_RGB)
strip.setBrightness(90)

let W = neopixel.colors(NeoPixelColors.White)
let R = neopixel.colors(NeoPixelColors.Red)
let G = neopixel.colors(NeoPixelColors.Green)
// The candy-cane stripe: this group repeats along the strip. Try [R, W] for thin red/white.
let candy = [R, R, W, W, G, G, W, W]

let PATTERNS = 5
let mode = 0
let t = 0
let patternStart = input.runningTime()

// sparkle: 20 glints that each stay lit for a while
let glintPos: number[] = []
let glintCol: number[] = []
for (let k = 0; k < 20; k++) {
    glintPos.push(randint(0, NUM - 1))
    glintCol.push(W)
}

function fill(c: number) {
    for (let i = 0; i < NUM; i++) {
        strip.setPixelColor(i, c)
    }
}

// 1: candy-cane stripes sliding along (away from the first LED)
function candyCane() {
    let n = candy.length
    let shift = n - t % n
    for (let i = 0; i < NUM; i++) {
        strip.setPixelColor(i, candy[(i + shift) % n])
    }
}

// 2: sparkle - green with lingering white and red glints; one glint moves each step
function sparkle() {
    let k = t % glintPos.length
    glintPos[k] = randint(0, NUM - 1)
    glintCol[k] = randint(0, 1) == 0 ? W : R
    fill(G)
    for (let j = 0; j < glintPos.length; j++) {
        strip.setPixelColor(glintPos[j], glintCol[j])
    }
}

// 3: comet - white head with red sides bouncing end to end over green (3 LEDs per step)
function comet() {
    let span = 2 * NUM - 2
    let p = (t * 3) % span
    if (p >= NUM) {
        p = span - p
    }
    fill(G)
    strip.setPixelColor(p, W)
    if (p > 0) {
        strip.setPixelColor(p - 1, R)
    }
    if (p < NUM - 1) {
        strip.setPixelColor(p + 1, R)
    }
}

// 4: wipe - red over white, then green over red, then white over green (5 LEDs per step)
function wipe() {
    let cycle = Math.idiv(t * 5, NUM) % 3
    let pos = (t * 5) % NUM
    let now = cycle == 0 ? R : (cycle == 1 ? G : W)
    let before = cycle == 0 ? W : (cycle == 1 ? R : G)
    for (let i = 0; i < NUM; i++) {
        strip.setPixelColor(i, i <= pos ? now : before)
    }
}

// 5: slow swap - alternating red and green that trade places every 25 steps
function slowSwap() {
    let swap = Math.idiv(t, 25) % 2
    for (let i = 0; i < NUM; i++) {
        strip.setPixelColor(i, (i + swap) % 2 == 0 ? R : G)
    }
}

basic.showNumber(mode + 1)
basic.forever(function () {
    let frameStart = input.runningTime()
    if (frameStart - patternStart > PATTERN_MS) {
        mode = (mode + 1) % PATTERNS
        t = 0
        patternStart = frameStart
        basic.showNumber(mode + 1)
    }
    if (mode == 0) {
        candyCane()
    } else if (mode == 1) {
        sparkle()
    } else if (mode == 2) {
        comet()
    } else if (mode == 3) {
        wipe()
    } else {
        slowSwap()
    }
    strip.show()
    t += 1
    basic.pause(Math.max(0, STEP_MS - (input.runningTime() - frameStart)))
})
