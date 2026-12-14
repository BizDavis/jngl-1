# JNGL-1 manual

v0.9.2 beta · BOMB82 · [Play it in your browser](https://bizdavis.github.io/jngl-1/)

## Welcome

JNGL-1 turns your M-VAVE FM-1 into a jungle, drum & bass and rave synth. It started as a love letter to the Synapse Junglist plug-in from 2005: two oscillators, a filter with a stereo split, pitch dives, a chorus that makes everything wide, and bass that sits in your chest. Then it grew. It now has an arpeggiator, chord memory, tempo-synced delay and LFO, a reverb, a lo-fi crusher and 85 sounds ready to go.

This manual assumes you know your way around a synth. If you know what a filter envelope does, you're set. It won't explain subtractive synthesis; it'll tell you where things are and the tricks worth knowing.

This is a **beta (v0.9.2)**. It runs in the simulator and the browser emulator every day, but it is still being tested on real hardware. Back up your FM-1 before you install, and tell us what breaks.

Two ways in:

- **Try it in your browser first.** The emulator on the website runs the exact same code as the hardware. No install, no FM-1 needed.
- **Put it on your FM-1.** The next section covers it. Going back to the stock firmware is always possible.

## Installing and switching on

### Install

The easy way is the web installer on the JNGL-1 site. It works in Chrome or Edge on a computer:

1. Back up anything on your FM-1 you want to keep.
2. Connect the FM-1 over USB and switch it on.
3. Open the installer page, click Install and let it finish. Don't unplug it halfway.

If you'd rather use the command line, download `jngl1-0.9.2-beta.fwsc` from the GitHub release and run fm1-base's installer:

```
pip3 install mido python-rtmidi
python3 fm1-base/tools/fm1_install.py jngl1-0.9.2-beta.fwsc
```

To go back to the stock firmware, follow the recovery steps in fm1-base's README. Its installer puts the M-VAVE image back.

### First boot

You'll get a short boot sequence, then a screen asking **TUTORIAL?**. Press **EDIT** for the six-step tour, or **HOME** to go straight to playing. The tour takes about two minutes and covers keys, presets, knobs, pages, the arp and saving. It's worth doing once.

You can get back to the tour any time: hold **HOME** for 2 seconds, or go to the ABOUT page and press **EDIT** three times.

## Getting around

Everything happens on pages. Each page has four knobs, and **K1 to K4** (the row of four knobs at the top right) turn them. Press **EDIT** and the page flips to its ALT layer, with four more knobs. The EDIT light tells you which layer you're on.

The screen shows the preset at the top, the four knobs with their values in the middle, and a picture of what the page is doing below: the waveform, the filter curve, the envelope shape, the arp steps. Turn a knob and its value pops up big in the corner. A `*` next to the preset name means you've changed it and haven't saved.

### The page buttons

Press a button to jump to its page. Press it again to move to the next page in its group.

| Button | Pages |
| --- | --- |
| SEL | OSC 1 ↔ OSC 2 |
| ENV | AMP ENV ↔ FILT ENV |
| LFO | LFO/GLIDE → PITCH DN → PITCH UP |
| HOME | FILTER |
| FX | CHORUS → DELAY → REVERB → LO-FI → BASS FX → OUT FILTER |
| GLO | MASTER ↔ ABOUT |
| ARP | Turns the arpeggiator on or off and opens its page |
| SEQ | Chord memory and the CHORD page |

The **SELECT** knob also steps through every page in order, if you'd rather scroll.

### The other controls

| Control | What it does |
| --- | --- |
| PRESET | Browse the sounds |
| ALGO | Pick the oscillator wave and show it big (OSC 2's wave when you're on the OSC 2 page) |
| PLAY | HOLD: notes keep sounding after you let go, like a sustain pedal |
| REC | Change the screen theme |
| OCT− / OCT+ | Move the keyboard down or up, two octaves each way |
| SAVE | Save the current sound (see Presets) |

## Shaping the sound

The signal runs: two oscillators (plus a sub) → filter → amp, with two envelopes, an LFO and two pitch envelopes moving things around. Here's what each page does and what's worth playing with.

### OSC 1 and OSC 2 (SEL)

Each oscillator has **COARSE** (±24 semitones), **FINE** (±50 cents) and **SAT**, a saturator that goes from a little warmth to a square-ish grind. Pick the wave with the **ALGO** knob: 32 waves in five families, from the classic saw, square, triangle and sine through live ones (supersaw, PWM, noise), musical tables (organ, bell, vowels), shapes and a "diabolical" set of folded and broken sounds.

- OSC 1's **RM/FM** knob blends in OSC 2 as ring mod or FM. Choose which with **MODE** on the ALT layer.
- OSC 2 has a **DECAY**, so it can be a short blip on top of a held tone (a classic stab trick), and a **LEVEL** on its ALT layer.
- **SUB** and **SUBWAV** on OSC 1's ALT layer add a square or sine one or two octaves down. Turn it up on a reese and it suddenly has a floor.

### FILTER (HOME)

**CUTOFF**, **RESO** and **ENVAMT** do what you'd expect. **SEP** is the Junglist trick: it splits the filter into a left and a right one, pulled apart in pitch, so a mono bass opens into a wide, moving stereo sound. Try it on a reese with some resonance.

On the ALT layer:

- **TYPE**: LP, HP, BP, NOTCH, LP24 (a steeper four-pole low-pass), or VOWEL, where the cutoff walks through A-E-I-O-U. Put an LFO or the envelope on VOWEL and it talks.
- **KBTRK**: how far the cutoff follows the keys.
- **INVERT**: flips the filter envelope, so it closes instead of opening.
- **DRIVE**: pushes the oscillators into the filter. A little thickens, a lot snarls.

### AMP ENV and FILT ENV (ENV)

Standard ADSR, from 1 ms to 10 seconds. **PERC** on the AMP ENV's ALT layer makes the envelope ignore the key length and just play attack-decay, which is great for plucks and stabs. **VELO** on FILT ENV's ALT layer makes harder hits open the filter more.

### LFO/GLIDE (LFO)

**RATE**, **AMT** (depth), **DELAY** (how long it takes to fade in) and **GLIDE** (portamento). On the ALT layer: **WAVE** (sine, triangle, saw, square, sample & hold), **DEST** (filter, pitch, amp, filter + pitch, or all three), **SYNC** and **RETRIG**.

SYNC is the one for wobbles. Set it to anything but FREE and the LFO runs in note values instead of Hz: 4 bars down to 1/32, with dotted and triplet options. It follows the tempo, including MIDI clock. While synced, the RATE knob steps through the note values, so you can keep your hand on K1 and play it. With RETRIG off, the LFO stays locked to the bar. With RETRIG on, every note starts it from the top.

The mod wheel (CC1 over MIDI) adds LFO depth.

### PITCH DN and PITCH UP (LFO, pressed again)

Two pitch envelopes: one dives down, one rises up. Each has an amount (up to 48 semitones), a delay before it kicks in, how fast it moves, and a **REL** that bends the note as you let go. Fast PITCH DN on a sine is an 808-style drop. A slow one on a hoover is that dive you know from every 1992 record.

## Playing

### Voices

JNGL-1 has four voices. On the MASTER page's ALT layer, **VOICE** picks how they're used:

- **MONO**: one note at a time, last note wins. Hold one key and tap another for legato with glide. This is the default, and it's what most basses want.
- **POLY**: up to four notes.
- **UNI**: all four voices stacked and detuned on one note, spread across the stereo field. **UNIDET** sets how far apart. Instant hoover.

**BEND** sets the pitch-bend range for incoming MIDI.

### HOLD

**PLAY** is a hold switch. Turn it on and notes keep sounding after you let go, until you turn it off. With the arp running, it holds the pattern.

### Chord memory (SEQ)

This one's for stabs. Hold a chord on the keys and press **SEQ**. The lowest note becomes the root, and up to three notes above it are memorised. From then on, every key plays that whole chord, shifted to that key. One finger, full stab.

- **SEQ** with no keys held turns the chord on or off.
- The CHORD page shows the chord on a little keyboard. **NOTE 2** to **NOTE 4** let you set each interval by hand, up to two octaves above the root.
- While a chord is on, the synth plays in POLY. The bottom of the screen says CHORD.
- The chord is saved with the preset.
- With the arp on, every arp step plays the chord.

Try a minor 7th (root, +3, +7, +10) on a dub chord preset with some delay. Play it on the off-beats.

### Arpeggiator (ARP)

Press **ARP** to turn it on. Hold some notes and it plays them in order. On the ARP page:

| Knob | Main layer | ALT layer |
| --- | --- | --- |
| K1 | MODE: up, down, up/down, as played, random, or CHORD (all notes together, retriggered) | TEMPO: 60 to 200 BPM |
| K2 | SPEED: 1/4 to 1/32, with triplets | SWING |
| K3 | GATE: how long each step sounds | LATCH: keeps playing after you let go, until you play a new chord |
| K4 | OCTAVE: spread over 1 to 4 octaves | ARP on or off |

Arp settings are saved with the preset. The tempo isn't: it stays where you set it when you change sounds, so you can browse presets without the groove jumping around.

### Tempo and MIDI clock

One tempo drives the arp, the delay and the synced LFO. It's the TEMPO on the ARP page, unless MIDI clock is coming in.

Send MIDI clock over USB, the TRS MIDI jack (from an SP-404, say) or Bluetooth, and JNGL-1 follows it. The bottom of the screen says SYNC and the ARP page shows the incoming BPM. A MIDI Start puts the arp back on the downbeat. If the clock stops, JNGL-1 keeps going at the last tempo for half a second, then goes back to its own.

## Effects and master

Press **FX** to step through the effect pages. They run in this order: filter → LO-FI → CHORUS → DELAY → REVERB → BASS FX → OUT FILTER → MASTER. Delay and reverb are sends, so a MIX of 0 means off, and the delay feeds into the reverb.

### CHORUS

The Junglist chorus, and half the sound of the original plug-in. **AMT**, **DELAY**, **MOD** (depth) and **RATE**. On the ALT layer, **SPREAD** sets the stereo width, **LOW** and **HIGH** set which frequencies get chorused (keep the sub out of it), and **FEEDBK** takes it toward a flanger.

### DELAY

**TYPE** is STEREO, PING (ping-pong) or DUB. **TIME** is a note value from 1/16 to 1/2, with dotted and triplet options, locked to the tempo. **FEEDBK** goes past 100%, so on DUB it'll run away and self-oscillate if you let it. Change TIME while it's ringing and the pitch bends like a real tape echo. ALT layer: **TONE** (darker or brighter repeats) and **WOW** (tape wobble).

### REVERB

**TYPE** is ROOM, PLATE, HALL or SPACE, then **DECAY**, **DAMP** and **MIX**. ALT layer: **PREDLY** (gap before the reverb starts) and **LOCUT** (keeps the low end out of the reverb, so your bass stays tight).

### LO-FI

**BITS** (16 down to 2), **RATE** (44.1 kHz down to 1 kHz), **DRIVE** and **MIX**. A bit of RATE reduction on a pad gets you that sampler-from-1994 sound.

### BASS FX

Splits off the low end below **FREQ** and treats it on its own: **AMT** boosts it, **SAT** saturates it, and **SPREAD** widens everything above it while the low end stays mono. This is how you get a bass that's big on a sound system and still works on a phone.

### OUT FILTER

A performance filter on the whole output. **TYPE** is OFF, LPF, HPF, BPF or VOWEL, then **CUTOFF** and **RESO**. K4 changes with the type: LOW END on LPF, AIR on HPF, WIDTH on BPF, SHAPE (the vowel) on VOWEL. It stays where you leave it when you change presets, so you can ride it like a DJ filter.

### MASTER (GLO)

**DIST** (overall distortion), **LOW** and **HIGH** shelving EQ (±12 dB), and **LEVEL**. On the ALT layer, next to VOICE, BEND and UNIDET, **CEIL** sets the output limiter's ceiling. The limiter is always on, so hot patches won't clip.

## Presets

### Browsing

Turn **PRESET** and a list pops up. There are 85 factory sounds (P01 to P85) in ten families: bass, reese, hoover, stab, lead, pad, keys, minimal, arp and FX. After them comes INIT, a plain starting point, then your 32 user slots (U01 to U32). The category shows in the top left of the screen.

A good tour: the JUNGLE SUB and RAGGA SUB basses, any of the reeses with SEP turned up, the hoovers in UNI mode, DUB CHORD with the delay on DUB, and CHORD ARP with MIDI clock running.

### Saving

1. Press **SAVE**. Pick a user slot with the PRESET knob.
2. Press **SAVE** again to name it. **ALGO** or **K2 to K4** pick the letter, **K1** moves the cursor, **OCT−** deletes.
3. Press **SAVE** a third time to store it.

**HOME** cancels at any step. Your settings for octave and screen theme save themselves a few seconds after you change them.

### On a computer

Your sounds aren't stuck in the box. Over USB, the FM-1 shows its user slots to a computer as files.

- **The companion page** on the JNGL-1 site (Chrome or Edge) lets you back up all your slots, restore them, and swap single sounds.
- **The browser emulator** has a Your presets panel. Anything you save there can be downloaded as a file and loaded onto real hardware, and the other way round.

Presets are `.jngp` files (small, binary) or `.json` (readable). Both carry the name, the category and every setting.

## MIDI, themes and the rest

### MIDI

JNGL-1 speaks MIDI over USB, the TRS jack and Bluetooth, in and out.

- **In**: notes with velocity, pitch bend, mod wheel (CC1, adds LFO depth), sustain (CC64), program change (picks a preset), all-notes-off, and MIDI clock.
- **Every setting has its own CC**, so you can automate anything from a DAW or a controller. The full list is in `docs/MIDI.md` in the repo.
- **Out**: the FM-1's own keys, so you can play other gear from it.

Over USB the FM-1 also shows up as an audio interface, so you can record it straight into your computer.

### Screen themes

Press **REC** to cycle the look: 2097 (the default), SYNAPSE, TRACKER, LOREZ (white on black) and JNGL-ST (black on white). It remembers your choice.

### ABOUT

Press **GLO** twice for the credits. There's something else hiding on that page too. Try **REC** three times.

### If something's off

| Problem | Try this |
| --- | --- |
| No sound | Check MASTER LEVEL and the MASTER knob. Turn the OUT FILTER off, in case it's closed down. |
| A note won't stop | Turn HOLD (PLAY) off. Over MIDI, send all-notes-off. |
| Arp keeps going after I let go | LATCH is on (ARP page, ALT layer), or HOLD is on. |
| Every key plays a chord | Chord memory is on. Press SEQ with no keys held. |
| Tempo jumps around | Something is sending MIDI clock. The footer says SYNC when it's following it. |
| The wobble doesn't line up | Set LFO SYNC to a note value and turn RETRIG off. |

Found a bug? Open an issue on the GitHub repo. In the browser emulator, **Copy session** grabs exactly what you played, which makes bugs much easier to track down.

### Credits

Designed by BOMB82 in Montréal. Built on [fm1-base](https://github.com/charlesvestal/fm1-base) by Charles Vestal, which builds on Felucca's board support for the FM-1. Inspired by the Synapse Junglist plug-in (2005). Big up everyone still making jungle.
