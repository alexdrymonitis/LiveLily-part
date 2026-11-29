# LiveLily Score Part
![LiveLily logo](https://github.com/alexdrymonitis/LiveLily/blob/main/images/livelily_logo_scaled.png?raw=true)

This is a complement program to [LiveLily] that displays one part of the full score, so it can be sight read by an instrumentalist for live scoring sessions.

It is a passive program that receives OSC messages from the main LiveLily program, and displays whatever is written and selected from there. It runs LiveLily's own code for the score, so a bar looks the same in both programs, and it can play a click track that follows LiveLily's beat.

## Building

LiveLily-part is written in C++ with [JUCE], on LiveLily's code, and is built with CMake. It needs FluidSynth and zlib:

```
cmake -B build
cmake --build build
bin/livelily_part
```

CMake fetches LiveLily (at a fixed commit) and JUCE by itself. To build with a local clone of LiveLily instead, give it with `-DLIVELILY_DIR=path`, and a JUCE checkout with `-DLIVELILY_JUCE_DIR=path`. On Linux, JUCE needs the development files of ALSA, JACK, FreeType, fontconfig and X11 (see .github/workflows/ci.yml for the packages).

## Using it with LiveLily

LiveLily-part listens to port 9000, or to another port with `--port` (e.g. `bin/livelily_part --port 9001`, for a second part on the same computer). Start it before LiveLily sends to it, and send an instrument's part to it from LiveLily, e.g. for an instrument called `violin`, on the same computer:

```
\violin.sendto 127.0.0.1 9000
```

Everything else is set from LiveLily, with the methods of the instrument, e.g. `\violin.numbars 2`, `\violin.size 12`, `\violin.update onlast`, `\violin.clicktrack on`, `\violin.volume 0.5`, and `\violin.listaudiodev` and `\violin.setaudiodev 2` for the audio device of the click track.

[LiveLily]: https://github.com/alexdrymonitis/LiveLily
[JUCE]: https://juce.com/
