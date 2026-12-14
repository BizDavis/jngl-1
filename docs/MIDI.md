# JNGL-1 MIDI and parameter map

K1-K4 edit the 4 parameters of the page; EDIT shows the ALT layer. Every parameter also has a fixed MIDI CC (0-127 = the full range). CC1 adds LFO depth, CC64 is sustain.

| Page | Layer | Knob | Param | Range | Default | CC |
|---|---|---|---|---|---|---|
| OSC 1 | main | 1 | COARSE | -24ST .. +24ST | 0ST | 3 |
| OSC 1 | main | 2 | FINE | -50C .. +50C | 0C | 9 |
| OSC 1 | main | 3 | SAT | 0% .. 100% | 0% | 14 |
| OSC 1 | main | 4 | RM/FM | 0% .. 100% | 0% | 15 |
| OSC 1 | ALT | 1 | WAVE | SAW .. MANGLE | SAW | 16 |
| OSC 1 | ALT | 2 | MODE | RING .. FM | RING | 17 |
| OSC 1 | ALT | 3 | SUB | 0% .. 100% | 0% | 95 |
| OSC 1 | ALT | 4 | SUBWAV | SQR -1 .. SIN -2 | SQR -1 | 12 |
| OSC 2 | main | 1 | COARSE | -24ST .. +24ST | 0ST | 18 |
| OSC 2 | main | 2 | FINE | -50C .. +50C | +7C | 19 |
| OSC 2 | main | 3 | SAT | 0% .. 100% | 0% | 20 |
| OSC 2 | main | 4 | DECAY | 20MS .. HOLD | HOLD | 21 |
| OSC 2 | ALT | 1 | WAVE | SAW .. MANGLE | SAW | 22 |
| OSC 2 | ALT | 2 | LEVEL | 0% .. 100% | 50% | 23 |
| LFO/GLIDE | main | 1 | RATE | 0.05HZ .. 30HZ | 4.00HZ | 24 |
| LFO/GLIDE | main | 2 | AMT | 0% .. 100% | 0% | 25 |
| LFO/GLIDE | main | 3 | DELAY | OFF .. 3.00S | OFF | 26 |
| LFO/GLIDE | main | 4 | GLIDE | OFF .. 1.00S | OFF | 27 |
| LFO/GLIDE | ALT | 1 | WAVE | SIN .. S+H | SIN | 28 |
| LFO/GLIDE | ALT | 2 | DEST | FILT .. ALL | FILT | 29 |
| LFO/GLIDE | ALT | 3 | SYNC | FREE .. 1/32 | FREE | 93 |
| LFO/GLIDE | ALT | 4 | RETRIG | OFF .. ON | OFF | 94 |
| FILTER | main | 1 | CUTOFF | 20HZ .. 18.0K | 4.62K | 30 |
| FILTER | main | 2 | RESO | 0% .. 100% | 0% | 31 |
| FILTER | main | 3 | ENVAMT | 0% .. 100% | 0% | 70 |
| FILTER | main | 4 | SEP | 0% .. 100% | 0% | 71 |
| FILTER | ALT | 1 | TYPE | LP .. VOWEL | LP | 72 |
| FILTER | ALT | 2 | KBTRK | 0% .. 100% | 0% | 73 |
| FILTER | ALT | 3 | INVERT | OFF .. ON | OFF | 74 |
| FILTER | ALT | 4 | DRIVE | 0% .. 100% | 0% | 13 |
| AMP ENV | main | 1 | ATK | 1.0MS .. 10.00S | 1.0MS | 75 |
| AMP ENV | main | 2 | DECAY | 1.0MS .. 10.00S | 299MS | 76 |
| AMP ENV | main | 3 | SUS | 0% .. 100% | 100% | 77 |
| AMP ENV | main | 4 | REL | 1.0MS .. 10.00S | 150MS | 78 |
| AMP ENV | ALT | 1 | PERC | OFF .. ON | OFF | 79 |
| FILT ENV | main | 1 | ATK | 1.0MS .. 10.00S | 1.0MS | 80 |
| FILT ENV | main | 2 | DECAY | 1.0MS .. 10.00S | 299MS | 81 |
| FILT ENV | main | 3 | SUS | 0% .. 100% | 0% | 82 |
| FILT ENV | main | 4 | REL | 1.0MS .. 10.00S | 150MS | 83 |
| FILT ENV | ALT | 1 | VELO | 0% .. 100% | 0% | 2 |
| PITCH DN | main | 1 | AMT | 0ST .. 48ST | 0ST | 84 |
| PITCH DN | main | 2 | DELAY | OFF .. 1.00S | OFF | 85 |
| PITCH DN | main | 3 | DECAY | 5.0MS .. 5.00S | 100MS | 86 |
| PITCH DN | main | 4 | REL | 0ST .. 24ST | 0ST | 87 |
| PITCH UP | main | 1 | AMT | 0ST .. 48ST | 0ST | 88 |
| PITCH UP | main | 2 | DELAY | OFF .. 1.00S | OFF | 89 |
| PITCH UP | main | 3 | DECAY | 5.0MS .. 5.00S | 100MS | 90 |
| PITCH UP | main | 4 | REL | 0ST .. 24ST | 0ST | 102 |
| CHORUS | main | 1 | AMT | 0% .. 100% | 0% | 103 |
| CHORUS | main | 2 | DELAY | 1.0MS .. 20MS | 7.0MS | 104 |
| CHORUS | main | 3 | MOD | 0% .. 100% | 40% | 105 |
| CHORUS | main | 4 | RATE | 0.05HZ .. 5.00HZ | 0.60HZ | 106 |
| CHORUS | ALT | 1 | SPREAD | 0% .. 100% | 50% | 107 |
| CHORUS | ALT | 2 | LOW | 20HZ .. 1000HZ | 150HZ | 108 |
| CHORUS | ALT | 3 | HIGH | 1.00K .. 20.0K | 8.00K | 109 |
| CHORUS | ALT | 4 | FEEDBK | 0% .. 90% | 0% | 110 |
| BASS FX | main | 1 | AMT | 0% .. 100% | 0% | 111 |
| BASS FX | main | 2 | SAT | 0% .. 100% | 0% | 112 |
| BASS FX | main | 3 | FREQ | 40HZ .. 400HZ | 120HZ | 113 |
| BASS FX | main | 4 | SPREAD | 0% .. 200% | 100% | 114 |
| MASTER | main | 1 | DIST | 0% .. 100% | 0% | 115 |
| MASTER | main | 2 | LOW | -12.0DB .. +12.0DB | 0.0DB | 116 |
| MASTER | main | 3 | HIGH | -12.0DB .. +12.0DB | 0.0DB | 117 |
| MASTER | main | 4 | LEVEL | MUTE .. +6.0DB | 0.0DB | 118 |
| MASTER | ALT | 1 | VOICE | MONO .. UNI | MONO | 119 |
| MASTER | ALT | 2 | BEND | 0ST .. 12ST | 2ST | 52 |
| MASTER | ALT | 3 | UNIDET | 0% .. 100% | 30% | 53 |
| MASTER | ALT | 4 | CEIL | -12.0DB .. 0.0DB | -1.0DB | 54 |
| ARP | main | 1 | MODE | UP .. CHORD | UP | 55 |
| ARP | main | 2 | SPEED | 1/4 .. 1/32 | 1/16 | 56 |
| ARP | main | 3 | GATE | 5% .. 100% | 50% | 57 |
| ARP | main | 4 | OCTAVE | 1 OCT .. 4 OCT | 1 OCT | 58 |
| ARP | ALT | 1 | TEMPO | 60 BPM .. 200 BPM | 170 BPM | 59 |
| ARP | ALT | 2 | SWING | 50% .. 75% | 50% | 60 |
| ARP | ALT | 3 | LATCH | OFF .. ON | OFF | 61 |
| ARP | ALT | 4 | ARP | OFF .. ON | OFF | 62 |
| DELAY | main | 1 | TYPE | STEREO .. DUB | STEREO | 63 |
| DELAY | main | 2 | TIME | 1/16 .. 1/2 | 1/8D | 35 |
| DELAY | main | 3 | FEEDBK | 0% .. 110% | 44% | 36 |
| DELAY | main | 4 | MIX | 0% .. 100% | 0% | 37 |
| DELAY | ALT | 1 | TONE | 0% .. 100% | 60% | 38 |
| DELAY | ALT | 2 | WOW | 0% .. 100% | 0% | 39 |
| REVERB | main | 1 | TYPE | ROOM .. SPACE | HALL | 40 |
| REVERB | main | 2 | DECAY | 0% .. 100% | 50% | 41 |
| REVERB | main | 3 | DAMP | 0% .. 100% | 40% | 42 |
| REVERB | main | 4 | MIX | 0% .. 100% | 0% | 43 |
| REVERB | ALT | 1 | PREDLY | OFF .. 100MS | 10MS | 44 |
| REVERB | ALT | 2 | LOCUT | 20HZ .. 1000HZ | 141HZ | 45 |
| LO-FI | main | 1 | BITS | 2 BIT .. 16 BIT | 16 BIT | 46 |
| LO-FI | main | 2 | RATE | 1.00K .. 44.1K | 44.1K | 47 |
| LO-FI | main | 3 | DRIVE | 0% .. 100% | 0% | 48 |
| LO-FI | main | 4 | MIX | 0% .. 100% | 0% | 49 |
| OUT FILTER | main | 1 | TYPE | OFF .. VOWEL | OFF | 50 |
| OUT FILTER | main | 2 | CUTOFF | 30HZ .. 18.0K | 3.64K | 51 |
| OUT FILTER | main | 3 | RESO | 0% .. 100% | 20% | 91 |
| OUT FILTER | main | 4 | MOD | 0% .. 100% | 0% | 92 |
| CHORD | main | 1 | CHORD | OFF .. ON | OFF | 4 |
| CHORD | main | 2 | NOTE 2 | - .. +24 2OCT | - | 5 |
| CHORD | main | 3 | NOTE 3 | - .. +24 2OCT | - | 8 |
| CHORD | main | 4 | NOTE 4 | - .. +24 2OCT | - | 33 |

