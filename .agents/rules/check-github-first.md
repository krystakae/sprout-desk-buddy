---
trigger: always_on
---

# Check GitHub Before Working on Code

- Multiple collaborators contribute to this repository (including HouseOfBugs). ALWAYS check GitHub for new changes BEFORE editing code or starting a coding task.
- Start by running `git fetch origin --tags`, checking `git status --short`, and comparing local `HEAD` against `origin/main` (for example `git log HEAD..origin/main --oneline`).
- If the local branch is behind `origin/main` and the working tree is clean, pull the latest changes with `git pull --ff-only origin main` before doing any edits.
- If there are local uncommitted changes or diverged commits, pause and tell the user before merging, stashing, or rebasing so nobody's work gets overwritten.
- Before pushing commits or publishing a release, verify again that local `main` is up to date with `origin/main`.
