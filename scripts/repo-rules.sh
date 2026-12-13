#!/usr/bin/env bash
# Ropeaway's repository rules (the owner's, 2026-12-13), checked by .githooks/ and .github/workflows/repo-rules.yml.
#
#   1. Every commit is authored by Tanjid Islam <tanjid.islam@alumni.utoronto.ca>. The committer is the same person,
#      or GitHub itself (web edits, "Update branch", squash merges).
#   2. No co-author or tool trailers: no "Co-authored-by:", "the agent-Session:", "Generated with ..." lines.
#      Credit for code from other projects goes in docs/CREDITS.md, never in a trailer.
#   3. Branches are tanjid/<type>/<short-name>: type is feat, fix, docs, perf, refactor, test or chore; the name is
#      lower case words joined by hyphens.
#
# Usage:
#   scripts/repo-rules.sh branch <name>          check a branch name
#   scripts/repo-rules.sh message <file>         check a commit message file (commit-msg hook)
#   scripts/repo-rules.sh ident                  check the author and committer git would use now
#   scripts/repo-rules.sh commits <rev-range>    check every commit in a range (pre-push hook, CI)
#   scripts/repo-rules.sh fix-identity           set this clone's user.name, user.email and core.hooksPath
set -u

NAME="Tanjid Islam"
EMAIL="tanjid.islam@alumni.utoronto.ca"
BRANCH_RE='^tanjid/(feat|fix|docs|perf|refactor|test|chore)/[a-z0-9]+(-[a-z0-9]+)*$'
TRAILER_RE='^[[:space:]]*(co-authored-by|agent-session|generated-by)[[:space:]]*:|generated with \[?agent|noreply@agent-sdk\.com'

fail=0
err() { echo "repo-rules: $*" >&2; fail=1; }

check_branch() {
  local b="$1"
  case "$b" in main|datapacks) return 0 ;; esac
  if ! [[ "$b" =~ $BRANCH_RE ]]; then
    err "branch '$b' must be tanjid/<feat|fix|docs|perf|refactor|test|chore>/<short-name> (lower case, hyphens)"
  fi
}

check_message_text() {
  local where="$1" text="$2"
  local bad
  bad=$(printf '%s\n' "$text" | grep -v '^#' | grep -iE "$TRAILER_RE" || true)
  if [ -n "$bad" ]; then
    err "$where: remove these lines (no co-author or tool trailers; credit goes in docs/CREDITS.md):"
    printf '    %s\n' "$bad" >&2
  fi
}

check_ident() {
  local who="$1" ident="$2"
  local n="${ident%% <*}" e
  e="${ident#*<}"; e="${e%%>*}"
  if [ "$n" != "$NAME" ] || [ "$e" != "$EMAIL" ]; then
    if [[ "$who" == *committer ]] && [ "$e" = "noreply@github.com" ]; then return 0; fi
    err "$who is '$n <$e>', must be '$NAME <$EMAIL>' (run: scripts/repo-rules.sh fix-identity)"
  fi
}

check_commits() {
  local sha an ae cn ce
  while IFS=$'\t' read -r sha an ae cn ce; do
    [ -z "$sha" ] && continue
    check_ident "commit ${sha:0:8} author" "$an <$ae>"
    check_ident "commit ${sha:0:8} committer" "$cn <$ce>"
    check_message_text "commit ${sha:0:8}" "$(git log -1 --format=%B "$sha")"
  done < <(git log --no-merges --format='%H%x09%an%x09%ae%x09%cn%x09%ce' "$@")
}

case "${1:-}" in
  branch) check_branch "${2:?branch name}" ;;
  message) check_message_text "commit message" "$(cat "${2:?message file}")" ;;
  ident)
    check_ident author "$(git var GIT_AUTHOR_IDENT | sed 's/> .*/>/')"
    check_ident committer "$(git var GIT_COMMITTER_IDENT | sed 's/> .*/>/')" ;;
  commits) shift; check_commits "${@:?rev range}" ;;
  fix-identity)
    git config user.name "$NAME"
    git config user.email "$EMAIL"
    git config core.hooksPath .githooks
    echo "repo-rules: this clone now commits as $NAME <$EMAIL> and uses .githooks/" ;;
  *) sed -n '2,20p' "$0"; exit 2 ;;
esac
exit $fail
