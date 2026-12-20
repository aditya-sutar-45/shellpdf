# shellpdf

A small PDF viewer for the terminal. `shellpdf` renders PDF pages with PDFium and displays them in a ncurses interface using the Kitty graphics protocol.

## Demo

### Screenshots

**Cover page**

![Cover page displayed in shellpdf](assets/shellpdf-cover.png)

**Page navigation**

![Page 30 displayed in shellpdf](assets/shellpdf-page-30.png)

**Zoomed page**

![A PDF page zoomed in with shellpdf](assets/shellpdf-zoom.png)

### Demo GIF

![Animated demo of shellpdf in a terminal (plays once)](assets/shellpdf-demo.gif)

The book shown in the demo and screenshots is
[*Writing an Interpreter in Go*](https://interpreterbook.com/) by Thorsten Ball.
The official site has purchase options.

## Terminal requirements

`shellpdf` draws PDF pages using the Kitty graphics protocol. Known compatible
terminals include:

- [Kitty](https://sw.kovidgoyal.net/kitty/)
- [Ghostty](https://ghostty.org/)
- [WezTerm](https://wezterm.org/)
- [Konsole](https://konsole.kde.org/)
- [Warp](https://www.warp.dev/)

Compatibility can vary by terminal version, and some implementations support
only part of the protocol. For details, see the [Kitty graphics protocol's
terminal list](https://sw.kovidgoyal.net/kitty/graphics-protocol/). `shellpdf`
does not provide a text or ASCII rendering fallback.

## Features

- Render and browse PDF pages
- Zoom from 25% to 400%, with panning when zoomed in
- Jump directly to a page
- Resize-aware terminal layout
- PDF rendering powered by the bundled PDFium shared library

## Requirements

- A C compiler with C11 support (for example, `cc` or GCC)
- `make`
- `pkg-config` and the ncurses development files
- A terminal with Kitty graphics protocol support

The repository includes PDFium headers and `libpdfium.so` under `third_party/pdfium`; a separate PDFium installation is not needed. The bundled library is Linux-oriented.

## Build

```sh
make
```

The executable is created at `bin/shellpdf`.

## Install (Linux x86-64)

The installer builds the program on your computer. It needs a C compiler,
`make`, `pkg-config`, Git, and ncurses development files. For the download
command below, install `curl` too. For example, install these tools with:

```sh
# Fedora
sudo dnf install gcc make git pkgconf-pkg-config ncurses-devel curl

# Debian or Ubuntu
sudo apt install build-essential git pkg-config libncurses-dev curl
```

If you already have a checkout of this repository, run:

```sh
./install.sh
```

To install without manually cloning the repository, download just the
installer and run it:

```sh
curl -fL https://raw.githubusercontent.com/aditya-sutar-45/shellpdf/main/install.sh -o install.sh
sh install.sh
```

The installer clones the project into a temporary folder, builds it, installs
the program and its PDFium library under `~/.local`, then removes the temporary
folder. No administrator permissions are required. To choose another install
directory, use `sh install.sh --prefix /path/to/install`.

The bundled PDFium library is Linux x86-64 only, so macOS and other CPU
architectures are not supported by this installer yet. If `~/.local/bin` is
not already in your `PATH` (the folders your terminal searches for commands),
the installer prints a command you can paste into your terminal to add it.

After installation, run:

```sh
shellpdf pdf/resume.pdf
```

If you have only built the project but have not installed it, run the local
executable instead:

```sh
./bin/shellpdf pdf/resume.pdf
```

The program opens the document at page 1. It reports an error if the argument is missing, the path cannot be found, or PDFium cannot load the document (for example, if it is corrupt or password-protected).

## Keyboard controls

| Key        | Action                                                |
| ---------- | ----------------------------------------------------- |
| `h` or `←` | Previous page                                         |
| `l` or `→` | Next page                                             |
| `p`        | Enter a page number, then press Enter; Escape cancels |
| `+` or `=` | Zoom in                                               |
| `-`        | Zoom out                                              |
| `0`        | Reset zoom and pan                                    |
| `H`        | Pan left                                              |
| `J`        | Pan down                                              |
| `K`        | Pan up                                                |
| `L`        | Pan right                                             |
| `q` or `Q` | Quit                                                  |

Pan controls take effect when zoom is greater than 100%. Page changes reset zoom and pan. Navigation at the first or last page stays on that page.

## Contributing

Contributions are welcome, including bug reports, feature ideas, documentation,
and code changes. You do not need permission to start working on a change.

For code or documentation changes:

1. Fork this repository on GitHub, then clone your fork.
2. Create a branch for your change.
3. Make the change and run the checks below:

   ```sh
   make
   make test
   ```

4. Push your branch to your fork and open a pull request describing what you
   changed and how you tested it.

Please keep pull requests focused. Add or update tests when practical and update
the README if user-facing behavior changes. For bug reports, include your OS,
terminal emulator, steps to reproduce the problem, and any relevant error
output. Do not attach private or sensitive PDFs.

## Tests

Run the project's test targets with:

```sh
make test
```

This builds and runs the C tests in `test/` (currently the Base64 encoder test).

## Clean build outputs

```sh
make clean
```

This removes the executable and generated test binaries under `bin/`.

## Project layout

```text
include/            Public headers for the application modules
src/                PDF loading, rendering, image encoding, terminal output, and UI
third_party/pdfium/ Bundled PDFium library, headers, and licenses
test/               C tests
pdf/                Sample PDF documents
Makefile            Build, test, run, and clean targets
```

## How rendering works

PDFium rasterizes each page to an RGB image. The application Base64-encodes that image and emits Kitty graphics escape sequences to the terminal, while ncurses draws the viewer chrome and handles keyboard input. Rendering currently uses 144 DPI. Page images are encoded and shown as needed during navigation rather than kept as a full-document cache.

## License

PDFium and its bundled dependencies have their own licenses in `third_party/pdfium/`. See `third_party/pdfium/LICENSE` and the files in `third_party/pdfium/licenses/`. No separate project license is specified in this repository.
