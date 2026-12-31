# Tone Lab Plugins

**English** · [中文](README.zh-CN.md)

<img src="docs/vst-compatible.png" width="104" align="right" alt="VST Compatible. VST is a registered trademark of Steinberg Media Technologies GmbH">

Free, open-source VST® 3 plugins for **listening** to music, made for hi-fi rather than for mixing. They come from the Tone Lab of [HQP Remote](https://github.com/masa17188/hqplayer-remote) and work on their own in foobar2000, JRiver Media Center and other programs that load VST 3 plugins.

The first one is **Pure Tube 0.9**, a trial version for Windows (64-bit).

**[Download](https://github.com/masa17188/tone-lab-plugins/releases)**

## Pure Tube

Adds the 2nd harmonic that tubes are known for, with presets tuned for voices and instruments. It does not separate them: other sounds in the same pitch range get it too.

<img src="docs/pure-tube-en.png" width="600" alt="Pure Tube: choice of voice or instrument, amount, what is being added now, and six fine settings">

- **The music itself stays untouched.** The overtones are made separately and added on top. At 0 % or switched off, every bit stays the same.
- **Made for what you listen to.** Female or male voice, violin, cello, plucked strings, piano, jazz or any music: each preset sets a pitch range and how the overtones are made there. The names are presets, not source separation: whatever plays in that range gets overtones, and the rest is left alone.
- **Every note gets its share.** A single tube curve treats loud and soft notes differently and mixes the notes of a chord. Pure Tube works in narrow bands, each relative to its own level, so most notes of a chord stay apart.
- **In step with the music.** The new overtones are turned to match the ones already in the music, so they add to them instead of cancelling them.
- **You see and hear what is added.** The window shows the amount being added at this moment, and "Added only" lets you hear nothing but that.

It is **not** a copy of a particular amplifier or tube. It adds distortion on purpose, and whether that sounds better is for your ears to decide. We have not run a blind test.

### Install
1. Unzip the download.
2. Copy the folder `PureTube.vst3` to `C:\Program Files\Common Files\VST3`, or keep it anywhere and add that place to your program's plugin folders.
3. Let the program search for plugins again, then switch on **Pure Tube**.

foobar2000 also needs the free [VST 3 component](https://foobar2000.org/components/view/foo_dsp_vst3). Roon and HQPlayer cannot load plugins; there, the Tone Lab in HQP Remote does the same job.

To remove it, delete the folder. It changes nothing else on your computer.

### First listen
1. Play a song with a clear voice and choose **Female voice** or **Male voice**.
2. Start at 4 %, then go to 8 %, and compare with the **On / Off** button.
3. Press **Added only** to hear what is being added, then switch back to **Music**.

### Settings
| Setting | What it does |
|---|---|
| Amount | How much 2nd harmonic is added, 0 to 12 % of the note |
| Body | Left: fuller low mids. Right: brighter and closer |
| Follow loudness | Right: more at climaxes. Left: more in soft passages |
| Force (3rd harmonic) | Share of the 2nd harmonic. Above 100 % the sound gets harder |
| Tail | Plucked strings and piano: the warmth fades more slowly than the note |
| Rounded peaks | Rounds the sharpest peaks. This one does change the music itself |
| Output | Lowers the level, to compare at equal loudness |
| How overtones are added | In step with the music, always plus, or always minus |

### Checks
| | Result |
|---|---|
| Steinberg's validator | 47 passed, 0 failed |
| pluginval 1.0.4, strictest level (10) | passed, 3 runs out of 3 |
| 0 % and Off | the music comes out bit for bit |
| Delay | 0.25 to 0.36 ms, reported to the host |
| Sample rates | 22.05 to 768 kHz |
| Memory requests while playing | none |

Details and how to repeat them: [CHECKS.md](pure-tube/CHECKS.md).

### Good to know
- This is a trial version. It was tested on Windows 11. There is no Mac or Linux version yet.
- The file is not digitally signed yet, so Smart App Control in Windows 11 may block it. The release page lists its SHA-256 checksum.
- If a program does not load it, please [open an issue](https://github.com/masa17188/tone-lab-plugins/issues) with the program's name and version.

## Build it yourself
You need [CMake](https://cmake.org) and [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) (UCRT, x86_64), both in your `PATH`.

```
git clone https://github.com/masa17188/tone-lab-plugins
cd tone-lab-plugins
git clone --branch v3.8.1_build_84 --recursive https://github.com/steinbergmedia/vst3sdk sdk/vst3sdk
git -C sdk/vst3sdk/public.sdk apply ../../../common/patches/vst3sdk-mingw.patch
cmake -S pure-tube -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=x86_64-w64-mingw32-clang -DCMAKE_CXX_COMPILER=x86_64-w64-mingw32-clang++
cmake --build build -j 8 --target PureTube
```

The plugin is then in `build/VST3/Release`. With llvm-mingw 20261215 the file `PureTube.vst3` comes out byte for byte the same as in the download, so you can check that the download was made from this source.

The sound itself is a single file without any framework: [puretube.h](pure-tube/core/puretube.h).

## Licence
[MIT](LICENSE), by [Marcus17](https://github.com/masa17188), Toronto. The parts by others that are built in have their own licences, see [THIRD-PARTY.txt](THIRD-PARTY.txt).

VST is a registered trademark of Steinberg Media Technologies GmbH. This project is not affiliated with Steinberg or any other company named here.
