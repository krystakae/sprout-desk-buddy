# Project Rules for Sprout Desk Buddy

## Punctuation Style (Strict)
- NEVER use em dashes (U+2014) or en dashes (U+2013) anywhere in this repository: not in `README.md`, `docs/`, UI text, HTML/JS/CSS, Python, C++ firmware, comments, PowerShell scripts, GitHub Release notes, commit messages, or chat replies.
- Use standard ASCII hyphens (`-`), colons (`:`), commas, parentheses, or separate sentences instead.

## Git Sync Before Coding (Required)
- Multiple collaborators work on this repository (including HouseOfBugs). ALWAYS check GitHub for upstream changes BEFORE editing code or starting a coding task.
- Run `git fetch origin --tags` and compare local `HEAD` against `origin/main` (along with `git status --short`).
- If the local branch is behind `origin/main` and the working tree is clean, run `git pull --ff-only origin main` first before making changes.
- If there are local uncommitted changes or diverged commits, stop and warn the user before merging or rebasing so collaborator work is never overwritten.
- Stay synced on both ends before pushing commits or publishing releases.

## Keep README and Images Up to Date
- Whenever features, characters, UI controls, or setup steps change in a way that affects `README.md`, ALWAYS update `README.md` and any affected images under `docs/images/` (such as `docs/images/sprout-banner.png`) in the same task.

## Versioning Convention
- Use `+0.0.1` patch increments (for example, `1.3.0` -> `1.3.1` -> `1.3.2`) by default unless the user explicitly asks for a larger bump for a major update.
