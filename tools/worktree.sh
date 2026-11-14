#!/bin/bash
# Create a private worktree and branch for one piece of work.
#   tools/worktree.sh <tag> [base-branch]
# Creates branch w/<tag> from <base-branch> (default: integration if it exists, else main) in
# ../lr2-wt/<tag>, next to the main checkout, and prints the path. Remove with:
#   git worktree remove ../lr2-wt/<tag> && git branch -D w/<tag>
set -e
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
shared="$(cd "$(git -C "$root" rev-parse --path-format=absolute --git-common-dir)/.." && pwd)"
tag="$1"; [ -n "$tag" ] || { echo "usage: tools/worktree.sh <tag> [base-branch]"; exit 1; }
base="$2"
if [ -z "$base" ]; then
  if git -C "$shared" show-ref --verify --quiet refs/heads/integration; then base=integration; else base=main; fi
fi
dir="$(dirname "$shared")/lr2-wt/$tag"
mkdir -p "$(dirname "$dir")"
git -C "$shared" worktree add -q -b "w/$tag" "$dir" "$base"
echo "$dir"
