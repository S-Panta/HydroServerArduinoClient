#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"

# Download the theme only if it isn't there yet
if [ ! -d doxygen-awesome-css ]; then
  git clone --depth 1 --branch v2.4.2 https://github.com/jothepro/doxygen-awesome-css
fi

doxygen Doxyfile
touch docs/doxygen/html/.nojekyll