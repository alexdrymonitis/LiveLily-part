# LiveLily Score Part
![LiveLily logo](https://github.com/alexdrymonitis/LiveLily/blob/main/images/livelily_logo_scaled.png?raw=true)

This is a complement program to [LiveLily] that displays one part of the full score, so it can be sight read by an instrumentalist for live scoring sessions.

It is a passive program that receives OSC messages from the main LiveLily program, and displays whatever is written and selected from there. It runs LiveLily's own code for the score, so a bar looks the same in both programs, and it can play a click track that follows LiveLily's beat.

## Building

LiveLily-part is written in C++ with [JUCE], on LiveLily's code, and is built with CMake (3.20 or later), with a C++20 compiler. CMake fetches LiveLily (at a fixed commit) and JUCE by itself. LiveLily-part needs FluidSynth (for its click track) and zlib. It is built without Python, so it doesn't need Python or pyo.

### Dependencies

They are the same as LiveLily's, without Python. On Linux (Debian, Ubuntu), the packages of FluidSynth and of what JUCE needs (ALSA, JACK, FreeType, fontconfig, X11 and OpenGL):

```
sudo apt-get install build-essential cmake git pkg-config libfluidsynth-dev libasound2-dev libjack-jackd2-dev \
    libfreetype-dev libfontconfig1-dev libx11-dev libxcomposite-dev libxcursor-dev libxext-dev libxinerama-dev \
    libxrandr-dev libxrender-dev libglu1-mesa-dev mesa-common-dev
```

On macOS, with the Xcode command line tools and [Homebrew]:

```
brew install cmake pkg-config fluid-synth
```

On Windows, with Visual Studio 2022 (its C++ workload) and [vcpkg]:

```
vcpkg install fluidsynth:x64-windows zlib:x64-windows
```

### Compiling

```
cmake -B build
cmake --build build
bin/livelily_part
```

This builds `bin/livelily_part` (or `bin/livelily_part.app` on macOS), with the fonts of the score copied to `bin/resources/fonts` (inside the app bundle on macOS).

On macOS, CMake needs to be told where Homebrew's packages are, and FluidSynth's pkg-config file needs readline's:

```
export PKG_CONFIG_PATH="$(brew --prefix readline)/lib/pkgconfig:$PKG_CONFIG_PATH"
cmake -B build -DCMAKE_PREFIX_PATH=$(brew --prefix)
```

On Windows, CMake is given vcpkg's toolchain, and the build its configuration:

```
cmake -B build -DCMAKE_TOOLCHAIN_FILE=<vcpkg root>/scripts/buildsystems/vcpkg.cmake
cmake --build build --config Release
```

The options of CMake (given as `-DNAME=value` when configuring):

| Option | Default | Meaning |
| --- | --- | --- |
| `LIVELILY_DIR` | (empty) | a local clone of [LiveLily] to build with, instead of fetching it |
| `LIVELILY_JUCE_DIR` | (empty) | a JUCE checkout to build with, instead of fetching JUCE |
| `CMAKE_BUILD_TYPE` | (empty) | `Release` for an optimised build (on Linux and macOS) |

With a local clone of LiveLily, e.g. `cmake -B build -DLIVELILY_DIR=~/Applications/LiveLily`, a change to LiveLily is in LiveLily-part at its next build, with nothing to commit in between. Without it, LiveLily-part builds with the commit of LiveLily that `GIT_TAG` names in `CMakeLists.txt`; a newer LiveLily is used by updating that commit.

LiveLily-part and LiveLily should match, as they talk through OSC messages that change with them: build LiveLily-part with the LiveLily you run, or with a local clone of it.

## Using it with LiveLily

LiveLily-part listens to port 9000, or to another port with `--port` (e.g. `bin/livelily_part --port 9001`, for a second part on the same computer). Start it before LiveLily sends to it, and send an instrument's part to it from LiveLily, e.g. for an instrument called `violin`, on the same computer:

```
\violin.sendto 127.0.0.1 9000
```

Everything else is set from LiveLily, with the methods of the instrument, e.g. `\violin.numbars 2`, `\violin.size 12`, `\violin.update onlast`, `\violin.clicktrack on`, `\violin.volume 0.5`, and `\violin.listaudiodev` and `\violin.setaudiodev 2` for the audio device of the click track.

## License

LiveLily-part is licensed under the GNU General Public License, version 3 (see `LICENSE`).
The software and fonts it is built with, and their licences, are listed in `THIRD_PARTY_NOTICES.md`.

[LiveLily]: https://github.com/alexdrymonitis/LiveLily
[Homebrew]: https://brew.sh/
[vcpkg]: https://vcpkg.io/
[JUCE]: https://juce.com/
