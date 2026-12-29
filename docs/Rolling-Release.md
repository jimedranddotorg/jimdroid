# Rolling Release Policy

Neither Jimdroid nor UAS bothers with marketing version numbers. Every build maps directly to the date it was built and the exact commit it came from.

## Format

- **Jimdroid:** `yymmdd-<6commitcode>`
  - Example: `261229-583500`
- **UAS (`jimedranddotorg/uas`):** `api<N>-yymmdd-<6commitcode>`
  - Example: `api34-261229-7141be`

CMake (for Jimdroid) and `scripts/uas-build` (for UAS) compute this automatically using the UTC date and `git rev-parse --short=6 HEAD`. If a tree isn't inside a Git repository yet, the hash falls back to `nogit0` so you can always spot an untracked snapshot.

Check your running version anytime:

```bash
jimdroid version
```

## Quality & Review Standard: Little Meat Proxy (LMP)

We welcome LLM-assisted commits, as long as a human stays genuinely responsible for the code. Inspired by [nomeatproxy.com](https://github.com/RobeyBeswick/nomeatproxy), **Little Meat Proxy (LMP)** means:

- Read and understand what you commit before pushing it.
- Verify behavior with real builds and tests—no fake stubs pretending to work.
- Don't commit placeholder bugs or LLM-generated filler images.
- Keep diffs clean, readable, and focused.

If a PR looks rushed or broken, we'll ask for a revision rather than merging it and hoping for the best.

## Reusable `skills.sh` Policies

Both policies are published as standalone AgentSkills you can reuse in any project:

- [jims-rolling-release](../skills/jims-rolling-release/SKILL.md) — `yymmdd-<6commitcode>` (and tiered `<tier>-yymmdd-<6commitcode>`) versioning for CMake, Makefile, shell, CI, and packaging.
- [little-meat-proxy](../skills/little-meat-proxy/SKILL.md) — global LMP review policy keeping LLMs and human critical thinking working together.
