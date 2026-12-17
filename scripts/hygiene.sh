#!/bin/sh
# Repository hygiene for a public repo: no personal data, no game images, no
# binary file the test-ROM manifest does not list, and no chain-mode GSD
# settings in anything that gets committed or pushed.
#
#   scripts/hygiene.sh --staged             the commit being made   (pre-commit)
#   scripts/hygiene.sh --tree               every file git would track  (CI)
#   scripts/hygiene.sh --history [revs...]  commits; default --all
#   scripts/hygiene.sh --push               what a push sends         (pre-push)
#
# --push reads git's pre-push lines on stdin ("local-ref local-sha remote-ref
# remote-sha") and scans the commits of the local tips that are not on origin.
#
# Findings name the rule and the file, never the matched text, so the output is
# safe to paste anywhere. Exit status is 1 if anything was found.
set -eu

# The C locale for every command: under a UTF-8 locale grep -I takes bytes
# that are not valid UTF-8 as binary and skips the file, so Latin-1 or other
# non-UTF-8 text would pass the home-path and address scans. In the C locale
# only a NUL byte makes a file binary.
LC_ALL=C
export LC_ALL

# Path quoting off: git would otherwise print a name with bytes above 0x7F as
# a C-quoted string, which names no file, so the file would go unscanned.
git() { command git -c core.quotePath=false "$@"; }

cd "$(git rev-parse --show-toplevel)"

SELF=scripts/hygiene.sh
MANIFEST=tests/roms/manifest.txt
fail=0
found() { printf 'hygiene: %s: %s\n' "$1" "$2" >&2; fail=1; }

# A home directory names a person. Hosted CI runner homes are the exception.
HOME_PATH='(/Users/|/home/)[A-Za-z0-9._-]+|[A-Za-z]:\\Users\\[A-Za-z0-9._-]+|-Users-[A-Za-z0-9._]+-'
HOME_OK='(/Users/|/home/)runner'
# Any address except GitHub noreply, documentation domains and SSH remotes.
EMAIL='[A-Za-z0-9._%+-]+@[A-Za-z0-9-]+(\.[A-Za-z0-9-]+)*\.[A-Za-z][A-Za-z]+'
EMAIL_OK='@users\.noreply\.github\.com|noreply@github\.com|@example\.(com|org|net)|git@github\.com'
# Commit messages may also carry the AI co-author trailer's noreply address.
MESSAGE_EMAIL_OK="$EMAIL_OK|noreply@anthropic\\.com"
ROM_NAME='\.(nes|fds|unf|unif|nsf|nsfe|sav|srm|state)$'

# stdin is text. True if some line matches $1 and does not match $2.
leaks() { grep -I -E -e "$1" | grep -v -E -e "$2" | grep -q .; }

# True if $1 is the first field of a line in the test-ROM manifest.
in_manifest() { [ -f "$MANIFEST" ] && awk -v p="$1" '$1 == p { f = 1 } END { exit !f }' "$MANIFEST"; }

# A submodule is a gitlink, not a readable file. Its contents live in the
# private planning repository and are not part of this public scan.
is_submodule() {
  git ls-files -s -- "$1" 2>/dev/null | awk '$1 == "160000" { found = 1 } END { exit !found }'
}

# A historical snapshot is judged by the manifest that shipped with it. A
# fixture can be retired or relocated later without making its earlier,
# documented commit invalid.
in_manifest_at() { git show "$1:$MANIFEST" 2>/dev/null | awk -v p="$2" '$1 == p { f = 1 } END { exit !f }'; }

