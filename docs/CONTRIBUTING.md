# Contributing to shellpdf

Thanks for taking the time to improve shellpdf. Bug reports, focused feature
changes, documentation updates, and tests are welcome. You do not need
permission to start working on a change.

## Before you start

- Check existing issues and pull requests to avoid duplicating work.
- For a bug report, include your operating system, terminal emulator (and
  version, if known), steps to reproduce, and relevant error output.
- Do not attach private or sensitive PDFs. A small, redistributable example is
  preferable when a document is needed to reproduce a problem.
- The viewer uses the Kitty graphics protocol; distinguish terminal/protocol
  limitations from PDF rendering or application bugs when reporting issues.

## Development setup

The project is a C11 terminal PDF viewer. It uses ncurses for its interface and
the bundled Linux-oriented PDFium library for PDF loading and rasterization.
A C compiler, `make`, `pkg-config`, ncurses development files, and the
bundled PDFium files are needed to build it.

From a checkout, build and run the tests with:

```sh
make
make test
```

The executable is written to `bin/shellpdf`. Tests are built under
`bin/tests/`. The current test target covers the Base64 encoder; it does not
exercise the interactive terminal UI or PDF rendering end to end.

## Project structure

- `src/main.c`: command-line entry point and resource lifecycle.
- `src/pdf.c`, `src/renderer.c`, and `src/image.c`: PDFium document/page
  handling, rasterization, RGB conversion, and image encoding.
- `src/base64.c`: Base64 encoding used for terminal image transmission.
- `src/terminal.c`: Kitty graphics protocol transmission and placement.
- `src/ui/`: ncurses event loop, drawing, input, and layout.
- `include/`: module interfaces.
- `test/`: C tests; the Makefile discovers test sources here.
- `third_party/pdfium/`: bundled PDFium headers, shared library, and licenses.

## Making a change

1. Fork the repository and clone your fork.
2. Create a branch for the change.
3. Keep the change focused and follow the existing C style (the repository
   includes `.clang-format`, based on LLVM).
4. Add or update tests when practical. For a new test source under `test/`,
   check that it is picked up by `make test`.
5. Run `make` and `make test`. If a change affects interactive rendering or
   terminal behavior, also smoke-test it in a Kitty-protocol-compatible
   terminal with a suitable PDF.
6. Push the branch to your fork and open a pull request describing the change,
   its user-visible effects, and the checks you ran. Link any related issue.

Please update the README when user-facing behavior, controls, requirements, or
installation steps change. Keep contributor workflow details in this document.
