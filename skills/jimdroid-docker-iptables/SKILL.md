---
name: jimdroid-docker-iptables
description: "Generate idempotent iptables/DOCKER-USER coexistence rules."
license: "GPL-2.0-or-later"
metadata:
  category: "Networking"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Docker Iptables

Generate idempotent iptables/DOCKER-USER coexistence rules.

## Source of Truth

- `docs/Docker-Coexistence.md`
- `include/jimdroid/docker_coexist.hpp`

## When to Use

Use on legacy iptables Docker hosts.

## Procedure

1. Run `./build/jimdroid docker-rules --iptables`.

## Verification

Confirm teardown command via `--teardown`.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