# $1 is a path; $2 is a command that prints that path's content. A file whose
# content cannot be read is a finding, so the scan fails closed.
check_file() {
  [ "$1" = "$SELF" ] && return 0
  is_submodule "$1" && return 0
  if ! $2 "$1" >/dev/null 2>&1; then
    found 'cannot read file' "$1"
    return 0
  fi
  if printf '%s\n' "$1" | grep -q -i -E -e "$ROM_NAME" && ! in_manifest "$1"; then
    found 'game image by name' "$1"
  fi
  magic=$($2 "$1" 2>/dev/null | head -c 4 | od -An -tx1 | tr -d ' \n')
  case $magic in
    4e45531a | 4644531a) in_manifest "$1" || found 'game image by content' "$1" ;;
  esac
  # A file git treats as binary (a NUL byte, which grep -I also keys on in the
  # C locale set above) must be listed in the manifest. This also stops save states, raw
  # dumps and screenshots (ENGINEERING section 7).
  size=$($2 "$1" 2>/dev/null | head -c 1 | wc -c | tr -d ' ')
  if [ "$size" != 0 ] && ! $2 "$1" 2>/dev/null | grep -I -q '' && ! in_manifest "$1"; then
    found 'binary file not in manifest' "$1"
  fi
  if $2 "$1" 2>/dev/null | leaks "$HOME_PATH" "$HOME_OK"; then found 'home directory path' "$1"; fi
  if $2 "$1" 2>/dev/null | leaks "$EMAIL" "$EMAIL_OK"; then found 'email address' "$1"; fi
}

# $1 is a newline-separated list; $2 as in check_file. The lists come from git
# NUL-separated, so no name is quoted; a name holding a newline splits into
# parts that name no file, and each part fails closed in check_file.
check_files() {
  old_ifs=$IFS
  IFS='
'
  set -f
  for f in $1; do check_file "$f" "$2"; done
  set +f
  IFS=$old_ifs
}

# Chaining GSD steps is off for this project. The live config is what governs,
# so the working-tree file is checked. NESTURBATOR_ALLOW_CHAIN=1 bypasses this
# for a run the owner has chosen to chain.
check_stop_policy() {
  [ "${NESTURBATOR_ALLOW_CHAIN:-0}" = 1 ] && return 0
  [ -f .planning/config.json ] || return 0
  grep -q -E '"mode"[[:space:]]*:[[:space:]]*"interactive"' .planning/config.json ||
    found 'GSD mode is not interactive' .planning/config.json
  if grep -q -E '"(auto_advance|_auto_chain_active)"[[:space:]]*:[[:space:]]*true' .planning/config.json; then
    found 'GSD auto-advance or chain flag is on' .planning/config.json
  fi
}

check_identity() { # $1 is an email; $2 says where it came from
  case $1 in
    *@users.noreply.github.com | noreply@github.com) ;;
    *) found 'commit identity is not a noreply address' "$2" ;;
  esac
}

