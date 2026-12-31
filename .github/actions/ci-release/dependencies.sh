#!/usr/bin/env bash
set -euo pipefail

case "$PRESET" in
  release|win64-release) ;;
  *) echo "Unsupported preset: $PRESET" >&2; exit 1 ;;
esac
prefix="build-$PRESET/external"

# Detect incomplete or damaged restores. This digest is for integrity, not authentication.
digest() (
  cd "$prefix" || return 1
  # Check the libraries linked by src/CMakeLists.txt and representative headers.
  for file in lib/lib{boost_program_options,UDBM,base,udebug,hash}.a \
              lib/unfoldtacpn/libunfoldtacpn.a include/{boost/program_options.hpp,dbm/config.h,rapidxml.hpp,google/sparse_hash_map,TAPNBuilderInterface.h,xxhash.h}; do
    [[ -s "$file" ]] || { echo "Missing or empty dependency: $file" >&2; return 1; }
  done
  find . \( -type f -o -type l \) ! -name .installed-sha256 -exec shasum -a 256 {} + |
    LC_ALL=C sort | shasum -a 256
)

if [[ "$CACHE_HIT" == true ]]; then
  if [[ -s "$prefix/.installed-sha256" ]] && digest | cmp -s - "$prefix/.installed-sha256"; then
    echo "Verified cached dependencies"
    exit 0
  fi
  echo "::warning::Invalid dependency cache. Rebuilding locally. Delete the immutable cache entry to refresh it."
fi

# A failed or partial restore can leave files even on a miss.
rm -rf -- "$prefix"
cmake --preset "$PRESET" -DVERIFYTAPN_REUSE_DEPENDENCIES=OFF -DVERIFYTAPN_UNFOLD_REVISION="$REVISION"
cmake --build --preset "$PRESET-deps"
digest > "$prefix/.installed-sha256"
