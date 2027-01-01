# PDAEmu Core

The source of the emulator inside [PDAEmu](https://apps.sdmail.net/PDAEmu-Features-Page), an app that runs
the software of a Psion Series 7, netBook, Series 5mx, Revo, Series 3mx or Siena on a Mac, iPhone or iPad.

It's a **modified version** of **Psion Web Emulator by Joe Haines — https://joehaines.com/psion**, copied from
https://github.com/joehaines/psionEmulators at commit `774e230e8f9e9c4cf188b164910f6bb8d54609c6`.
Please don't report problems with PDAEmu to that project.

This is the complete core that's in the app, including every file under the Mozilla Public License 2.0 as
PDAEmu uses it. Each release of the app has a tag here, such as `1.0-25` for version 1.0 (25). The rest of
the app isn't here.

**No ROM is included**, and none can be supplied. Psion's ROMs are copyrighted.

- `Sources/CPsion/core/`: Joe Haines's emulator core, only the files these six machines need.
- `Sources/CPsion/psion_bridge.cpp`, `include/`: a small C interface for Swift, by Stewart Dunn.
- `Sources/CPsion/rom_code.h`: finds parts of EPOC in a ROM, whichever version it is, by Stewart Dunn.

`swift build` builds it as a Swift package, with Xcode's command line tools.

## Changes to `core/`

| File | Change |
| --- | --- |
| `sa1100_defs.h` | CPU clock is 132.7104 MHz, was 221.184 MHz |
| `sa1100.cpp` | Key presses are no longer written to the log for the Series 7 ROM |
| `sa1100.h` | Key releases are no longer delayed by 100 ms |
| `sa1100.h` | RAM can be copied out, and a new machine can soft-reset from it |
| `sa1100.cpp` | Series 7 millisecond timers (OSMR2) keep real time, so the kick that worked around them is off |
| `sa1100.cpp` | A Series 7 card is signalled once, until the kernel acknowledges it, and a reading of the touch screen that finishes meanwhile is not lost |
| `sa1100.cpp` | The Series 7 kernel sees that a card is ready |
| `audio_codec.h`, `sa1100.cpp` | The Series 7's recording FIFO is 12 deep, was 16, and gains one sample at a time, was all at once. It overflowed EPOC's interrupt stack and crashed it |
| `audio_codec.h`, `sa1100.cpp`, `sa1100.h` | The Series 7's sound samples are 14-bit signed, with the sign of each in the word before. They were taken as unsigned 8-bit, so only sounds recorded in the emulator played properly |
| `sa1100.cpp` | EPOC alone releases the Series 7's lock on its volume control and pen readings. The core released it early, which froze EPOC when an alarm sounded |
| `sa1100.h` | The host can tell when EPOC is recording or playing |
| `sa1100.h`, `sa1100.cpp` | Key and pen clicks have their own switch |
| `sa1100.h`, `sa1100.cpp` | The host can move the clock on as EPOC wakes, for time when the machine wasn't running |
| `machine_state.h`, `machine_state.cpp`, a declaration in `sa1100.h`, `emubase.h`, `arm710.h`, `audio_codec.h`, `vcfcard.h`, `netpad_mmc.h` and `eiger.h` | Everything the machine is doing can be saved, and another machine can carry on from it. The two `machine_state` files are new, by Stewart Dunn |
| `sa1100.h`, `sa1100.cpp` | Each machine keeps its own time for clearing the Series 7 scheduler's flag. All machines in a process shared it |
| `rtc_seed.cpp` | The clock starts at local time, was UTC |
| `sa1100.h`, `sa1100.cpp` | The netBook's sound works as the Series 7's does. It was silent, recorded noise, and froze when an alarm rang. The patches to its kernel that recording needed are off |
| `sa1100.cpp` | The netBook uses the Series 7's millisecond timer and card changes above, and the cards of its v1.05(254) work |
| `sa1100.cpp` | The netBook's handler for the card, pen and sound is called again for whatever it left. Readings of the pen were lost |
| `sa1100.h`, `sa1100.cpp` | The host says where EPOC adds key presses, sleeps and reads the clock. The netBook's v1.05(254) got no keys, and never woke once it was off |
| `sa1100.cpp` | The serial port interrupts when EPOC has something to send. It waited until something else did |
| `sa1100.cpp` | Received bytes no longer bring an extra timer tick. Each moved the clock on by 1/64 s, so it ran up to 8 times fast during a call or a copy |
| `sa1100.cpp` | EPOC alone releases the Series 7's scheduler lock while its kernel runs. The core also released it as EPOC switched back on, which sometimes crashed EPOC |
| `arm710.h`, `arm710.cpp` | Memory faults are counted, so the host can tell that EPOC has crashed |
| `hardware.h` | The Series 5mx's serial port doesn't say that the carrier is lost. EPOC hung up as soon as a modem answered |
| `windermere.cpp`, `windermere.h` | The clock keeps the machine's own time, was the host's, and the host can move it on as on the Series 7 |
| `windermere.cpp`, `windermere.h` | Key and pen clicks have their own switch |
| `audio_codec.h`, `windermere.cpp`, `windermere.h` | The Series 5mx's sound chip works in A-law. Its bytes were taken as plain samples, so sounds from elsewhere were distorted, and so were its own recordings anywhere else |
| `windermere.cpp` | A card is found by 5mx v1.05(250) to (255) |
| `windermere.cpp` | The Revo's pen lands where it touches. Taps were up to 21 pixels too far right, and 4 too high |
| `windermere.cpp` | Files on a card can be read on a Series 5mx without it freezing now and then. The driver is only called directly while the CPU is halted or in user mode |
| `windermere.h`, `etna.h` | RAM, and everything the machine is doing, can be saved as on the Series 7 |
| `series3c.cpp` | The Series 3mx has no SIBO heartbeat. EPOC took it to mean "Replace backup battery" |
| `series3c.h`, `series3c.cpp`, `sibo_audio.h`, `sibo_audio.cpp` | The buzzer plays what its pin does. Each pulse played as 31 ms at 3 kHz, and scanning the keyboard makes 32 a second, so it whined all the time. The Siena's own key clicks, of 50 µs, are left out, as the app has a setting for clicks |
| `psion_asic9.cpp`, `psion_asic9.h` | The sound chip keeps asking for samples once it has run out. Alarms were silent after the first 256 |
| `psion_asic9.cpp`, `psion_asic9.h` | The clock is right once EPOC has started. EPOC set it to 1 January 1996, or on a restart to when RAM was saved |
| `psion_asic9.h`, `psion_ssd.h`, `psion_ssd.cpp`, `series3c.h`, `series3c.cpp` | The host can tell when EPOC is recording, playing or idle, and when it writes to a memory pack |
| `series3c.h`, `series3c.cpp` | EPOC wakes at once when it switches off, and the host can move the clock on then, as on the Series 7 |
| `psion_condor.h`, `series3c.h`, `series3c_serial_bridge.cpp` | The serial cable waits while EPOC says that its buffer is full, and the host can tell. Long pieces lost their ends. What comes while no program has the port open is lost, not kept for the next one |
| `series3c.cpp` | The Siena's `/` key types `/`, was an apostrophe, and its Fn, Off, apostrophe and calculator keys work |
| `series3c.h`, `series3c.cpp` | A new machine can start from another's RAM, or from everything it was doing |
| `network_card.h`, `sa1100.h`, `sa1100.cpp`, `machine_state.cpp` | A netBook can have a network card, and then its memory card is in the other slot. `network_card.h` is new, by Stewart Dunn |

Each change is marked `CHANGED` in the source. The MPL-2.0 files with changes are
`arm710.h`, `arm710.cpp`, `etna.h`, `hardware.h`, `windermere.h` and `windermere.cpp`.

A new field in one of the core's classes has to be added to `machine_state.cpp`, or to
`serializeState()` for the Series 3mx and Siena, whose `kStateVersion` then has to go up. A new `static` that
affects how the machine runs has to be a field instead, or a reopened Psion won't run the same.

Key presses reach EPOC through a routine the core calls inside the running kernel. Doing that while an
EPOC program is running can replace one key event with its neighbour, so `psion_bridge.cpp` first waits
until EPOC is idle. The Series 5mx and Revo scan their keyboards as real ones do, so there each event needs to
last a few frames instead. So do the Series 3mx and Siena.

A Series 3mx or Siena is EPOC16 on a V30, so it has no pen, and its link is an older one than
the other machines'. The app speaks both.

Known problem: once a Series 5mx or Revo has been off, EPOC's Remote Link doesn't answer until it's set again,
if it was connected before. The app does that.

Known problem: a new Siena shows 9:00 on 1 January 1996 until its first minute is over. Its kernel only
looks at the clock again then. A restarted one is right from the start.

## Licences

There isn't one licence for everything here. Each file says which it's under.

| Licence | What it covers |
| --- | --- |
| [Psion Web Emulator License](LICENSE) | Joe Haines's work, which is most of `core/`. It asks for credit wherever it's used |
| [Mozilla Public License 2.0](LICENSE-MPL-2.0.txt) | `arm710`, `etna`, `hardware.h`, `wind_defs.h` and `windermere` from WindEmu by Ash Wolf, and `common.h` by Jeffrey Pfau, with all changes to them |
| [BSD 3-Clause](LICENSE-BSD-3-Clause.txt) | The V30, HD6303, `psion_*` and `series3c` files from MAME by Nigel Barnes, Bryan McPhail, Aaron Giles, Sandro Ronco and others |

The files that are new here, by Stewart Dunn, are published so that the core is complete. They're
`psion_bridge`, `rom_code.h`, `machine_state` and `network_card.h`, © 2026 Stewart Dunn, and they don't have
an open-source licence.

[NOTICE.md](NOTICE.md) credits the authors of these parts. It's shortened from the original project's.

PDAEmu isn't connected with Psion, or endorsed by any of the authors above.
