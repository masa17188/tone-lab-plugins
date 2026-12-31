# Pure Tube 0.9.1: checks

<img src="../docs/vst-compatible.png" width="90" align="right" alt="VST Compatible. VST is a registered trademark of Steinberg Media Technologies GmbH">

Everything here was measured on the released file or on its core, on Windows 11 with a recent AMD Ryzen processor. No listening test is included.

Version 0.9.1 only changes two texts in the window. Its output is the same as that of 0.9.0, bit for bit; the validator, pluginval (2 runs), the real host and the window test were repeated with it, the figures below are from 0.9.0.

## The plugin
| Check | Result |
|---|---|
| Steinberg's validator (VST® 3 SDK 3.8.1) | 47 tests passed, 0 failed |
| pluginval 1.0.4, strictness level 10 | 3 runs, 3 x SUCCESS |
| In a real host (pedalboard) at 44.1, 48, 96 and 192 kHz | same output as the tested core, difference below -270 dB |
| Amount 0 and Off, in that host | largest difference from the music: 0.0 |
| Settings saved and loaded, mono | work |
| Window | every button, dragging, double-click, 150 % scaling, opened and closed 20 times, English and Chinese: 0 failures |

## The sound
| Check | Result |
|---|---|
| Delay | 0.33 to 0.36 ms at 44.1 kHz and above (16 samples at 44.1 and 48 kHz), reported to the host |
| Any block size from 1 to 4096 samples | gives the same bits, all 8 kinds |
| Broken input (NaN, infinity, 1e300), all 8 kinds | the output stays finite and recovers |
| Very loud music, then silence | the last second is exactly zero |
| Random settings while playing, 24 seconds | no overshoot, no clicks |
| Memory requests while playing | 0 |
| Load at the usual block size (1024) | 2 to 11 % of one core, 44.1 to 768 kHz |

**One limit:** with very small blocks (32 samples) at 192 kHz and above, a single block can take longer than its own time while settings are being changed. Players use larger blocks.

## Pure tones
A single tone of 131 to 880 Hz, amount 4 %, "Follow loudness" at 0.

| Kind | 2nd harmonic at 440 Hz | Strongest line that does not belong there, all tones |
|---|---|---|
| Female voice | 4.4 % | -63 dB |
| Male voice | 4.6 % | -64 dB |
| Violin | 3.9 % | -120 dB |
| Cello | 3.2 % | -124 dB |
| Plucked strings | 3.6 % | -120 dB |
| Piano | 2.9 % | -120 dB |
| Jazz | 2.9 % | -123 dB |
| Any music | 3.6 % | -122 dB |

The amount changes with pitch on purpose: every kind has its own range and tilt. The voice kinds use wider bands so that they can follow a singing voice; that is why they leave more behind, mostly a 4th harmonic.

These are single tones. Two notes that are closer together than one band still mix, as they do in any device with a 2nd harmonic.

## How to repeat them
Build the plugin as described in the [README](../README.md#build-it-yourself), then in `pure-tube/tests`:

```
x86_64-w64-mingw32-clang++ -std=c++20 -O3 -fno-math-errno -fno-trapping-math -static -shared capi.cpp -o core.dll
x86_64-w64-mingw32-clang++ -std=c++20 -O3 -fno-math-errno -fno-trapping-math -static alloc.cpp -o alloc.exe
x86_64-w64-mingw32-clang++ -std=c++20 -O2 -static -DRELEASE=1 -I ../../sdk/vst3sdk window.cpp ../../sdk/vst3sdk/pluginterfaces/base/funknown.cpp -o window.exe -lole32 -lgdi32 -luuid

pip install numpy pedalboard
python hard.py rates     (also: same, bad, turn)
python tones.py 44100 0,1,2,3,4,5,6,7
python host.py 44100 <PureTube.vst3/Contents/x86_64-win/PureTube.vst3>
alloc.exe
window.exe <PureTube.vst3/Contents/x86_64-win/PureTube.vst3> <folder for pictures>
```

Steinberg's validator is built with `-DWITH_VALIDATOR=ON` and the target `validator`. [pluginval](https://github.com/Tracktion/pluginval) is a separate download.

VST is a registered trademark of Steinberg Media Technologies GmbH.
