# Stub

> **Not ready for real use.** It is here to test Zinc and RVE.

Notes with a pencil that remembers. Pull it to the left and the note goes back to how it was, word by word.

![Stub with its first note](screenshot.png)

A notes app for Linux and Windows, written in Zinc with its UI kit [RVE](https://github.com/writezinc/rve). One program of about 420 KB and two fonts. Open, it takes about 5 MB of memory for itself, beside the window and the libraries, and it sleeps while you do nothing.

## Download

[The release](https://github.com/writezinc/stub/releases/tag/stub) has both:

- **Linux x86-64**, made on Debian 13: unpack `stub-linux-x64.tar.gz` and start `stub/stub`. It needs SDL 3.2 or
  newer, Pango with Cairo, Fontconfig, D-Bus and X11 from your system.
- **Windows x86-64**: unpack `stub-windows-x64.zip` and start `bin\stub.exe`. The program is not signed, so Windows
  may ask before it runs it.

## Build

You need [Zinc](https://github.com/writezinc/Zinc) installed, and [RVE](https://github.com/writezinc/rve),
its UI library, cloned next to this repository:

```sh
git clone https://github.com/writezinc/rve
git clone https://github.com/writezinc/stub
cd stub
```

On Linux:

```sh
zinc build .                                # tries it
build/stub

sh build.sh              # makes the small one in build/package
sh build.sh install      # and puts it in ~/.local, with a menu entry
sh tests/run.sh          # checks it, after build.sh
```

On Windows, install [MSYS2](https://www.msys2.org), run this in its terminal, and put
`C:\msys64\clang64\bin` on your `PATH`:

```sh
pacman -S mingw-w64-clang-x86_64-{clang,lld,llvm-tools,sdl3,pango,cairo,fontconfig,glib2}
```

Then, in PowerShell:

```powershell
powershell -ExecutionPolicy Bypass -File build.ps1         # makes build\stub-windows-x64.zip
powershell -ExecutionPolicy Bypass -File build.ps1 -Test   # and checks it
```

The zip holds everything: unpack it and start `bin\stub.exe`.

The checks also write 300 notes at random and look whether anything gets lost. `STUB_RUNS=5000 STUB_SEED=9000` before the command writes more of them, and others.

On Linux it uses SDL3, Pango, cairo, X11 and D-Bus from the computer. Files, folders and pictures are chosen in the file window of the desktop; where there is none, `zenity` or `kdialog` shows one, and else Stub lists them itself. It also uses these when they are there: `hunspell` or `aspell` for spelling, `ffmpeg`, ImageMagick or `gdk-pixbuf-thumbnailer` to read a picture for the background, and `curl` for updates.

On Windows Stub lists files and folders itself, and a new version is downloaded from the releases page instead of installing itself. The files in `windows/` take the place of the Linux ones of the same name in `src/`.

## Where things are

- Notes and settings: `~/.local/share/stub` on Linux, `%APPDATA%\stub` on Windows, or the folder in `STUB_HOME`. A note is one text file with all of its past.
- `STUB_STILL=1` turns movement off. GTK's setting for it is respected too.
- `STUB_GPU=1` draws with the graphics card. Without it Stub uses the processor, which takes far less memory for a page that is mostly still. On Wayland that goes through XWayland; without it, or on a scaled screen, the graphics card is used.

## Files

Stub keeps every note itself. A file that you open stays a file too: Ctrl S writes what you changed and leaves the rest of the file byte for byte as it was. Before that Stub checks that nothing gets lost, and asks for a name when something would. When another program changed the file, Stub asks before it writes. **Save every note as files** in the search box puts a Markdown copy of everything in a new folder.

`stub --new` opens an empty note, also when Stub is already running. Give it a key in the settings of your desktop to write something down from anywhere.

## The code

Each file uses only the ones below it, so there are no circles.

| File | What it does |
|---|---|
| `app.zn` | The loop: what happens when something is pressed, typed or dropped, and when a frame is drawn |
| `windows.zn`, `box.zn`, `save.zn` | Settings and the small windows, the search box, saving |
| `picker.zn` | The file window of the desktop |
| `bar.zn`, `desk.zn`, `over.zn` | Tabs, menus and outline; the pencil and the past; the toolbar, links and spelling over the page |
| `edit.zn`, `page.zn` | Writing, and laying out and drawing the page |
| `doc.zn`, `notes.zn`, `mark.zn`, `keep.zn` | The open note, all notes and their steps, Markdown, and putting changes back into a file |
| `kit.zn`, `ink.zn`, `field.zn`, `frame.zn` | Colors, buttons, movement, drawings, text fields, window frames |
| `words.zn`, `art.zn` | Every word in three languages and every drawing. |

## A new version

[CHANGELOG.md](CHANGELOG.md) lists what came when. For a new version, add it there, set `version` in `src/windows.zn` and `zinc.toml`, and write a line or two in `news.txt`, which Stub shows with the update. Then push a tag such as `v0.10.0`, or start the Release workflow by hand. It builds and tests both systems and puts the files in the GitHub release with the tag `stub`, in place of the old ones. Stub looks there; on Linux it checks the file's SHA-256 and replaces itself.

Licensed under [MIT](LICENSE); bundled fonts are listed in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
