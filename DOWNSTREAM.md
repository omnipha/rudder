# Origin and credits

rudder is an independent fork of **stevia** (on-screen keyboard).

- Upstream: https://gitlab.gnome.org/World/Phosh/stevia
- Imported version: v0.59.0
- Upstream commit: 810aba74e86109f08f34af6d32632ac4d6eaaeda
- Import: single commit without upstream history. The full history is at upstream up to the commit above.
- License: GPL-3.0-or-later for the project as a whole. Some files use other licenses: `COPYING` (GPL-3.0), `debian/copyright` (protocol files under Expat/MIT). Copyright notices in source files are unchanged.
- Credits: the Phosh authors and contributors (Purism SPC, the GNOME community and others).

The name Phosh belongs to the upstream project. This project is not affiliated with or endorsed by upstream.

## Deviations from upstream

- README, `DOWNSTREAM.md`, `AGENTS.md` are Omnipha-specific.
- `meson.build`: relax `dconf` from `>= 0.49` to `>= 0.40` and `libsoup-3.0` from `>= 3.6.6` to `>= 3.6` for Debian trixie compatibility.
- Host `/opt/omnipha` chroot build recipe builds with `-Dgtk_doc=false -Dman=false -Duim=disabled -Dgovarnam=disabled -Dsystemd_user_unit_dir=/opt/omnipha/lib/systemd/user` against `hunspell` only (`presage` omitted to avoid unused runtime dependencies and `test-completer-presage` timeout under `qemu-user-aarch64`).

## Following upstream

Upstream is not merged automatically. Look at upstream releases and security fixes, and port what is needed by hand. Note the upstream version or commit in the commit message.
