# guikit/showroom

Interactive 41-screen workbench, Theme Studio, Localization Studio, Keymap Studio, and live C++20 code generator (`guikit_showroom` / `guikit_showroom_sdl`) for the **GuiKit** C++20 immediate-mode vector GUI ecosystem (Native Desktop & WebAssembly).

👉 **[Live WebAssembly Showroom: https://guikit.github.io/demo/](https://guikit.github.io/demo/)**

## SAST Tools

[![PVS-Studio](https://img.shields.io/badge/PVS--Studio-SAST%20Verified-01a8e5?style=for-the-badge)](https://pvs-studio.com/pvs-studio/?utm_source=website&utm_medium=github&utm_campaign=open_source)

[PVS-Studio](https://pvs-studio.com/pvs-studio/?utm_source=website&utm_medium=github&utm_campaign=open_source) - static code analyzer for Enterprise (C, C++, C#, Go, and Java) and Web (JS and TS) development.

## Targets

| Target | Backend Stack | Description |
| :--- | :--- | :--- |
| `guikit_showroom` | `guikit::native` + `keel::font` | **Primary zero-dependency native build** (Win32 / X11 / Wayland / Emscripten + OpenGL ES 3.0 / GL 3.3 / WebGL2 — zero SDL3, zero ThorVG, zero FreeType) |
| `guikit_showroom_sdl` | `guikit::sdl` + `guikit::text` | *(Optional)* **SDL3** windowing + **ThorVG** CPU vector rasterizer + optional **FreeType** |

## Quick Start

### Via `guikit/bundle` (Recommended Workspace)

```bash
git clone --recursive https://github.com/guikit/bundle.git
cd bundle
cmake -S . -B build
cmake --build build --parallel
```

### Standalone Build

`guikit/showroom` automatically resolves `guikit/bundle` via `FetchContent` when configured outside a bundle workspace:

```bash
git clone https://github.com/guikit/showroom.git
cd showroom
cmake -S . -B build
cmake --build build --config Release --parallel
```

## License

BSD Zero Clause License (`0BSD`). See [LICENSE](LICENSE) for details.
