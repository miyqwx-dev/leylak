<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/logo/leylak-logo-acik.svg">
    <img src="assets/logo/leylak-logo.svg" alt="Leylak" width="460">
  </picture>
</p>

<p align="center"><b>A Material 3 home for your homebrew.</b><br>A homebrew menu for Nintendo Switch, with the look and feel of a Pixel.</p>

<p align="center">
  <a href="../../releases/download/v1.0.0/Leylak-teaser.mp4"><img src="docs/teaser.jpg" alt="Watch the teaser" width="760"></a>
</p>

> **Built on [Sphaira](https://github.com/NaGaa95/sphaira)** by ITotalJustice and contributors. Leylak is a fork of it.
> **The lock screen clocks come from [Project Mist OS](https://github.com/Project-Mist-OS)**, from its [Mistify](https://github.com/Project-Mist-OS/packages_apps_Mistify) app by kenway214.
> Thank you both!

## What is in it

- **Lock screen** with 127 clocks, and a home screen clock widget that can use the same ones
- **Colors from your wallpaper**, in light and dark, with three levels of contrast
- **Home screen** with a dock, drag and drop, and folders from 1x1 up to 4x2
- **App drawer** with search, sorting and six icon shapes
- **Quick settings** with only what the console really has
- **Settings** made for a TV and for the handheld screen, with details of every app
- **Files**, a built-in file manager with list and grid view and thumbnails
- **Gestures**: back from the edge, swipe up to go home, pull down on the left to lock and on the right for quick settings
- Works with touch and with the controller
- **17 languages** to choose from

<details>
<summary>All languages</summary>

Deutsch, English, Español, Français, Italiano, Magyar, Nederlands, Português, Svenska, Tiếng Việt, Türkçe, Русский, Українська, 日本語, 한국어, 简体中文, 繁體中文

The new parts of Leylak (lock screen, home screen and settings) are in English and Turkish so far. With another language they are shown in English, and the menus that come from Sphaira in your language.

</details>

<p align="center"><img src="docs/clocks.webp" alt="Some of the clocks" width="560"></p>

| | |
|:-:|:-:|
| ![Home screen](docs/home.jpg) | ![Lock screen](docs/lock.jpg) |
| ![App drawer](docs/drawer.jpg) | ![Quick settings](docs/quick-settings.jpg) |
| ![Folders](docs/folders.jpg) | ![Apps in the settings](docs/apps.jpg) |

## Install

You need a console that can run homebrew.

### With the installer

<p align="center"><img src="docs/installer.jpg" alt="Leylak Installer" width="640"></p>

1. Download [Leylak-Installer.nro](../../releases/download/installer/Leylak-Installer.nro) and put it in `/switch/` on your SD card.
2. Open it from your homebrew menu and press **A**.

It gets the newest Leylak and makes it your default menu. Your old menu is kept, and **X** brings it back.

### By hand

Put [Leylak.nro](../../releases/latest/download/Leylak.nro) in `/switch/Leylak/` and open it like any other app. Nothing is replaced.

### Good to know

- For all features, start the homebrew menu over a game (hold R while it opens) and not from the album: applets get less memory.
- Leylak looks for a new version when it starts, and only tells you about it. Nothing is downloaded until you choose **Update** in Settings > About device. You can also turn the check off there.

## Controls

| Button | Home screen |
|:-:|---|
| A | Open |
| X | Options, or the size of a folder |
| Y | Menu |
| ZR | App drawer |
| R3 | Edit the home screen |
| L3 | Lock |

Hold A to move an app. With touch, hold an app to move it, or an empty spot to edit the home screen.

## Build

With Docker:

```sh
tools/nro-builder/build.sh Lite
```

With [devkitPro](https://devkitpro.org/wiki/Getting_Started):

```sh
sudo pacman -S switch-dev deko3d switch-cmake switch-curl switch-glm switch-zlib switch-mbedtls
cmake --preset Lite
cmake --build --preset Lite
```

The result is `build/Lite/sphaira.nro`. Copy it as `Leylak.nro`.

The installer is in `installer/` and needs `switch-sdl2`, `switch-freetype` and `switch-curl`. Build it with `make`.

## Credits

Leylak is a fork of [Sphaira](https://github.com/NaGaa95/sphaira) by ITotalJustice and its contributors. Everything under the new interface is their work.

- Lock screen clocks: layouts from [Mistify of Project Mist](https://github.com/Project-Mist-OS/packages_apps_Mistify) and digits after [SystemUIClocks of Evolution X](https://github.com/evolution-x/packages_apps_SystemUIClocks), redrawn for the Switch
- Material Icons by Google
- [nanovg-deko3d](https://github.com/Adubbz/nanovg-deko3d), [nx-hbmenu](https://github.com/switchbrew/nx-hbmenu), [nx-hbloader](https://github.com/switchbrew/nx-hbloader), [libpulsar](https://github.com/p-sam/switch-libpulsar), [minIni](https://github.com/compuphase/minIni), [stb](https://github.com/nothings/stb), [yyjson](https://github.com/ibireme/yyjson), [hb-appstore](https://github.com/fortheusers/hb-appstore), [nxdumptool](https://github.com/DarkMatterCore/nxdumptool), [libnxtc](https://github.com/DarkMatterCore/libnxtc), and the others that Sphaira is built on

By [@miyqwx](https://github.com/miyqwx-dev).

## License

[GPL-3.0](LICENSE), like Sphaira. The fonts and the clock layouts have their own licenses, see [LICENSE-fonts.txt](LICENSE-fonts.txt).

Leylak is not made or endorsed by Nintendo or Google.
