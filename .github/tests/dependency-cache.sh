#!/usr/bin/env bash
# Run from the repository root. Simulate CMake installs without downloading dependencies.
set -euo pipefail
script="$PWD/.github/actions/ci-release/dependencies.sh"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
export REVISION=test

cmake() {
  if [[ "$1" == --preset ]]; then
    [[ ! -e "$prefix" ]] || exit 1
    return
  fi
  [[ "$*" == "--build --preset $PRESET-deps" ]] || exit 1
  echo rebuilt >> builds
  mkdir -p "$prefix"/{lib/unfoldtacpn,include/{boost,dbm,google}}
  for path in lib/lib{boost_program_options,UDBM,base,udebug,hash}.a lib/unfoldtacpn/libunfoldtacpn.a \
              include/{boost/program_options.hpp,dbm/config.h,rapidxml.hpp,google/sparse_hash_map,TAPNBuilderInterface.h,xxhash.h,extra.h}; do
    echo content > "$prefix/$path"
  done
}
export -f cmake
for PRESET in release win64-release; do
  export PRESET
  prefix="build-$PRESET/external"
  : > builds
  CACHE_HIT='' bash "$script"
  export CACHE_HIT=true
  bash "$script"
  [[ $(wc -l < builds) -eq 1 ]]
  rm "$prefix/lib/unfoldtacpn/libunfoldtacpn.a"
  bash "$script"
  echo damaged > "$prefix/include/extra.h"
  bash "$script"
  rm "$prefix/.installed-sha256"
  bash "$script"
  [[ $(wc -l < builds) -eq 4 ]]
  bash "$script"
  [[ $(wc -l < builds) -eq 4 ]]

  # A non-exact restore can leave stale files behind even though it is a miss.
  rm "$prefix/include/extra.h"
  touch "$prefix/stale"
  CACHE_HIT=false bash "$script"
  [[ ! -e "$prefix/stale" && $(wc -l < builds) -eq 5 ]]
done
