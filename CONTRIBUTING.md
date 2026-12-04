# Contributing to uBitx V6 (VU3IXC fork)

## Branch naming

Every branch must start with one of three prefixes:

| Prefix | Use for |
|--------|---------|
| `bug-` | Bug fixes |
| `feature-` | New functionality |
| `chore-` | Maintenance: version bumps, README updates, config changes |

**Example:** `bug-fix-vfo-border`, `feature-add-callsign`, `chore-update-readme`

PRs from branches that do not follow this convention will fail the branch name check and cannot be merged.

## Raising a PR

1. Create a branch from `main` with the correct prefix
2. Make your changes (one fix or feature per branch)
3. Update `README.md` — add a row to the appropriate table (Optimizations, Bugs Fixed, or New Features). Use `—` as the placeholder in the **Version** column — the CI workflow fills it in automatically on merge.
4. Commit with a two-line message:
   ```
   git commit -m "Bug: Short summary" -m "Longer description of what and why."
   ```
   The commit summary and description are stored in git history (`git log`) — they do not appear in the PR description.
5. Push and open a PR on GitHub
   - GitHub pre-fills the PR title with your commit summary
   - GitHub pre-fills the PR body with the template — do not add anything above `## Summary`
6. Use the correct PR template — fill in every section:
   - Bug fix → use the default template
   - New feature → select `PULL_REQUEST_TEMPLATE/feature.md`
   - Chore → select `PULL_REQUEST_TEMPLATE/chore.md`
7. Fill in every section — do not leave any `<!-- -->` placeholder comments in the body
8. PR title must match the branch prefix:
   - `Bug: ...` for `bug-` branches
   - `Feature: ...` for `feature-` branches
   - `Chore: ...` for `chore-` branches

## What happens automatically

Once your PR is opened:
- The correct label (`bug`, `feature`, or `chore`) is applied based on branch name
- The PR is assigned to you
- Branch name and PR title/body are checked — the PR cannot be merged if either fails

When any source file (`.cpp`, `.h`, `.ino`) changes and the PR is merged:
- CI compiles the sketch and publishes a flash/RAM size table to the job summary
- The flash and RAM size badges in the README are updated automatically
- The firmware version in `ubitx.h` is bumped manually by the maintainer via workflow dispatch (`bug-`/`chore-` → patch, `feature-` → minor) and the `—` placeholder in your README row is replaced with the new version number

## Checklist before opening a PR

- [ ] Branch name starts with `bug-`, `feature-`, or `chore-`
- [ ] PR title starts with `Bug:`, `Feature:`, or `Chore:`
- [ ] README updated
- [ ] Compiled successfully on Arduino IDE
- [ ] Tested on radio
