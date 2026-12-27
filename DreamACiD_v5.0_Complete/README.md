# Dream ACiD v5.0 — Complete Multi-Platform Release

Аутентичный кислотный синтезатор (TD-3-MO / TB-303) с поддержкой волновых таблиц (`Wavetables_v5`) и ленточного дилея Space Echo.

## Содержимое пакета
* `Win64/` — Standalone (`.exe`), `VST3` и `CLAP` для Windows x64 (статическая сборка без внешних DLL).
* `Linux64/` — Standalone бинарник, `VST3` и `CLAP` для Linux x86_64.
* `Mac_PPC/` — финальный бэкап и сборка для Mac OS X PowerPC (`G4`/`G5`).
* `Wavetables_v5/` — набор 64-фреймовых волновых таблиц (`.wav`).

---

## Установка плагинов

### Windows (x64)
* **VST3:** скопируйте `Win64/Dream ACiD.vst3` в `C:\Program Files\Common Files\VST3\`
* **CLAP:** скопируйте `Win64/Dream ACiD.clap` в `C:\Program Files\Common Files\CLAP\`
* **Standalone:** запускайте `Win64/Dream ACiD.exe` из любой папки.

### Linux (x86_64)
* **VST3:** скопируйте `Linux64/Dream ACiD.vst3` в `~/.vst3/` (или `/usr/local/lib/vst3/`)
* **CLAP:** скопируйте `Linux64/Dream ACiD.clap` в `~/.clap/` (или `/usr/local/lib/clap/`)
* **Standalone:** выдайте права на запуск (`chmod +x "Linux64/Dream ACiD"`) и запустите `./"Dream ACiD"`.

### Mac OS X (PowerPC)
* Распакуйте `Mac_PPC/DreamACiD_v5.0_PPC_FINAL_BACKUP.tar.gz` и следуйте инструкциям внутри архива для установки под OS X Tiger / Leopard на G4/G5.

---

## Использование волновых таблиц (`Wavetables_v5`)
Поместите папку `Wavetables_v5` в удобную директорию с вашими сэмплами и загружайте `.wav` файлы (`01_Acid_Formant_64F.wav`, `02_FM_Bell_64F.wav`, `03_Reese_Bass_64F.wav`, `04_Psy_Squelch_64F.wav`) непосредственно через встроенный браузер волновых таблиц синтезатора.
