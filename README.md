# Light Leak

![Light Leak screensaver in motion](docs/preview.gif)

A film-inspired screensaver for **macOS, Windows and Linux**. It shows analog light leaks, rippling caustics,
glowing slats, gas clouds and comet streaks, with hard cuts every couple of seconds, frame-by-frame
strobing, 24 fps film grain, halation, gate weave and amber film-edge numbers. The **ECLECTIC DESIGNS**
title wiggles across the frosted blue shot.

Everything is generated live on the graphics card. There are no video files, and it never plays the
same sequence twice.

## The looks

<p align="center"><img src="docs/images/look-07.jpg" alt="Frosted blue with the ECLECTIC DESIGNS title" width="100%"><br><b>Frosted blue, with the title</b> · scene 7</p>

| | | |
|:-:|:-:|:-:|
| ![Spectral chevron](docs/images/look-08.jpg)<br>**Spectral chevron** · 8 | ![Flame wedge](docs/images/look-00.jpg)<br>**Flame wedge** · 0 | ![Caustic ripple columns](docs/images/look-01.jpg)<br>**Caustic ripples** · 1 |
| ![Droplet panels](docs/images/look-02.jpg)<br>**Droplet panels** · 2 | ![Spectral slatted columns](docs/images/look-03.jpg)<br>**Slatted columns** · 3 | ![Slat stacks](docs/images/look-04.jpg)<br>**Slat stacks** · 4 |
| ![Glowing ladder](docs/images/look-05.jpg)<br>**Glowing ladder** · 5 | ![Data band](docs/images/look-06.jpg)<br>**Data band** · 6 | ![Twisted blobs](docs/images/look-09.jpg)<br>**Twisted blobs** · 9 |
| ![Gas clouds](docs/images/look-10.jpg)<br>**Gas clouds** · 10 | ![Comet streaks](docs/images/look-11.jpg)<br>**Comet streaks** · 11 | ![Speckled bottles](docs/images/look-12.jpg)<br>**Speckled bottles** · 12 |

Each shot is randomised: positions, colours and layouts change every time a look comes around.
Open `web/index.html?scene=N` in a browser to stay on one look.

## Download

Ready-made builds are on the [**Releases**](https://github.com/adrianwild/EC-ScreenSaver1/releases/latest) page.

| Platform | File |
|---|---|
| Windows 10 / 11 (64-bit) | [`LightLeak.scr`](https://github.com/adrianwild/EC-ScreenSaver1/releases/latest/download/LightLeak.scr) |
| macOS 11+ (including Monterey), Intel and Apple silicon | [`LightLeak-macOS.zip`](https://github.com/adrianwild/EC-ScreenSaver1/releases/latest/download/LightLeak-macOS.zip) |
| Linux (XScreenSaver, x86-64) | [`light-leak-linux-x86_64.tar.gz`](https://github.com/adrianwild/EC-ScreenSaver1/releases/latest/download/light-leak-linux-x86_64.tar.gz) |
| Linux, any architecture (source) | [`light-leak-linux-src.tar.gz`](https://github.com/adrianwild/EC-ScreenSaver1/releases/latest/download/light-leak-linux-src.tar.gz) |

`SHA256SUMS.txt` on the same page lists checksums. See [CHANGELOG.md](CHANGELOG.md) for what each release contains.

## Install

### macOS
1. Unzip `LightLeak-macOS.zip`.
2. The build isn't notarized by Apple, so clear the download flag first. In Terminal, run:
   ```bash
   xattr -dr com.apple.quarantine ~/Downloads/"Light Leak.saver"
   ```
3. Double-click **Light Leak.saver** and choose to install it.
4. Pick it in **System Preferences → Desktop & Screen Saver**.

Or build it yourself (see below). A locally built copy needs no extra steps.

### Windows
1. Right-click `LightLeak.scr` and choose **Install**, or copy it to `C:\Windows\System32`.
2. Choose **Light Leak** in Screen Saver Settings.

The file isn't code-signed, so SmartScreen may show "Windows protected your PC". Click **More info → Run anyway**.
To try it in a normal window, run `LightLeak.scr /w` (Esc closes it). It covers every monitor.

### Linux
Works with **XScreenSaver** on X11. GNOME and KDE on Wayland don't run third-party screensavers.
```bash
tar -xzf light-leak-linux-x86_64.tar.gz
./install.sh            # installs to ~/.local/bin and adds it to XScreenSaver's list
```
Then pick **Light Leak** in `xscreensaver-settings`. Run `light-leak --fullscreen` to watch it any time.

On other architectures, or if the ready-made program doesn't start, use the source archive. It needs
`gcc`, `make` and the libX11 and libGL development packages (`sudo apt install build-essential libx11-dev libgl1-mesa-dev`):
```bash
tar -xzf light-leak-linux-src.tar.gz
cd light-leak-linux-src/linux
bash install.sh         # builds it, then installs as above
```

## Build from source

| Platform | Requirements | Command | Result |
|---|---|---|---|
| macOS | Xcode Command Line Tools | `bash mac/build.sh --install`, or open `mac/LightLeak.xcodeproj` | `mac/build/Light Leak.saver` |
| Windows | mingw-w64 (`brew install mingw-w64`, `sudo apt install mingw-w64`, or an MSYS2 MinGW64 shell) | `sh windows/build.sh` | `windows/build/LightLeak.scr` |
| Linux | gcc, libX11 and libGL dev packages | `make -C linux` | `linux/light-leak` |

The Windows build is plain C and cross-compiles from macOS or Linux, so one machine can build all of the
Windows and macOS files. The scripts are run through `bash`/`sh` so they work even if a web upload has
stripped their executable flag.

GitHub Actions (`.github/workflows/build.yml`) builds all three on every push. Push a tag such as
`v1.0.1` to publish them as a release automatically:
```bash
git tag v1.0.1 && git push origin v1.0.1
```

## Customise

The settings sit at the top of `web/index.html` and are mirrored in `windows/light-leak.c` and
`linux/light-leak.c`:

| Setting | Default | What it does |
|---|---|---|
| `SHOT_MIN` / `SHOT_MAX` | 1.9 / 2.8 s | How long each shot holds |
| `STROBE_CHANCE` | 0.3 | Share of shots that flicker between two compositions |
| `LETTERBOX` | on | 2.39:1 cinema frame, or fill the screen |
| `TITLE_TEXT` | ECLECTIC DESIGNS | Title wording (letters A–I, L–P, R–Z) |
| `TITLE_SCENE` | 7 | Which look carries the title |
| `TITLE_COLOR` / `TITLE_HALO` | white-blue / blue | Letter and glow colours |
| `TITLE_INVERT` | off | Colour-inverted letters instead |
| `TITLE_WIGGLE` | 1.0 | Strength of the travelling ripple (0 = still) |

If you change the visual effects in `web/index.html`, run `python3 shaders/gen.py` so that the native
Windows and Linux builds pick them up. The macOS build uses the page directly.

## Project layout

```
web/index.html      the screensaver as a WebGL page: the source of truth, and what the Mac version shows
shaders/            GLSL extracted from the page for the native builds (gen.py regenerates it)
windows/            C + Win32 + OpenGL, built with mingw-w64, no DLLs to ship
linux/              C + GLX XScreenSaver module, with install script
mac/                ScreenSaverView + WKWebView, Xcode project and build script
docs/               screenshots and the preview animation
.github/workflows/   builds all three platforms and publishes releases
CHANGELOG.md        release history
```

## License

[MIT](LICENSE) © 2026 Eclectic Designs
