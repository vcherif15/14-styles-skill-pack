#!/usr/bin/env bash
# Builds the joiner. Use: bash tools/build.sh path/to/join      (Mac, Linux, and Git Bash on Windows)
set -e
here="$(cd "$(dirname "$0")" && pwd)"; command -v cygpath >/dev/null 2>&1 && here="$(cygpath -m "$here")"
out="${1:-join}"; cc=""; for c in g++ clang++; do command -v $c >/dev/null 2>&1 && { cc=$c; break; }; done
[ -z "$cc" ] && { echo "No C++ compiler found. Run: bash \"$here/check_setup.sh\""; exit 1; }
extra=(); case "$(uname -s)" in MINGW*|MSYS*|CYGWIN*) extra=(-static); out="${out%.exe}.exe";; esac
"$cc" -std=c++17 -O2 -w ${extra[@]+"${extra[@]}"} "$here/join.cpp" -o "$out"
echo "Built: $out"
