#!/bin/sh
# Keep the private planning submodule and the public pointer in step.
#
#   --stage   commit dirty planning files and stage the pointer (pre-commit)
#   --commit  also create a pointer-only commit when nothing else will carry
#             it (pre-push)
#
# The planning repository is private; none of this runs in CI.
set -eu

root=$(git rev-parse --show-toplevel)
cd "$root"

mode=${1:---stage}
case $mode in
  --stage|--commit) ;;
  *)
    echo "usage: $0 [--stage|--commit]" >&2
    exit 2
    ;;
esac

if [ ! -e .planning/.git ]; then
  echo "planning: submodule is not initialized; skipping"
  exit 0
fi

if [ -n "$(git -C .planning status --porcelain)" ]; then
  message=$(head -n 1 "$(git rev-parse --git-dir)/COMMIT_EDITMSG" 2>/dev/null || true)
  [ -n "$message" ] || message="planning: sync"
  git -C .planning add -A
  git -C .planning -c core.hooksPath=/dev/null commit -q -m "$message"
fi

git add .planning

if [ "$mode" = "--commit" ] && ! git diff --cached --quiet -- .planning; then
  git commit -q -m "chore(planning): sync private planning submodule" -- .planning
fi