# Keep vector JSON tracked data below the sample-fixture budget, excluding
# untracked build caches. Check the index, working tree and every commit.
check_vector_json_budget() {
  budget_mode=$1
  budget_ref=${2:-}
  total=0
  if [ "$budget_mode" = commit ]; then
    budget_files=$(git ls-tree -r --name-only "$budget_ref" -- tests/vectors)
  else
    budget_files=$(git ls-files --cached -- tests/vectors)
  fi
  for budget_file in $budget_files; do
    case $budget_file in tests/vectors/*.json) ;; *) continue ;; esac
    case $budget_mode in
      staged) budget_size=$(git cat-file -s ":$budget_file" 2>/dev/null || echo 0) ;;
      tree)
        if [ -f "$budget_file" ]; then
          budget_size=$(wc -c <"$budget_file" | tr -d ' ')
        else
          budget_size=$(git cat-file -s ":$budget_file" 2>/dev/null || echo 0)
        fi
        ;;
      commit) budget_size=$(git cat-file -s "$budget_ref:$budget_file" 2>/dev/null || echo 0) ;;
    esac
    case $budget_size in *[!0-9]*|'') budget_size=0 ;; esac
    total=$((total + budget_size))
  done
  [ "$total" -le 65536 ] || found 'tracked vector JSON exceeds 65536 bytes' "tests/vectors/*.json ($total bytes)"
}

# Scan one commit: its tree, its message and the binary files it changes.
scan_commit() {
  c=$1
  if git grep -I -h -E -e "$HOME_PATH" "$c" -- . ":!$SELF" 2>/dev/null | grep -v -E -e "$HOME_OK" | grep -q .; then
    found 'home directory path' "commit $c"
  fi
  if git grep -I -h -E -e "$EMAIL" "$c" -- . ":!$SELF" 2>/dev/null | grep -v -E -e "$EMAIL_OK" | grep -q .; then
    found 'email address' "commit $c"
  fi
  # A squash merge copies the pull request's title and body into the
  # message, so messages are scanned as well.
  if git log -1 --format=%B "$c" | leaks "$HOME_PATH" "$HOME_OK"; then
    found 'home directory path' "message of $c"
  fi
  if git log -1 --format=%B "$c" | leaks "$EMAIL" "$MESSAGE_EMAIL_OK"; then
    found 'email address' "message of $c"
  fi
  # --numstat shows a binary file's line counts as "-".
  for b in $(git diff-tree -r --root --no-commit-id --numstat "$c" |
    awk -F '\t' '$1 == "-" && $2 == "-" { print $3 }'); do
    [ "$b" = "$SELF" ] && continue
    # A submodule entry is a commit, not a file; skip it.
    if [ "$(git cat-file -t "$c:$b" 2>/dev/null)" = commit ]; then continue; fi
    if git cat-file -e "$c:$b" 2>/dev/null; then
      in_manifest_at "$c" "$b" || found 'binary file not in manifest' "$b (in history)"
    fi
  done
  for n in $(git ls-tree -r --name-only "$c" | grep -i -E -e "$ROM_NAME" || true); do
    in_manifest_at "$c" "$n" || found 'game image by name' "$n (in history)"
  done
  check_vector_json_budget commit "$c"
}

# Scan the commits "git rev-list $@" selects, and the identities on them.
scan_commits() {
  commits=$(git rev-list "$@")
  [ -n "$commits" ] || return 0
  for c in $commits; do scan_commit "$c"; done
  for e in $(git log "$@" --format='%ae%n%ce' | sort -u); do check_identity "$e" 'history'; done
}

staged_show() { git show ":$1"; }
# A tracked file deleted from the working tree is still read from the index.
tree_show() { if [ -f "$1" ]; then cat "$1"; else git show ":$1"; fi; }

mode=${1:---tree}
[ $# -gt 0 ] && shift
case $mode in
  --staged)
    check_files "$(git diff --cached --name-only -z --diff-filter=ACMR | tr '\0' '\n')" staged_show
    check_stop_policy
    check_identity "$(git var GIT_AUTHOR_IDENT | sed -E 's/.*<([^>]*)>.*/\1/')" 'author'
    check_identity "$(git var GIT_COMMITTER_IDENT | sed -E 's/.*<([^>]*)>.*/\1/')" 'committer'
    check_vector_json_budget staged
    ;;
  --tree)
    check_files "$(git ls-files -z --cached --others --exclude-standard | tr '\0' '\n')" tree_show
    check_stop_policy
    check_vector_json_budget tree
    ;;
  --history)
    [ $# -gt 0 ] || set -- --all
    scan_commits "$@"
    ;;
  --push)
    tips=
    # The last line may have no newline; read then fails but sets the fields.
    while read -r lref lsha rref rsha || [ -n "$lref" ]; do
      [ -n "$lref" ] || continue
      if [ -z "$rsha" ]; then
        found 'malformed pre-push line' 'stdin'
        continue
      fi
      # An all-zero local sha deletes the remote ref and sends nothing.
      case $lsha in *[!0]*) tips="$tips $lsha" ;; esac
    done
    # With no tips, git rev-list and git log must not run: they would fail or
    # fall back to HEAD.
    if [ -n "$tips" ]; then scan_commits $tips --not --remotes=origin; fi
    ;;
  *)
    printf 'usage: %s --staged | --tree | --history [rev-list args] | --push\n' "$0" >&2
    exit 2
    ;;
esac

exit "$fail"
