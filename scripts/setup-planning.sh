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
sub_git() {
  env -u GIT_DIR -u GIT_WORK_TREE -u GIT_INDEX_FILE -u GIT_PREFIX \
    git -C .planning "$@"
}
sub_git checkout main 2>/dev/null || true
echo "planning: initialized at $(sub_git rev-parse --short HEAD)"
