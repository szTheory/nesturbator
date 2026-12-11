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

# A git hook exports GIT_DIR and GIT_INDEX_FILE for the parent repository.
# Clear them so a submodule command targets the submodule, not the parent.
sub_git() {
  env -u GIT_DIR -u GIT_WORK_TREE -u GIT_INDEX_FILE -u GIT_PREFIX \
    git -C .planning "$@"
}

if [ -n "$(sub_git status --porcelain)" ]; then
  message=$(head -n 1 "$(git rev-parse --git-dir)/COMMIT_EDITMSG" 2>/dev/null || true)
  [ -n "$message" ] || message="planning: sync"
  sub_git add -A
  sub_git -c core.hooksPath=/dev/null commit -q -m "$message"
fi

git add .planning

if [ "$mode" = "--commit" ] && ! git diff --cached --quiet -- .planning; then
  git commit -q -m "chore(planning): sync private planning submodule" -- .planning
fi
