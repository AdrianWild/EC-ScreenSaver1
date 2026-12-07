# Eclectic Designs Screensaver

![Eclectic Designs screensaver in motion](docs/preview.gif)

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

Ready-made builds for all three platforms are on the [**Releases**](../../releases) page.

| Platform | File |
|---|---|
| Windows 10 / 11 | `EclecticDesigns.scr` |
| macOS 11+ (including Monterey) | `EclecticDesigns-macOS.zip` |
| Linux (XScreenSaver, x86-64) | `eclectic-designs-linux-x86_64.tar.gz` |

## Install

### macOS
1. Unzip `EclecticDesigns-macOS.zip`.
2. The build isn't notarized by Apple, so clear the download flag first. In Terminal, run:
   ```bash
   xattr -dr com.apple.quarantine ~/Downloads/"Eclectic Designs.saver"
   ```
3. Double-click **Eclectic Designs.saver** and choose to install it.
4. Pick it in **System Preferences → Desktop & Screen Saver**.

Or build it yourself (see below). A locally built copy needs no extra steps.

### Windows
1. Right-click `EclecticDesigns.scr` and choose **Install**, or copy it to `C:\Windows\System32`.
2. Choose **EclecticDesigns** in Screen Saver Settings.

The file isn't code-signed, so SmartScreen may show "Windows protected your PC". Click **More info → Run anyway**.
To try it in a normal window, run `EclecticDesigns.scr /w` (Esc closes it).

### Linux
Works with **XScreenSaver** on X11. GNOME and KDE on Wayland don't run third-party screensavers.
```bash
tar -xzf eclectic-designs-linux-x86_64.tar.gz
./install.sh            # installs to ~/.local/bin and adds it to XScreenSaver's list
```
Then pick **Eclectic Designs** in `xscreensaver-settings`. Run `eclectic-designs --fullscreen` to watch it any time.

## Build from source

| Platform | Requirements | Command |
|---|---|---|
| macOS | Xcode Command Line Tools | `./mac/build.sh --install`, or open `mac/EclecticDesigns.xcodeproj` |
| Windows | Go 1.21+ (builds from any OS) | `cd windows && GOOS=windows GOARCH=amd64 go build -ldflags "-H windowsgui -s -w" -o EclecticDesigns.scr` |
| Linux | gcc, libX11 and libGL dev packages | `make -C linux` |

GitHub Actions (`.github/workflows/build.yml`) builds all three on every push. Push a tag such as
`v1.0.0` to publish them as a release automatically.

## Customise

The settings sit at the top of `web/index.html` and are mirrored in `windows/common.go` and
`linux/eclectic-designs.c`:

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
windows/            Go + Win32 + OpenGL, no cgo and no DLLs to ship
linux/              C + GLX XScreenSaver module, with install script
mac/                ScreenSaverView + WKWebView, Xcode project and build script
docs/               screenshots and the preview animation
```

## License

[MIT](LICENSE) © 2026 Eclectic Designs
