# shellpdf

A small PDF viewer for the terminal. `shellpdf` renders PDF pages with PDFium and displays them in a ncurses interface using the Kitty graphics protocol.

> **Terminal requirement:** the terminal emulator must support Kitty graphics (for example, Kitty or another compatible terminal). This viewer does not provide a text/ASCII rendering fallback.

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

## Install

On Linux x86-64, run the installer from a checkout of this repository:

```sh
./install.sh
```

It builds the program and installs it under `~/.local` (no administrator
permissions required). To choose another install directory, use:

```sh
./install.sh --prefix /path/to/install
```

The installer needs a C compiler, `make`, `pkg-config`, and the ncurses
development files. The bundled PDFium library is Linux x86-64 only, so macOS
and other CPU architectures are not supported by this installer yet. If
`~/.local/bin` is not already in your `PATH`, the installer prints the command
to add it.

## Run

Pass the path to a PDF as the only argument:

```sh
./bin/shellpdf pdf/resume.pdf
```

The program opens the document at page 1. It reports an error if the argument is missing, the path cannot be found, or PDFium cannot load the document (for example, if it is corrupt or password-protected).

## Keyboard controls

| Key | Action |
| --- | --- |
| `h` or `←` | Previous page |
| `l` or `→` | Next page |
| `p` | Enter a page number, then press Enter; Escape cancels |
| `+` or `=` | Zoom in |
| `-` | Zoom out |
| `0` | Reset zoom and pan |
| `H` | Pan left |
| `J` | Pan down |
| `K` | Pan up |
| `L` | Pan right |
| `q` or `Q` | Quit |

Pan controls take effect when zoom is greater than 100%. Page changes reset zoom and pan. Navigation at the first or last page stays on that page.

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
