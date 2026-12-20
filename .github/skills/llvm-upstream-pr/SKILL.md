---
name: llvm-upstream-pr
description: Develop, build, test, format, and stage upstream-ready LLVM/Clang/LLD patches in `cataggar/llvm` (especially inside large GitHub Codespaces) in strict compliance with LLVM's `AIToolPolicy.md`, `DeveloperPolicy.md`, `Contributing.md`, and `GitHub.md`.
---

# Upstream LLVM Patch Workflow (`llvm-upstream-pr`)

Use this skill whenever implementing, testing, or preparing an LLVM/Clang/LLD fix or feature in `cataggar/llvm` intended for upstream `llvm/llvm-project`.

## Hard Policy Rules (Upstream LLVM)

Always follow `llvm/docs/AIToolPolicy.md`, `llvm/docs/DeveloperPolicy.md`, `llvm/docs/Contributing.md`, and `llvm/docs/GitHub.md`:

1. **Human in the loop & no autonomous upstream posting**: Never open PRs, post comments, file issues, or submit reviews on `llvm/llvm-project` autonomously. Stage commits and branches in `cataggar/llvm` for the human to review, understand, and submit.
2. **PR descriptions must be 100% human-written**: Never draft an upstream PR description for copy-paste (LLVM's `AIToolPolicy.md` defines "substantially AI-assisted" to include AI-drafted text edited by a human). Instead, finish with a **Human Review Brief** so the contributor can review every line and write their own PR description from scratch.
3. **Commit disclosure trailer**: Always end `llvm-project` commits with:
   ```text
   Assisted-by: GitHub Copilot
   ```
   When carrying forward another contributor's stalled/closed PR, also include their `Co-authored-by:` trailer and confirm they haven't reopened it first.
4. **Never touch `good first issue`**: AI tools are explicitly forbidden on `llvm/llvm-project` issues labeled `good first issue`.
5. **Anti-extractive golden rule**: A PR must be worth more than the maintainer time to review it. Keep every PR small, isolated, single-concern, and backed by minimal `FileCheck` or unit tests. Split larger features (e.g., new target or UEFI support) into a stack of small PRs (10–150 lines each when feasible, following the pattern of `llvm/llvm-project#232699`–`#232706`).
6. **Commit & PR hygiene**:
   - Never include `@username` in commit messages or PR descriptions (build/cherry-pick noise); CC 2–3 maintainers from the relevant `*/Maintainers.md` in a PR comment after opening.
   - Never force-push during active upstream code review — push fixup commits (`git commit --fixup`) and squash on merge.
   - Keep a public email address on git commits (required for LLVM buildbot notifications).
   - If posting AI-assisted analysis to an upstream issue, PR comment, or Discourse thread, explicitly label and separate it (e.g., inside a `<details>` block).

---

## Step 1: Set Up a Clean `main`-Based Worktree (Never Branch From `mirror`)

`cataggar/llvm`'s default `mirror` branch is an orphan branch with no LLVM source. Create a worktree off `upstream/main`:

```bash
# Ensure upstream remote exists (post-create.sh configures this in Codespaces)
git remote get-url upstream >/dev/null 2>&1 || \
  git remote add upstream https://github.com/llvm/llvm-project.git

# Fetch latest upstream main and create an isolated worktree + branch
git fetch --no-tags upstream main
git worktree add ../llvm-work -b <short-kebab-slug> upstream/main
cd ../llvm-work

# Optional: enable LLVM's pre-push sanity hook
ln -sf ../../llvm/utils/git/pre-push.py .git/hooks/pre-push
```

> Never include unrelated fork files in upstream PR branches.

---

## Step 2: Configure a Fast Codespace Build (Assertions ON)

Always enable assertions (`-DLLVM_ENABLE_ASSERTIONS=ON`) and narrow `-DLLVM_TARGETS_TO_BUILD` to the target(s) you are touching so incremental builds take seconds instead of hours. Use `lld` + `ccache` + `RelWithDebInfo` (much lower RAM/disk than `Debug` while keeping full assertions and symbols):

```bash
cmake -G Ninja -B build -S llvm \
  -DCMAKE_BUILD_TYPE=RelWithDebInfo \
  -DCMAKE_C_COMPILER=clang \
  -DCMAKE_CXX_COMPILER=clang++ \
  -DCMAKE_C_COMPILER_LAUNCHER=ccache \
  -DCMAKE_CXX_COMPILER_LAUNCHER=ccache \
  -DLLVM_USE_LINKER=lld \
  -DLLVM_ENABLE_ASSERTIONS=ON \
  -DLLVM_OPTIMIZED_TABLEGEN=ON \
  -DLLVM_PARALLEL_LINK_JOBS=4 \
  -DLLVM_TARGETS_TO_BUILD="X86" \
  -DLLVM_ENABLE_PROJECTS="clang;lld"
```

Adjust `-DLLVM_TARGETS_TO_BUILD` per task (`X86`, `ARM`, `WebAssembly`, `Mips`, `AMDGPU`, or `all` only when validating target-independent IR/DataLayout changes) and drop `clang;lld` from `-DLLVM_ENABLE_PROJECTS` when working purely on LLVM backend codegen.

Build only the tools/tests needed for your inner loop:

```bash
ninja -C build llc opt TargetParserTests      # LLVM-only inner loop
ninja -C build llc clang lld DataLayoutTests  # LLVM + Clang + LLD
```

---

## Step 3: Write Minimal Targeted Tests & Validate

- Add/update focused tests in `llvm/test/`, `clang/test/`, `lld/test/`, or `*/unittests/`.
- Prefer `llvm-reduce` to shrink large reproducers before adding a regression test.
- Prefer `llvm/utils/update_llc_test_checks.py` / `update_test_checks.py` where the surrounding test directory uses auto-generated `FileCheck` lines.
- Pass `-verify-machineinstrs` on backend `llc` tests whenever applicable.
- Run targeted `llvm-lit` suites first, then widen to the touched component:

```bash
./build/bin/llvm-lit -v llvm/test/CodeGen/X86/my-new-test.ll
./build/bin/llvm-lit -v llvm/test/CodeGen/X86/
./build/unittests/TargetParser/TargetParserTests
```

- Check if a user-facing change (new target, CLI flag, breaking behavior) belongs in `llvm/docs/ReleaseNotes.md` or `clang/docs/ReleaseNotes.md`.

---

## Step 4: Format, Inspect Diff & Commit Cleanly

1. Format **only** your changed lines with `git clang-format` (if formatting an untouched enum creates noisy diffs, keep formatting separate per `Contributing.md`):
   ```bash
   git clang-format upstream/main
   ```
2. Verify zero unrelated edits, zero private links/paths, and clean build/test pass after formatting:
   ```bash
   git diff --stat upstream/main
   ```
3. Commit as a single self-contained commit (or one clean branch per PR in a stack) with `[Component]` tag prefix and `Assisted-by: GitHub Copilot` trailer:
   ```bash
   git commit -m "[X86] Short imperative summary

   Concise rationale explaining why this change is needed.

   Assisted-by: GitHub Copilot"
   ```
4. Push the branch to `origin` (`cataggar/llvm`), **not** `upstream`:
   ```bash
   git push -u origin <short-kebab-slug>
   ```

---

## Step 5: Deliver a Human Review Brief (Not an Upstream PR Description)

When finishing a session, present a concise **Human Review Brief** covering:
- **Changed files & diff summary**: What each file changes and why.
- **Key invariants / edge cases**: Anything subtle a reviewer is likely to ask about (so the human can answer review questions confidently).
- **Exact validation run**: CMake flags, `ninja` targets, and `llvm-lit` / unit-test pass counts.
- **Suggested upstream reviewers**: 2–3 handles looked up from `llvm/Maintainers.md`, `clang/Maintainers.md`, or `git log` on the touched files (for the human to CC in a PR comment).
- **Stack order** (if part of a multi-PR series) and any coordination checks needed before opening the upstream PR.
