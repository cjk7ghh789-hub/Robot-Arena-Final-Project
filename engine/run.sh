#!/bin/sh
set -eu

cd "$(dirname "$0")"
build_dir=$(mktemp -d "${TMPDIR:-/tmp}/robot-arena.XXXXXXXX")
trap 'rm -rf "$build_dir"' EXIT

cmake -S . -B "$build_dir"
cmake --build "$build_dir" --target engine_demo
"$build_dir/engine_demo" "$@"