## Factory presets

| # | Category | Name |
|---|---|---|
| P01 | BASS | JUNGLE SUB |
| P02 | BASS | 808 BOOM |
| P03 | BASS | RAGGA SUB |
| P04 | BASS | DEEP SUB |
| P05 | BASS | DREAD BASS |
| P06 | BASS | STEPPA |
| P07 | BASS | DUBPLATE |
| P08 | BASS | GLIDE SUB |
| P09 | BASS | BOOMBOX |
| P10 | BASS | WOBBLE |
| P11 | BASS | VOWEL BASS |
| P12 | BASS | CRUSHED SUB |
| P13 | BASS | HALF SINE |
| P14 | BASS | DUB PLUCK |
| P15 | REESE | REESE |
| P16 | REESE | TECH REESE |
| P17 | REESE | DARK REESE |
| P18 | REESE | GROWLER |
| P19 | REESE | REESE STAB |
| P20 | REESE | PWM REESE |
| P21 | REESE | NEUROFUNK |
| P22 | REESE | LP24 REESE |
| P23 | HOOVER | HOOVER |
| P24 | HOOVER | MENTASM |
| P25 | HOOVER | DOMINATOR |
| P26 | HOOVER | MONO HOOVER |
| P27 | HOOVER | BLADE |
| P28 | HOOVER | SCREAMER |
| P29 | STAB | RAVE STAB |
| P30 | STAB | ORGAN STAB |
| P31 | STAB | MINOR STAB |
| P32 | STAB | HARDCORE |
| P33 | STAB | DUB CHORD |
| P34 | STAB | CZ STAB |
| P35 | STAB | TECHSTEP HIT |
| P36 | STAB | PIANO STAB |
| P37 | STAB | DUB SKANK |
| P38 | STAB | LOFI STAB |
| P39 | LEAD | PLUCKED LEAD |
| P40 | LEAD | ACID LINE |
| P41 | LEAD | SQUELCH |
| P42 | LEAD | VOX LEAD |
| P43 | LEAD | SYNC LEAD |
| P44 | LEAD | SINE LEAD |
| P45 | LEAD | SUPER RAVE |
| P46 | LEAD | SAW LEAD |
| P47 | LEAD | WAH LEAD |
| P48 | PAD | LUSH PAD |
| P49 | PAD | ATMOSPHERE |
| P50 | PAD | STRINGS 97 |
| P51 | PAD | INTELLIGENT |
| P52 | PAD | SPACE PAD |
| P53 | PAD | DARK PAD |
| P54 | PAD | VOX PAD |
| P55 | PAD | GLASS PAD |
| P56 | PAD | CATHEDRAL |
| P57 | KEYS | FM BELL |
| P58 | KEYS | E-PIANO |
| P59 | KEYS | MARIMBA |
| P60 | KEYS | CRYSTAL |
| P61 | KEYS | ORGAN |
| P62 | MINIMAL | PING |
| P63 | MINIMAL | RIM TICK |
| P64 | MINIMAL | SONAR |
| P65 | MINIMAL | HOLLOW DRONE |
| P66 | MINIMAL | TENSION |
| P67 | MINIMAL | GHOST TONE |
| P68 | MINIMAL | MINIMAL SUB |
| P69 | MINIMAL | SAMURAI |
| P70 | MINIMAL | SPACE ECHO |
| P71 | ARP | RAVE ARP |
| P72 | ARP | DREAM ARP |
| P73 | ARP | ACID ARP |
| P74 | ARP | CHORD ARP |
| P75 | ARP | BLIPS |
| P76 | ARP | TRIPLETS |
| P77 | FX | DUB SIREN |
| P78 | FX | AIR RAID |
| P79 | FX | LASER ZAP |
| P80 | FX | RISER |
| P81 | FX | DIABOLIK |
| P82 | FX | GLITCH BOX |
| P83 | FX | WIND |
| P84 | FX | 666 |
| P85 | INIT | INIT |
