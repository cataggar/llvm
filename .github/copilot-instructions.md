# Copilot Instructions for `cataggar/llvm`

## Branch Layout

- `mirror` (default) is an **orphan branch** containing only fork CI, patches, devcontainer, and Copilot config (no LLVM source).
- `main` tracks upstream `llvm/llvm-project` `main`. **Always cut upstream LLVM patch branches from `main` (or `upstream/main`), never from `mirror`.**

## LLVM Project Contribution & AI Tool Use Policy

Every contribution intended for upstream `llvm/llvm-project` must comply with LLVM's official policies (`llvm/docs/AIToolPolicy.md`, `DeveloperPolicy.md`, `Contributing.md`, `GitHub.md`):

- **Disclosure trailer**: For `llvm-project` commits, always include this trailer at the end of the commit message:

  ```text
  Assisted-by: GitHub Copilot
  ```

  When carrying forward another author's stalled or closed PR, also preserve attribution with `Co-authored-by: Name <email>`.
- **No autonomous upstream actions**: Never open PRs, post comments, file issues, or submit reviews on `llvm/llvm-project` (or LLVM Discourse) without explicit human review and action. Stage branches, commits, and test evidence in `cataggar/llvm` only.
- **Human-written upstream PR descriptions**: Upstream LLVM PR descriptions must be **100% human-written** (not AI-generated, and not AI-drafted then edited). When preparing a patch for upstream, provide a concise **Human Review Brief** (problem, root cause, design trade-offs, test commands/results, and suggested reviewers) so the human can review every line and write the PR description in their own words.
- **Labelled AI text elsewhere**: Any AI-generated analysis posted to an upstream issue, PR comment, or Discourse thread must be explicitly labelled and separated from human-written text (e.g., inside a `<details>` block).
- **Never work on `good first issue`**: LLVM strictly forbids using AI tools on issues labeled `good first issue`.
- **Anti-extractive golden rule**: Value to LLVM must exceed maintainer review cost. Keep changes small, isolated, and single-commit — decompose larger work (such as new target support) into clean stacked PRs, each with targeted `FileCheck` or unit tests, `-DLLVM_ENABLE_ASSERTIONS=ON`, and `git clang-format`.
- **Git & commit hygiene**:
  - Do not tag `@username` inside commit messages or PR descriptions (CC 2–3 maintainers from `*/Maintainers.md` in a PR comment instead).
  - Do not force-push an open upstream PR branch during review; push fixup commits and let GitHub squash-and-merge.
  - Ensure a public GitHub email is configured on commits (required for LLVM buildbot notifications).

## Upstream Patch Workflow Skill

For Codespace CMake/Ninja builds, `llvm-lit` testing, `clang-format`, stacked PR decomposition, and pre-upstream checklists, load the `llvm-upstream-pr` skill (`.github/skills/llvm-upstream-pr/SKILL.md`, installed into `~/.copilot/skills/llvm-upstream-pr/` in Codespaces so it remains available on `main`-based branches).

