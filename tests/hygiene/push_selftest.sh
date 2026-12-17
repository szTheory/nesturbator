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
unset GIT_AUTHOR_NAME GIT_AUTHOR_EMAIL GIT_COMMITTER_NAME GIT_COMMITTER_EMAIL \
  GIT_CONFIG_PARAMETERS GIT_CONFIG_COUNT GIT_OBJECT_DIRECTORY GIT_NAMESPACE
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
# Objects stay loose, so the missing-blob case can remove one.
git config gc.auto 0
git remote add origin "$dir/origin.git"
mkdir .githooks scripts
cp "$src/.githooks/pre-push" .githooks/pre-push
cp "$src/scripts/hygiene.sh" "$src/scripts/check_push_format.py" \
  "$src/scripts/planning-sync.sh" scripts/
chmod +x .githooks/pre-push scripts/*.sh

u=Users
home="/$u/someone"
at=@
mail="someone${at}mail.test"
zero=$(printf '%040d' 0)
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
# git will not push an object it does not have, so these cases hand the scan
# its stdin directly. $1 has no trailing newline.
scan_lines() {
  status=0
  out=$(printf '%s' "$1" | sh scripts/hygiene.sh --push 2>&1) || status=$?
}
refused() { # $1 case name, $2 finding
  [ "$status" != 0 ] || fail "$1: scan passed"
  printf '%s\n' "$out" | grep -q -F -x -e "hygiene: $2" || fail "$1: missing finding: $2"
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

branch planted-binary
printf 'a\000b\n' >'two words.bin'
git add 'two words.bin'
commit -m 'test: binary'
push planted-binary
rejected 'binary file with a space in its name' refs/heads/planted-binary \
  'binary file not in manifest: two words.bin (in history)'
git checkout -q main

# git quotes these names even with core.quotePath=false, so the scan cannot
# look them up and must refuse the commit.
for name in 'x"y.nes' 'b\d.bin'; do
  branch quoted
  printf 'NES\032\000\n' >"$name"
  git add -- "$name"
  commit -m 'test: quoted name'
  c=$(git rev-parse HEAD)
  push quoted
  rejected "quoted file name $name" refs/heads/quoted \
    "cannot scan: quoted file name in commit $c"
  git checkout -q main
  git branch -q -D quoted
done

# A file added while resolving a merge is in no single-parent diff.
branch merge-side
add_file side.txt 'side' 'test: side'
branch merged
add_file ours.txt 'ours' 'test: ours'
git -c core.hooksPath=/dev/null merge -q --no-ff --no-commit merge-side >/dev/null 2>&1
printf 'a\000b\n' >evil.bin
git add evil.bin
commit -m 'test: merge'
push merged
rejected 'binary file added by a merge commit' refs/heads/merged \
  'binary file not in manifest: evil.bin (in history)'
git checkout -q main

# The tags point at main, which is on origin: only the tag object is new.
git tag -a bad-message -m "seen at $home by $mail" main
t=$(git rev-parse bad-message)
push refs/tags/bad-message
rejected 'bad tag message' refs/tags/bad-message "home directory path: tag $t"
rejected 'bad tag address' refs/tags/bad-message "email address: tag $t"

GIT_COMMITTER_EMAIL=$mail git tag -a bad-tagger -m 'clean' main
t=$(git rev-parse bad-tagger)
push refs/tags/bad-tagger
rejected 'bad tagger' refs/tags/bad-tagger \
  "commit identity is not a noreply address: tagger of $t"

git tag -a outer -m 'clean' bad-message 2>/dev/null
t=$(git rev-parse bad-message)
push refs/tags/outer
rejected 'tag of a bad tag' refs/tags/outer "home directory path: tag $t"

git tag -a of-blob -m 'clean' main:README
t=$(git rev-parse of-blob)
push refs/tags/of-blob
rejected 'tag that does not end at a commit' refs/tags/of-blob \
  "pushed object does not end at a commit: $t"

push main:refs/heads/short-lived
accepted 'push of a second ref' refs/heads/short-lived
push :refs/heads/short-lived
[ "$status" = 0 ] || fail 'ref deletion: push rejected'
if on_origin refs/heads/short-lived; then fail 'ref deletion: ref still on origin'; fi
echo "ok: ref deletion"

unknown=1111111111111111111111111111111111111111
scan_lines "refs/heads/x $unknown refs/heads/x $zero"
refused 'unknown sha' "cannot read pushed object: $unknown"
scan_lines "refs/heads/x $unknown"
refused 'short ref line' 'malformed pre-push line: stdin'

# The blob belongs to a commit already on origin, so only the tree scan of the
# new commit reads it, and git grep reports it as it reports "no match".
add_file held.txt 'held' 'test: held'
push main
accepted 'clean push of a later blob' refs/heads/main
add_file after.txt 'after' 'test: after'
blob=$(git rev-parse HEAD:held.txt)
rm -f ".git/objects/$(printf %s "$blob" | cut -c1-2)/$(printf %s "$blob" | cut -c3-)"
if git cat-file -e "$blob" 2>/dev/null; then fail 'missing blob: still readable'; fi
c=$(git rev-parse HEAD)
scan_lines "refs/heads/main $c refs/heads/main $zero"
refused 'missing blob' "cannot scan: commit $c"

# bash 3.2 as /bin/sh exits 0 after a set -u abort when an EXIT trap is set.
awk '/^mode=/ { print ": \"$unbound_probe\"" } { print }' scripts/hygiene.sh >probe.sh
status=0
/bin/sh probe.sh --tree >/dev/null 2>&1 || status=$?
[ "$status" != 0 ] || fail 'unbound variable: scan passed'
echo "ok: unbound variable"

echo "PASS"
