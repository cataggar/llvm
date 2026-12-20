#!/usr/bin/env bash
set -euo pipefail

# Install LLVM build/test toolchain if missing.
missing=()
for bin in clang clang++ lld clang-format cmake ninja ccache python3; do
  if ! command -v "$bin" >/dev/null 2>&1; then
    missing+=("$bin")
  fi
done

if [ "${#missing[@]}" -gt 0 ] && command -v apt-get >/dev/null 2>&1; then
  SUDO=""
  if command -v sudo >/dev/null 2>&1 && [ "$(id -u)" -ne 0 ]; then
    SUDO="sudo"
  fi
  $SUDO apt-get update -qq
  $SUDO DEBIAN_FRONTEND=noninteractive apt-get install -y -qq \
    clang lld clang-format cmake ninja-build ccache python3
fi

if command -v ccache >/dev/null 2>&1; then
  ccache -M "${CCACHE_MAXSIZE:-20G}" >/dev/null || true
fi

# Install the repo's llvm-upstream-pr skill into user-level Copilot skills so
# it stays available after switching to or adding a worktree on `main`.
if [ -d ".github/skills/llvm-upstream-pr" ]; then
  mkdir -p "$HOME/.copilot/skills/llvm-upstream-pr"
  cp -R .github/skills/llvm-upstream-pr/. "$HOME/.copilot/skills/llvm-upstream-pr/"
fi

# Ensure upstream LLVM remote is configured for clean `main`-based worktrees.
if git rev-parse --is-inside-work-tree >/dev/null 2>&1; then
  if ! git remote get-url upstream >/dev/null 2>&1; then
    git remote add upstream https://github.com/llvm/llvm-project.git
  fi
fi

cat <<'EOF'
LLVM Codespace ready:
  - Installed ~/.copilot/skills/llvm-upstream-pr/ (persists on main-based worktrees)
  - Configured 'upstream' remote -> https://github.com/llvm/llvm-project.git
  - To start an upstream patch worktree off main:
      git fetch --no-tags upstream main
      git worktree add ../llvm-work -b <slug> upstream/main
EOF
