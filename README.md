# NorteSafe

**A retro-inspired GDI visual effects experiment for Windows.**

NorteSafe is a small Windows desktop experiment built with C++, Win32 GDI and WinMM audio. It combines retro-style visual effects with Bytebeat-generated sounds.

## ✨ Features

- **HALPME** – Red text effect.
- **SCREENMELT** – Desktop image distortion effect.
- **Bytebeat Audio 1** – 16,000 Hz.
- **Bytebeat Audio 2** – 32,000 Hz.
- Fullscreen borderless GDI presentation.
- Automatic transition between effects.
- Press `ESC` to exit.

## 🖥️ Requirements

- Windows
- MinGW-w64 / GCC
- C++17 compatible compiler
- Windows Multimedia API (WinMM)

## 🔧 Build

Compile using:

```bash
g++ main.cpp -o NorteSafe.exe -O2 -std=c++17 -mwindows -lwinmm -lgdi32 -luser32
```

## ▶️ Usage

1. Download or compile `NorteSafe.exe`.
2. Run the executable.
3. Watch the visual effects.
4. Press `ESC` to exit.

**Note:** NorteSafe displays a fullscreen overlay. Save your work before running it.

## 📁 Project Structure

```text
NorteSafe/
├── main.cpp
├── README.md
└── LICENSE
```

## ⚠️ Disclaimer

NorteSafe is an experimental visual-effects project. Use it at your own discretion. It is not an antivirus or security product.

## 📜 License

See the `LICENSE` file for licensing information.

---

**NorteSafe — Retro visuals. Bytebeat sounds. Windows GDI.**
