#!/bin/sh
set -eu

usage() {
  cat <<'EOF'
Usage: ./install.sh [--prefix DIRECTORY]

Build and install shellpdf for Linux x86-64. Run this from a project checkout,
or download this script by itself; in that case it clones the source to a
temporary folder automatically. By default it installs under ~/.local, so
administrator/root permissions are not required.

You can also set the install location with PREFIX:
  PREFIX="$HOME/.local" ./install.sh
EOF
}

temp_dir=
cleanup() {
  if [ -n "$temp_dir" ]; then
    rm -rf "$temp_dir"
  fi
}
trap cleanup 0
trap 'exit 1' HUP INT TERM

prefix=${PREFIX:-}
if [ -z "$prefix" ]; then
  if [ -z "${HOME:-}" ]; then
    printf '%s\n' 'install.sh: HOME is not set; pass --prefix DIRECTORY.' >&2
    exit 1
  fi
  prefix=$HOME/.local
fi

while [ "$#" -gt 0 ]; do
  case "$1" in
    --prefix)
      if [ "$#" -lt 2 ] || [ -z "$2" ]; then
        printf '%s\n' 'install.sh: --prefix requires a directory.' >&2
        exit 2
      fi
      prefix=$2
      shift 2
      ;;
    --help|-h)
      usage
      exit 0
      ;;
    *)
      printf 'install.sh: unknown option: %s\n' "$1" >&2
      usage >&2
      exit 2
      ;;
  esac
done

os=$(uname -s)
if [ "$os" != Linux ]; then
  printf 'install.sh: Linux is supported currently; detected %s.\n' "$os" >&2
  printf '%s\n' 'macOS needs a native PDFium library that is not bundled yet.' >&2
  exit 1
fi

arch=$(uname -m)
case "$arch" in
  x86_64|amd64) ;;
  *)
    printf 'install.sh: Linux x86-64 is supported currently; detected %s.\n' "$arch" >&2
    exit 1
    ;;
esac

for command_name in make cc pkg-config install; do
  if ! command -v "$command_name" >/dev/null 2>&1; then
    printf 'install.sh: required command not found: %s\n' "$command_name" >&2
    exit 1
  fi
done

if ! pkg-config --exists ncurses; then
  printf '%s\n' 'install.sh: ncurses development files are required (pkg-config could not find ncurses).' >&2
  printf '%s\n' 'Install your system package for ncurses development, then try again.' >&2
  exit 1
fi

source_dir=$(CDPATH= cd "$(dirname "$0")" && pwd -P)
if [ ! -f "$source_dir/Makefile" ] ||
   [ ! -f "$source_dir/third_party/pdfium/lib/libpdfium.so" ]; then
  for command_name in git mktemp; do
    if ! command -v "$command_name" >/dev/null 2>&1; then
      printf 'install.sh: required command not found: %s\n' "$command_name" >&2
      exit 1
    fi
  done

  repo_url=https://github.com/aditya-sutar-45/shellpdf.git
  temp_dir=$(mktemp -d "${TMPDIR:-/tmp}/shellpdf-install.XXXXXX")
  source_dir=$temp_dir/source
  printf '%s\n' 'Downloading shellpdf source...'
  if ! GIT_TERMINAL_PROMPT=0 git clone --depth 1 "$repo_url" "$source_dir"; then
    printf 'install.sh: could not clone %s\n' "$repo_url" >&2
    exit 1
  fi
fi

pdfium_library=$source_dir/third_party/pdfium/lib/libpdfium.so
if [ ! -f "$pdfium_library" ]; then
  printf 'install.sh: bundled PDFium library not found: %s\n' "$pdfium_library" >&2
  exit 1
fi

printf '%s\n' 'Building shellpdf...'
make -C "$source_dir" build

if ! mkdir -p "$prefix"; then
  printf 'install.sh: cannot create install directory: %s\n' "$prefix" >&2
  exit 1
fi
prefix=$(CDPATH= cd "$prefix" && pwd -P)
bin_dir=$prefix/bin
lib_dir=$prefix/lib/shellpdf
license_dir=$prefix/share/licenses/shellpdf

mkdir -p "$bin_dir" "$lib_dir" "$license_dir"
install -m 755 "$source_dir/bin/shellpdf" "$bin_dir/shellpdf"
install -m 755 "$pdfium_library" "$lib_dir/libpdfium.so"
install -m 644 "$source_dir/third_party/pdfium/LICENSE" "$license_dir/PDFium-LICENSE"
for license_file in "$source_dir"/third_party/pdfium/licenses/*; do
  if [ -f "$license_file" ]; then
    install -m 644 "$license_file" "$license_dir/$(basename "$license_file")"
  fi
done

printf '\nInstalled shellpdf to %s\n' "$bin_dir/shellpdf"
case ":${PATH:-}:" in
  *":$bin_dir:"*)
    printf '%s\n' 'You can now run: shellpdf <path-to-pdf>'
    ;;
  *)
    printf '%s\n' 'Add this directory to your PATH to run shellpdf from anywhere:'
    printf '  export PATH="%s:$PATH"\n' "$bin_dir"
    printf 'Then run: shellpdf <path-to-pdf>\n'
    ;;
esac
