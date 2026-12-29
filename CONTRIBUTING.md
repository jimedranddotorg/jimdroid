# Contributing to Jimdroid

Thanks for taking an interest in Jimdroid and its companion image project, **Universal Android Subsystem (`jimedranddotorg/uas`)**. We built these projects for regular Linux users and developers who want a fast, open alternative to Android's AVD—and we genuinely welcome help from anyone willing to keep the code honest, small, and tested.

## Where You Can Help Most

- **Container boot testing:** Trying `jimdroid` with real LineageOS/Waydroid `system.img` and `vendor.img` bundles on Arch, Debian/Ubuntu, Fedora, openSUSE, Alpine, and Void Linux.
- **Docker coexistence testing:** Running Android containers alongside active Docker stacks with both `nftables` and `iptables-nft`, and reporting edge cases.
- **Hardware bridges:** Improving V4L2/PipeWire camera, microphone, Bluetooth, GeoClue2 GPS, IIO sensors, and `mac80211_hwsim` Wi-Fi support.
- **Compat layer (`compat`):** Expanding the Bionic-to-glibc/musl runtime shim, DEX/ART invocation, and native library loading.
- **NVIDIA testing:** Testing `nvidia-prolapse`, `glibc-shim`, and `venus` modes across GTX 900–RTX 50 cards and different driver branches.
- **Non-systemd init scripts:** Testing our generated OpenRC, runit, s6, and dinit definitions under `packaging/`.
- **Docs & Wiki:** Explaining tricky setups in plain language so newcomers don't get stuck.

## Before You Open a Pull Request

1. **Read [AGENTS.md](AGENTS.md) and [PLAN.md](PLAN.md).** Keep changes focused and don't add speculative abstractions we don't need yet.
2. **Build with strict warnings enabled:**
   ```bash
   cmake -B build -DCMAKE_BUILD_TYPE=Release
   cmake --build build -j
   ctest --test-dir build --output-on-failure
   ```
   We compile `jimdroid_core` with `-Wall -Wextra -Wpedantic`. Please don't introduce new warnings.
3. **Run sanitizers when touching memory, sockets, or parsers:**
   ```bash
   cmake -B build-asan -DCMAKE_BUILD_TYPE=Debug \
     -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer -g" \
     -DCMAKE_EXE_LINKER_FLAGS="-fsanitize=address,undefined"
   cmake --build build-asan -j
   ./build-asan/test_jimdroid
   ```
4. **Never commit external reference repos or runtime junk.** `refrences/`, `hardware-vendor-refrences/`, `docs-refrence/`, `build/`, sockets, and logs are already in `.gitignore`.

## Our LLM Policy: Little Meat Proxy (LMP)

LLM-assisted commits are welcome here. What we reject is **AI slop** (or rushed human slop): code that looks finished at a glance, fails to compile, hides dead stubs behind cheerful messages, or ships placeholder bugs.

We follow the **Little Meat Proxy (LMP)** policy, inspired by [nomeatproxy.com](https://github.com/RobeyBeswick/nomeatproxy). The idea is simple: don't turn yourself into a passive proxy that blindly copy-pastes LLM output into a commit. Understand what your patch does, test it on real code paths, and be ready to explain it during review. If something looks broken or half-baked, we'll kindly ask you to revise it before merging.

## Licensing

All contributions to Jimdroid must be compatible with **GPL-2.0-or-later**. See [LICENSE](LICENSE).

Not sure where to start? Open an issue describing what you'd like to work on and we'll happily point you at the right file.
