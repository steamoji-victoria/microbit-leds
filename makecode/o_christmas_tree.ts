// O Christmas Tree - the lights change in time with the music (micro:bit V2, MakeCode).
// MakeCode: New project -> Extensions -> add "neopixel" -> switch to JavaScript -> paste all of this.
// (Switch back to Blocks afterwards if you like - it converts.)
//
// The tune plays on the micro:bit V2's built-in speaker. The chorus switches the whole tree
// between red, green and white on the beat; the verse turns red/green stripes one step per note.
// Change beatMs below to play faster or slower.

// The higher middle section
function verse () {
    basic.pause(beatMs / 2)
    Stripes()
    playNote(C5, 0.5)
    strip.rotate(1)
    playNote(C5, 0.5)
    strip.rotate(1)
    playNote(A4, 0.5)
    strip.rotate(1)
    playNote(D5, 1.5)
    strip.rotate(1)
    playNote(C5, 0.5)
    strip.rotate(1)
    playNote(C5, 0.5)
    strip.rotate(1)
    playNote(Bb4, 0.5)
    strip.rotate(1)
    playNote(Bb4, 1.5)
    strip.rotate(1)
    playNote(Bb4, 0.5)
    strip.rotate(1)
    playNote(Bb4, 0.5)
    strip.rotate(1)
    playNote(G4, 0.5)
    strip.rotate(1)
    playNote(C5, 1.5)
    strip.rotate(1)
    playNote(Bb4, 0.5)
    strip.rotate(1)
    playNote(Bb4, 0.5)
    strip.rotate(1)
    playNote(A4, 0.5)
    strip.rotate(1)
    playNote(A4, 1)
}
// "O Christmas tree, O Christmas tree..."
function chorus () {
    playNote(C4, 1)
    strip.showColor(neopixel.colors(NeoPixelColors.Red))
    playNote(F4, 0.75)
    playNote(F4, 0.25)
    playNote(F4, 1)
    strip.showColor(neopixel.colors(NeoPixelColors.Green))
    playNote(G4, 1)
    strip.showColor(neopixel.colors(NeoPixelColors.White))
    playNote(A4, 0.25)
    playNote(A4, 1.5)
    playNote(A4, 0.5)
    playNote(G4, 0.5)
    playNote(A4, 0.5)
    strip.showColor(neopixel.colors(NeoPixelColors.Red))
    playNote(Bb4, 1)
    strip.showColor(neopixel.colors(NeoPixelColors.Green))
    playNote(E4, 1)
    strip.showColor(neopixel.colors(NeoPixelColors.Red))
    playNote(G4, 1)
    strip.showColor(neopixel.colors(NeoPixelColors.Green))
    playNote(F4, 1)
}
// Plays a note, with a tiny gap so repeated notes sound separate.
// It also shows any change waiting on the strip (stripes, a rotate), so the lights move with each note.
function playNote (freq: number, beats: number) {
    strip.show()
    total = beats * beatMs
    music.playTone(freq, total - 40)
    basic.pause(40)
}
function Stripes () {
    for (let index = 0; index <= 150; index++) {
        strip.setPixelColor(index, neopixel.colors(NeoPixelColors.Red))
        strip.setPixelColor(index + 1, neopixel.colors(NeoPixelColors.Green))
        index += 2
    }
}
let total = 0
let beatMs = 0
let D5 = 0
let C5 = 0
let Bb4 = 0
let A4 = 0
let G4 = 0
let F4 = 0
let E4 = 0
let C4 = 0
let strip: neopixel.Strip = null
// Music normally comes out of pin P0 as well as the speaker - but P0 is the lights' data
// wire, so the tones would scramble the colours. This keeps the music on the speaker only.
pins.setAudioPinEnabled(false)
let LEDCOUNT = 150
strip = neopixel.create(DigitalPin.P0, LEDCOUNT, NeoPixelMode.RGB_RGB)
strip.showColor(neopixel.colors(NeoPixelColors.Red))
Stripes()
// O Christmas Tree (traditional) - key of F, 3/4 time
C4 = 262
E4 = 330
F4 = 349
G4 = 392
A4 = 440
Bb4 = 466
C5 = 523
D5 = 587
// length of one beat in milliseconds: smaller = faster
beatMs = 600
basic.forever(function () {
    strip.rotate(1)
    strip.show()
    basic.pause(100)
    Stripes()
    chorus()
    chorus()
    verse()
})
