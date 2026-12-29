---
name: jimdroid-docker-nftables
description: "Generate and review nftables rules for Docker and LXC coexistence."
license: "GPL-2.0-or-later"
metadata:
  category: "Networking"
  repo: "jimedranddotorg/jimdroid"
---

# Jimdroid Docker Nftables

Generate and review nftables rules for Docker and LXC coexistence.

## Source of Truth

- `docs/Docker-Coexistence.md`
- `include/jimdroid/docker_coexist.hpp`

## When to Use

Use on hosts with Docker active alongside Jimdroid.

## Procedure

1. Run `./build/jimdroid docker-rules`.

## Verification

Inspect rules for CIDR overlap, MTU, and port 53 safety.

## Notes

Follow AGENTS.md: verify against actual files, compiler output, and tests.
