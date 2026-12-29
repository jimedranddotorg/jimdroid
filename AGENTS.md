# AGENTS.md — Jimdroid

## Rules
1. **Little Meat Proxy (LMP) Policy:** Human critical thinking stays in the loop. Do not blindly accept LLM output.
2. **No AI slop:** Do not introduce placeholder bugs, dead stubs pretending to work, or LLM-generated filler images.
3. **LLM-generated commits:** Allowed only when reviewed, clean, tested, and free of broken code. Ask for revisions if anything looks broken.
4. **Language & Build:** Pure C++20/23 core daemon & CLI built with CMake. License: GPL-2.0-or-later.
5. **Reference Sources:** `refrences/` (9 repos) and `/home/jimedrand/Git/minder/` (C headers in `include/`).
6. **Rolling Release:** Tag format `yymmdd-<6commitcode>`.
