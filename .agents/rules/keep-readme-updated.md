---
trigger: always_on
---

# Keep README, Images, and Versioning Up to Date

- Whenever features, characters, UI controls, or setup steps change in a way that affects `README.md`, ALWAYS update `README.md` and any affected images under `docs/images/` (such as `docs/images/sprout-banner.png`) in the same task.
- Use `+0.0.1` patch increments (for example, `1.3.0` -> `1.3.1` -> `1.3.2`) by default unless the user explicitly asks for a larger bump for a major update.
