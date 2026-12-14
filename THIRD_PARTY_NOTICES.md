# Third-party notices

LiveLily-part is licensed under the GNU General Public License, version 3 (see `LICENSE`). It is built with LiveLily
and with the software and fonts below, under their own licences, which are compatible with it. A binary distribution
of LiveLily-part (e.g. an app bundle or an installer) should include this file, and the licence files of the fonts it
copies next to the program (`resources/fonts`, or `Contents/Resources/fonts` in the app bundle).

## LiveLily

The engine, the score, and the drawing of LiveLily-part (its libraries livelily_core, livelily_platform_juce, and
livelily_juce_canvas). Fetched by CMake when LiveLily-part is built (see `CMakeLists.txt`), from
https://github.com/alexdrymonitis/LiveLily, and linked into LiveLily-part. Licensed under the GNU General Public
License, version 3. Its own third-party notices are in `THIRD_PARTY_NOTICES.md` of its repository.

## libvterm

The terminal emulator of LiveLily, which is part of its core library, and so linked into LiveLily-part too.
Fetched by CMake when LiveLily is built, from https://github.com/neovim/libvterm.

```
The MIT License

Copyright (c) 2008 Paul Evans <leonerd@leonerd.org.uk>

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.
```


## JUCE

The window, graphics, and audio (of the click track) of LiveLily-part. Fetched by CMake when LiveLily is built
(version 8), from https://github.com/juce-framework/JUCE, and linked into LiveLily-part. Copyright Raw Material
Software Limited.

The JUCE Framework modules are dual-licensed under the GNU Affero General Public License, version 3
(https://www.gnu.org/licenses/agpl-3.0.html), and the commercial JUCE licence. LiveLily-part uses them under the
AGPLv3, which section 13 of the GPLv3 allows to be combined with LiveLily-part; the parts of JUCE stay under the
AGPLv3. The licence of JUCE and of its own dependencies is in `LICENSE.md` of its repository.

## FluidSynth

The SoundFont synthesizer of LiveLily's core, linked from the system's library when LiveLily-part is built.
Licensed under the GNU Lesser General Public License, version 2.1 or later (https://www.fluidsynth.org).

## Fonts

Copied from LiveLily (`resources/fonts` of its repository) next to the program when LiveLily-part is built, each
with its licence file:

| Font | Used for | Licence |
| --- | --- | --- |
| Bravura (Steinberg Media Technologies GmbH) | the notation of the score | SIL Open Font License 1.1 (`Bravura-LICENSE.txt`) |
| Liberation Serif 2.1.5 (Red Hat, Inc., Google Corporation) | the names of instruments and the tempo in the score | SIL Open Font License 1.1 (`LiberationSerif-LICENSE.txt`) |
