#!/bin/sh
# Shows that the pre-push hook scans what a push sends. It builds a bare
# repository as origin and a work repository holding copies of the hook and its
# scripts, then runs real pushes.
#
#   push_selftest.sh <repository root> <scratch dir>
#
# Planted home paths and addresses are assembled at run time so this file holds
# neither and passes the scan itself. Only non-C files are pushed, so no
# formatter is needed.
set -eu

src=$1
dir=$2
unset GIT_DIR GIT_WORK_TREE GIT_INDEX_FILE GIT_PREFIX
GIT_CONFIG_GLOBAL=/dev/null
GIT_CONFIG_NOSYSTEM=1
export GIT_CONFIG_GLOBAL GIT_CONFIG_NOSYSTEM

rm -rf "$dir"
mkdir -p "$dir"
git init -q --bare "$dir/origin.git"
git init -q "$dir/work"
cd "$dir/work"
git symbolic-ref HEAD refs/heads/main
git config user.name Fixture
git config user.email fixture@users.noreply.github.com
git config core.hooksPath .githooks
git remote add origin "$dir/origin.git"
mkdir .githooks scripts
cp "$src/.githooks/pre-push" .githooks/pre-push
cp "$src/scripts/hygiene.sh" "$src/scripts/check_push_format.py" \
  "$src/scripts/planning-sync.sh" scripts/
chmod +x .githooks/pre-push scripts/*.sh

u=Users
home="/$u/someone"
out=

fail() {
  printf '%s\n' "$out"
  echo "FAIL: $1"
  exit 1
}
# Fixtures are committed with hooks off; only the pushes run the hook.
commit() { git -c core.hooksPath=/dev/null commit -q "$@"; }
add_file() { # $1 name, $2 content, $3 message
  printf '%s\n' "$2" >"$1"
  git add -- "$1"
  commit -m "$3"
}
branch() { git checkout -q -b "$1" main; }
push() {
  status=0
  out=$(git push origin "$@" 2>&1) || status=$?
}
on_origin() { git --git-dir="$dir/origin.git" rev-parse -q --verify "$1" >/dev/null; }
accepted() { # $1 case name, $2 remote ref that must now exist
  [ "$status" = 0 ] || fail "$1: push rejected"
  on_origin "$2" || fail "$1: $2 is not on origin"
  echo "ok: $1"
}
rejected() { # $1 case name, $2 remote ref that must be absent, $3 finding
  [ "$status" != 0 ] || fail "$1: push accepted"
  printf '%s\n' "$out" | grep -q -F -x -e "hygiene: $3" || fail "$1: missing finding: $3"
  if on_origin "$2"; then fail "$1: $2 reached origin"; fi
  echo "ok: $1"
}

add_file README 'base' 'test: base'
push main
accepted 'clean push' refs/heads/main

branch dirty
add_file dirty.txt 'dirty' "test: seen at $home"
git checkout -q main
add_file clean.txt 'clean' 'test: clean'
push main
accepted 'clean push beside a dirty local branch' refs/heads/main
[ "$(git rev-parse main)" = "$(git --git-dir="$dir/origin.git" rev-parse main)" ] ||
  fail 'clean push beside a dirty local branch: origin is behind'

branch planted-message
add_file message.txt 'message' "test: seen at $home"
c=$(git rev-parse HEAD)
push planted-message
rejected 'planted commit message' refs/heads/planted-message \
  "home directory path: message of $c"

branch planted-file
add_file file.txt "seen at $home" 'test: planted file'
c=$(git rev-parse HEAD)
push planted-file
rejected 'planted file' refs/heads/planted-file "home directory path: commit $c"

echo "PASS"
