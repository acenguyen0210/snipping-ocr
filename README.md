<div align="center">

<img src="pics/icon.png" width="96" alt="sniplite icon">

# sniplite

**A tiny, fast screenshot, pin, instant translation and screen recording tool, with its core written in assembly**

[![English](https://img.shields.io/badge/English-1677e5?style=flat-square)](README.md) [![Tiếng Việt](https://img.shields.io/badge/Ti%E1%BA%BFng%20Vi%E1%BB%87t-eaeef2?style=flat-square)](docs/README.vi.md) [![简体中文](https://img.shields.io/badge/%E7%AE%80%E4%BD%93%E4%B8%AD%E6%96%87-eaeef2?style=flat-square)](docs/README.zh-CN.md) [![繁體中文](https://img.shields.io/badge/%E7%B9%81%E9%AB%94%E4%B8%AD%E6%96%87-eaeef2?style=flat-square)](docs/README.zh-TW.md) [![日本語](https://img.shields.io/badge/%E6%97%A5%E6%9C%AC%E8%AA%9E-eaeef2?style=flat-square)](docs/README.ja.md) [![한국어](https://img.shields.io/badge/%ED%95%9C%EA%B5%AD%EC%96%B4-eaeef2?style=flat-square)](docs/README.ko.md) [![Français](https://img.shields.io/badge/Fran%C3%A7ais-eaeef2?style=flat-square)](docs/README.fr.md) [![Deutsch](https://img.shields.io/badge/Deutsch-eaeef2?style=flat-square)](docs/README.de.md) [![Español](https://img.shields.io/badge/Espa%C3%B1ol-eaeef2?style=flat-square)](docs/README.es.md)

[![version](https://img.shields.io/github/v/tag/acenguyen0210/snipping-ocr?sort=date&label=version&style=flat-square&color=1677e5)](https://github.com/acenguyen0210/snipping-ocr/releases) [![system](https://img.shields.io/badge/system-Windows%2010%20%2F%2011-3b82f6?style=flat-square)](#download) [![license](https://img.shields.io/badge/license-MIT-3b82f6?style=flat-square)](LICENSE)

[**Download**](#download) | [Default shortcuts](#default-shortcuts) | [FAQ](#faq) | [Buy Me a Coffee](#buy-me-a-coffee)

<img src="pics/demo-edit.png" alt="Select an area and draw circles, arrows, text and numbers right on it" width="66%">
<br>
<img src="pics/demo-select.png" alt="Before a capture, the window or control under the mouse is found for you; the magnifier shows pixels and colors" width="32.5%"> <img src="pics/demo-pin.png" alt="Pin a screenshot or text on top of the screen; the wheel zooms" width="32.5%">
<br>
<img src="pics/demo-ocr.png" alt="Read the text of what you select; a table keeps its columns" width="66%">
<br>
<img src="pics/demo-long.png" alt="Scroll a page and it is stitched into one long screenshot" width="66%">
<br>
<img src="pics/demo-translate.png" alt="Select text in any app and translate instantly (Popup & 2-pane QTranslate window)" width="66%">
<br>
<img src="pics/demo-record.png" alt="Record screen to MP4 (H.264/AAC) and edit with smart Auto-Zoom, click ripples and mockup framing" width="66%">

</div>

## Features

- **Fast**: press F1 and the screenshot is there, sooner than in 99% of screenshot tools
- **Light**: about 520 KB, nothing else to install; the capture and drawing core is written in assembly
- **Pins**: pin a screenshot, note or translation on top of every other window, so it stays in view while you work
- **Complete**: screenshots, pins, arrows, text, mosaic, spotlight, magnifier: it is all there
- **Instant translation (QTranslate style)**: highlight text in any app (`Ctrl+Q` or Double-Ctrl) for an instant popup with phonetics, dictionary and one-click Replace (`Ctrl+R`); or open the 2-pane translator window (`Ctrl+Shift+Q`) with live typing translation, Google / MyMemory / Offline Dictionary, TTS and OCR + Translate
- **Offline dictionary & plugin store (`Ctrl+Alt+D`)**: 2-pane instant lookup window with real-time prefix suggestions, morphological stemming (EN/KO/ZH), and built-in Plugin Store in **Settings → Dictionary** to download verified packs (**English–Vietnamese**, **Chinese–Vietnamese & Sino-Vietnamese**, **Korean–Vietnamese**, plus **Technical/Engineering** and **Business/Trade** EN↔VI packs) or import custom `.sldict`/`.tsv` files (`dict-store/`)
- **Text recognition**: read the text in a capture, tables included; an optional module that runs entirely on your computer
- **Long screenshots**: scroll a page and it is stitched together as you go
- **Screen recording & video editor**: record the screen (area, window, or full screen) with system audio and microphone to MP4 (H.264/AAC), automatic zoom on mouse clicks, click ripples, shortcut captions, background mockups, timeline trimming, and zero external dependencies
- **Clean**: no ads, open source, no logs, no data collected
- **Multilingual**: 9 languages (Vietnamese by default, or follows Windows / your choice)

## Download

Get the latest installer from [Releases](https://github.com/acenguyen0210/snipping-ocr/releases/latest).

There are two portable versions too, with nothing to install: `sniplite_<version>_portable_x64.exe`, and `sniplite_<version>_portable_with_OCR_x64.exe`, which carries the text recognition module.

> [!TIP]
> The icon is at the right end of the taskbar; click the small arrow there if you do not see it. To keep it in view, search Windows Settings for "Other system tray icons" and turn sniplite on.

## Default shortcuts

| Key | What it does |
| --- | --- |
| **F1** | Capture |
| **F2** | Screen record launcher / stop recording |
| **Shift+F1** | Quick capture: the screen under the mouse straight into a file (the folder is set in Settings) |
| **F3** | Pin the copied image or text to the screen |
| **Shift+F3** | Hide / show all pins |
| **F4** | Capture and read the text (with the text recognition module) |
| **Shift+F4** | Capture and copy the text |
| **Ctrl+Q** / **Double Ctrl** | Quick translate selected text in any app (Popup) |
| **Ctrl+Shift+Q** | Open 2-pane translator window (auto-translates selection) |
| **Ctrl+Alt+D** | Open 2-pane offline dictionary (auto-looks up selection) |
| **Enter** | Copy the capture |
| **Ctrl+S** | Save the capture |
| **Ctrl+T** | Pin the capture to the screen |
| **Middle click** | Pin the capture to the screen |
| **Ctrl+O** | Recognize the text of the selection |
| **Ctrl+Shift+C** | Copy the text of the selection |
| **Ctrl+L** | Long screenshot: scroll, and it is stitched |
| **Ctrl+R** | Screen record the selected area |
| **Esc** | Cancel the capture |
| **Arrow keys**, **W A S D** | Move the cursor or the selection by one pixel; with Shift, by ten |
| **Wheel** | Capturing: pick a bigger or smaller window; on a pin: zoom |
| **Double-click** | Close a pin |

## FAQ

**How big is it?**

Tiny: under 1 MB.

**Why is it so fast?**

The parts that have to be fast (capture, composition, drawing and the capture overlay) are written in x86-64 assembly and the rest in C, with no C runtime. A screenshot is read straight from the graphics card and handed to Windows to compose on the GPU, which is much faster than the usual ways of capturing the screen on Windows.

**How does it compare with other tools?**

| Tool | Download | Memory when idle | Hotkey to ready |
| --- | --- | --- | --- |
| **sniplite** | 0.4 MB | 11 MB | 12 ms |
| Snipaste 2.11.3 | 19 MB | 50 MB | 121 ms |
| PixPin 3.6.6 | 66 MB | 31 MB | 142 ms |
| Greenshot 1.3.328 | 4 MB | 16 MB | 252 ms |
| Flameshot 15.0.0 | 18 MB | 6 MB | not measured |
| ShareX 22.4.0 | 139 MB | 58 MB | not measured |

<sub>This is an informal test, for reference only.</sub>

**How do I get the text out of a screenshot?**

Select an area and click the text button (Ctrl+O): the text appears in a panel beside the selection, where you can select, edit and copy it. A table keeps its columns and pastes into a spreadsheet as cells, or as Markdown if you prefer. Ctrl+Shift+C copies the text straight away. It needs the text recognition module (12 MB; PaddleOCR PP-OCRv6 models on ONNX Runtime, running entirely on your computer): install it on the OCR page of Settings, tick it in the installer, or use the portable version with OCR. Until it is installed, the text buttons are not shown. F4 and Shift+F4 start a capture that reads or copies the text right away.

**How do I take a long screenshot?**

Select the area, click the long screenshot button (Ctrl+L) and scroll the page yourself. sniplite stitches what scrolls by, and a strip beside the area shows the result so far. Enter copies it and Esc cancels; you can also save it, pin it or read its text.

**Where are my captures saved?**

Ctrl+S opens the save dialog in the folder you last saved to; the first time, or if that folder is gone, in the default save location if you changed it, else in Pictures. Quick captures (Shift+F1) go straight into the default save location, which is the desktop until you change it on the Capture page of Settings. Tick "Also save each capture as a file" there, and every capture you copy or pin goes into that folder too. Under File name format, on the same page, you pick how the files are named, from a few patterns with the date and time.

**What if the hotkeys get in the way of a game?**

On the Hotkeys page of Settings, tick "Leave the hotkeys to full-screen apps (like games)": while a program that fills its screen is in front, sniplite lets go of its hotkeys and the keys reach that program; they come back when you switch away. Programs that do not run full screen can be added under "Leave the hotkeys to": click Manage, then New to type a file name such as `game.exe`, or Browse to pick the program.

**How much memory does it use?**

About 50 MB most of the time, nearly all of it held by the graphics driver, and a little more right after a capture. To use less, choose Low memory on the Capture page of Settings: about 2 MB, with slower captures.

**What does it leave on my computer?**

It needs no administrator rights and does not touch the registry. Changing a setting, or saving through the save dialog (it remembers the folder), creates one settings file; delete it to get the defaults back.

**How do I change the language?**

sniplite follows the language of Windows. To use another, open Settings from the tray icon and pick it under Language.

**How do I update?**

Once a day sniplite asks GitHub whether there is a newer version. If there is, a notification appears at the bottom right, and one click updates. Only the version number is checked and nothing is uploaded; you can turn this off in Settings. The portable versions do not look for updates: get the new one from [Releases](https://github.com/acenguyen0210/snipping-ocr/releases/latest).

**How do I uninstall it?**

Click "Uninstall sniplite" in the sniplite folder of the Start menu. The program, its settings and its shortcuts are removed.

**Is there a command line?**

Yes. Run `sniplite help` to see it.

## Settings

<img src="pics/ui/en.png" alt="The eight pages of settings, the shortcut list and the installer">

## Build it yourself

Install [w64devkit](https://github.com/skeeto/w64devkit) (or another MinGW-w64), add its `bin` folder to PATH and run `build.bat`; the programs appear in the `build` folder. The source is in `src`: the fast parts are assembly files (`.S`), assembled by gcc with the GNU assembler, the rest is C (`.c`). No C runtime is linked, only the system libraries that come with Windows.

## License

[MIT](LICENSE) — Created by [acenguyen0210](https://github.com/acenguyen0210/snipping-ocr).

## Buy Me a Coffee

If you find **snipping-ocr (sniplite)** helpful, feel free to buy me a coffee:

<img src="pics/donate-qr.png" width="240" alt="VietQR Donate Cafe">

- **Account holder**: `NGUYEN DUC THANG`
- **Bank**: `VietinBank - CN NAM SAI GON - HOI SO`
- **Account number**: `104882087982`

## Third-party open source

sniplite itself uses nothing but the system libraries of Windows. The optional text recognition module is the work of others, passed on unchanged with their licenses (they, or links to them, are in the module's `ocr` folder and on the [module's release page](https://github.com/acenguyen0210/snipping-ocr/releases/tag/ocr-2)):

- [ONNX Runtime](https://github.com/microsoft/onnxruntime) 1.26.0, Copyright (c) Microsoft Corporation, MIT License
- The [Microsoft Visual C++](https://learn.microsoft.com/cpp/windows/redistributing-visual-cpp-files) runtime 14.51.36247 that ONNX Runtime needs (`msvcp140.dll`, `msvcp140_1.dll`, `vcruntime140.dll`, `vcruntime140_1.dll`), Copyright (c) Microsoft Corporation, not open source: redistributed under Microsoft's [license terms](https://visualstudio.microsoft.com/license-terms/)
- The PP-OCRv6 models of [PaddleOCR](https://github.com/PaddlePaddle/PaddleOCR), Copyright (c) PaddlePaddle Authors, Apache License 2.0
- Their ONNX form comes from [RapidOCR](https://github.com/RapidAI/RapidOCR), Apache License 2.0
