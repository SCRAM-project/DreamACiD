# Dream ACiD v5.0 — Devil Fish 303 + Dual Serum Wavetable Hybrid Synthesizer

![Dream ACiD v5.0 UI](docs/screenshot.png)


**by sCRAM pROJECT (c) 2027** — *for True sPACE tRAVELERS*

**Dream ACiD** is a cross-platform acid bassline and hybrid wavetable synthesizer inspired by the classic TB-303 / Devil Fish modifications, expanded with a secondary analog oscillator, dual Serum-compatible 64-frame wavetable engines, a 3-slot modulation matrix, MPE support, and an authentic Amiga/PowerPC demoscene visual engine.

---

## Key Features

### Sound Engine & Synthesis
* **Main Acid VCO + Sub-Oscillator:** Analog-modeled Sawtooth and Square oscillators with continuous slide/portamento (`5–250 ms`) and switchable `-1 / -2` octave sub-oscillator.
* **Devil Fish Filter & Envelope:** 2x-oversampled nonlinear diode ladder filter with Accent Resonance Boost, Filter FM (audio-rate & envelope-modulated), and pre-filter Muffler saturation.
* **Secondary Analog VCO (OSC 2):** Multi-waveform oscillator (`Saw`, `Square`, `Triangle`, `Sub-Sine`) with `±24 st` pitch, `±50 ct` fine tune, and Ring Modulation (`OSC 2 -> OSC 1`).
* **Dual Wavetable Oscillators (OSC 3 & OSC 4):** 64-frame Serum `.wav` wavetable playback with smooth frame morphing, independent pitch/fine controls, and real-time 2D/3D waterfall previews.
* **Modulation & MPE:** 6-waveform LFO (free-running or tempo-synced, with retrigger) routed through a 3-slot modulation matrix (`16` destinations), plus full MPE expression (`Pitch Bend`, `Slide CC74`, `Channel Pressure`).
* **Analog Drive & Stereo FX:** Asymmetric overdrive with tone control, stereo BBD Chorus, tempo-synced Stereo Delay (`1/32` to `1/2`), and FDN Stereo Reverb.

### Sequencer & Presets
* **64-Step Acid Sequencer:** 4 pages × 16 steps (`Note`, `Octave`, `Gate`, `Accent`, `Slide`), variable pattern length (`1–64`), 5 musical scales (`Phrygian`, `Locrian`, `Hijaz`, `Chromatic`, `Minor`), live 3-way **Step Skip** (`ODD | ALL | EVEN`), `MUTATE`, `RND SEQ`, `RND ALL`, `DUP16`, and instant **MIDI Pattern Export** (`.mid`).
* **18 Factory Presets + Cross-Platform User Patches:** Unified `.xml` preset format shared seamlessly across **Windows x64**, **Linux x64**, and **Mac OS X PowerPC**.

### Demoscene Visual Engine
* **6 Real-Time Demoscene FX Modes** (click the `Dream ACiD v5.0` badge to cycle): `PLASMA`, `KALEIDO`, `ROTOZOOM`, `TWISTER`, `TUNNEL`, and `STATIC`.
* **Circular Art Slideshow:** Built-in 6-slide gallery with automatic 12-second transitions and manual click switching, plus custom image loading from `~/.config/TD3MO_Synth/`.
* **17 Switchable UI Themes** and **PAULA // CRT** real-time oscilloscope.

---

## Supported Platforms & Formats

| Platform | Architecture | Formats |
| :--- | :--- | :--- |
| **Windows 10 / 11** | `x86_64` | VST3, CLAP, Standalone (`.exe`) |
| **Linux (Fedora / Ubuntu / Arch)** | `x86_64` | VST3, CLAP, Standalone |
| **Mac OS X 10.5 Leopard** | `PowerPC G4 / G5` (AltiVec) | Native AudioUnit (`.component`) |

---

## Installation

### Windows x64
* Copy `Dream ACiD.vst3` to `C:\Program Files\Common Files\VST3\`
* Copy `Dream ACiD.clap` to `C:\Program Files\Common Files\CLAP\`
* Run `Dream ACiD.exe` for Standalone mode.

### Linux x64
* Copy `Dream ACiD.vst3` to `~/.vst3/`
* Copy `Dream ACiD.clap` to `~/.clap/`
* Make `Dream ACiD` executable (`chmod +x "Dream ACiD"`) for Standalone mode.

### Mac OS X PowerPC (G4 / G5)
* Extract `DreamACiD_v5.0_PPC_FINAL_BACKUP.tar.gz` and copy `DreamACiD.component` to `~/Library/Audio/Plug-Ins/Components/` (or `/Library/Audio/Plug-Ins/Components/`).
* Copy `Wavetables_v5` to `~/Wavetables_v5/`.

---

## Building from Source (Linux / MinGW-w64 Cross-Compile)

```bash
# Linux x64
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j\$(nproc)

# Windows x64 (via MinGW-w64)
cmake -B build-win64 -DCMAKE_TOOLCHAIN_FILE=mingw-w64-x86_64.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build-win64 --config Release -j\$(nproc)
```

---

# Dream ACiD v5.0 (Русская версия)

**Dream ACiD** — кроссплатформенный кислотный и гибридный волновой синтезатор от **sCRAM pROJECT**, объединяющий классическую архитектуру TB-303 с модификациями Devil Fish, второй аналоговый осциллятор, два таблично-волновых осциллятора формата Serum (64 кадра), матрицу модуляции на 3 слота, поддержку MPE и визуальный движок в стиле демосцены Amiga / PowerPC.

### Основные возможности
* **Кислотный движок 303 + Devil Fish:** осциллятор Saw/Square со сглаженным слайдом (`5–250 мс`), субосциллятор (`-1 / -2` октавы), 2x-передискретизированный диодный лестничный фильтр с Accent Resonance Boost, Filter FM и сатуратором Muffler.
* **Дополнительные осцилляторы:** аналоговый **OSC 2** с кольцевой модуляцией (`Ring Mod`) и два таблично-волновых осциллятора **OSC 3 / OSC 4** с загрузкой любых 64-кадровых `.wav` таблиц Serum и 2D/3D-визуализацией.
* **64-шаговый секвенсор:** 4 страницы по 16 шагов, длина паттерна `1–64`, 5 ладов, живой переключатель пропуска шагов **Step Skip (`ODD | ALL | EVEN`)**, генераторы вариаций (`MUTATE`, `RND SEQ`, `RND ALL`, `DUP16`) и экспорт паттерна в MIDI (`.mid`).
* **Демосцен-графика (60 FPS):** 6 эффектов (`PLASMA`, `KALEIDO`, `ROTOZOOM`, `TWISTER`, `TUNNEL`, `STATIC`) по клику на логотип, слайд-шоу из 6 картинок, 17 тем оформления и осциллограф `PAULA // CRT`.
* **Единые пресеты между платформами:** пользовательские патчи `.xml` работают без конвертации на **Windows x64**, **Linux x64** и **Mac OS X PowerPC G4/G5**.
