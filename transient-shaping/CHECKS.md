# Transient Shaping 0.9.0: checks

<img src="../docs/vst-compatible.png" width="90" align="right" alt="VST Compatible. VST is a registered trademark of Steinberg Media Technologies GmbH">

Everything here was measured on the released file or on its core, on Windows 11 with a recent AMD Ryzen processor. No listening test is included.

## The plugin
| Check | Result |
|---|---|
| Steinberg's validator (VST® 3 SDK 3.8.1) | 47 tests passed, 0 failed |
| pluginval 1.0.4, strictness level 10 | 3 runs, 3 x SUCCESS |
| In a real host (pedalboard) at 44.1, 48, 96 and 192 kHz | same output as the tested core, bit for bit |
| Step 0 at 0 dB, and Off, in that host | the music, bit for bit |
| Settings saved and loaded, mono | work |
| Window | every button, dragging, double-click, 150 % scaling, opened and closed 20 times, English and Chinese: 0 failures |

## The sound
| Check | Result |
|---|---|
| Against the same effect in the Tone Lab of HQP Remote | difference 118 dB below the music or less, 6 real songs, steps +2, +5 and -5 |
| Any block size from 1 to 4096 samples | gives the same bits |
| Held notes and steady noise at step 5 | pass unchanged |
| Broken input (NaN, infinity, 1e300) | the output stays finite, and is the same as without it a second later |
| Very loud music, then silence | the last second is exactly zero |
| 1529 random settings while playing, 24 seconds | no overshoot; no clicks when a setting is switched (below -110 dB) |
| Memory requests while playing | 0 |

| Sample rate | Delay | Load |
|---|---|---|
| 44.1 kHz | 67.1 ms (2961 samples) | 1 % of one core |
| 48 kHz | 65.3 ms (3136 samples) | 1.5 % |
| 96 kHz | 65.3 ms | 2 to 3 % |
| 192 kHz | 65.3 ms | 4 to 5 % |
| 384 kHz | 65.3 ms | 10 % |
| 768 kHz | 65.3 ms | 20 % |

It works at any rate from 8 kHz up. The delay is reported to the host.

## How much a step changes
The peak of the bass drum in a synthetic piece with drums, bass, plucked strings and a sung voice:

| Step | 1 | 2 | 3 | 4 | 5 |
|---|---|---|---|---|---|
| Harder | +1.2 dB | +2.5 dB | +3.8 dB | +5.2 dB | +6.8 dB |
| Softer | -1.0 dB | -1.7 dB | -2.2 dB | -2.5 dB | -3.0 dB |

Softer changes the peak less, because the rest of the drum sound, after the first moment, stays as it is.

How much of a 10 second passage came out exactly as it went in, at step 2 and an output of 0 dB: solo violin 97 %, jazz 81 %, pop 49 and 55 %, guitar 45 %, piano 35 %.

## Limits
- **Peaks.** Harder raises peaks. The output starts at -4 dB for that reason. A very loud pop song at Harder 5 still reached +3.1 dB; the window shows the highest peak and offers to lower the output.
- **Very small blocks at high rates.** With blocks of 32 samples at 192 kHz and above, a single block can take longer than its own time. Players use larger blocks.
- **Voices.** A very hard beginning of a word can still be taken for a hit and change a little.

## How to repeat them
Build the plugin as described in the [README](../README.md#build-it-yourself), then in `transient-shaping/tests`:

```
x86_64-w64-mingw32-clang++ -std=c++20 -O3 -fno-math-errno -fno-trapping-math -static -shared capi.cpp -o core.dll
x86_64-w64-mingw32-clang++ -std=c++20 -O3 -fno-math-errno -fno-trapping-math -static alloc.cpp -o alloc.exe
x86_64-w64-mingw32-clang++ -std=c++20 -O2 -static -DRELEASE=1 -I ../../sdk/vst3sdk window.cpp ../../sdk/vst3sdk/pluginterfaces/base/funknown.cpp -o window.exe -lole32 -lgdi32 -luuid

pip install numpy pedalboard
python hard.py rates     (also: same, off, bad, turn, parts)
python same.py <folder of punch.py from HQP Remote> 48000
python host.py 44100 <TransientShaping.vst3/Contents/x86_64-win/TransientShaping.vst3>
alloc.exe
window.exe <TransientShaping.vst3/Contents/x86_64-win/TransientShaping.vst3> <folder for pictures>
```

Steinberg's validator is built with `-DWITH_VALIDATOR=ON` and the target `validator`. [pluginval](https://github.com/Tracktion/pluginval) is a separate download.

VST is a registered trademark of Steinberg Media Technologies GmbH.
