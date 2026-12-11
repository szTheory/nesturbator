#!/bin/sh
# Initialize the private planning submodule. Requires access to the private
# repository; CI and ordinary code work do not need it.
set -eu

root=$(git rev-parse --show-toplevel)
cd "$root"

if [ -e .planning/.git ]; then
  echo "planning: submodule already initialized"
  exit 0
fi

git submodule update --init .planning
git -C .planning checkout main 2>/dev/null || true
echo "planning: initialized at $(git -C .planning rev-parse --short HEAD)"
