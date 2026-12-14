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
- `meson.options`, `meson.build`, `src/meson.build`, `src/pos-speech-input.c`: add `speech_input` meson feature option (`auto`) gating `gstreamer-1.0`, `gstreamer-app-1.0`, and `libsoup-3.0` so builds on hosts without `libgstreamer-plugins-base1.0-dev` (which pins `libgbm-dev` / older `libgbm1`) succeed with `PosSpeechInput:present = FALSE` (`omnipha/rudder#17`).
- `src/completers/meson.build`: append `/usr/share/hunspell:/usr/share/myspell` to `POS_HUNSPELL_DICT_PATH` when `datadir` is not `/usr/share` (`omnipha/rudder#6`).
- Coordinated rename (`omnipha/rudder#1`): renamed meson project (`rudder`), binary (`rudder`), main source (`src/rudder.c`), gresources (`src/rudder.gresources.xml`), gettext domain (`rudder`), presage user data directory (`rudder` with migration from `phosh-osk-stevia`), systemd unit (`rudder.service`, with `mobi.phosh.OSK.service` symlink under `default_osk=true` and `update-alternatives` under `default_osk=false`), docs (`doc/rudder.rst`, `doc/rudder.toml.in`), CI, and Debian source/binary packages (`rudder`, `rudder-common`, `rudder-uim`, `rudder-doc`) with `Provides/Replaces/Conflicts: phosh-osk-stevia`.
- **Kept external ABI IDs & upstream metadata** (compatibility with `deck`, GNOME session, D-Bus, and attribution): D-Bus bus/desktop ID `sm.puri.OSK0` / `sm.puri.OSK0.desktop` and libfeedback `app_id = 'mobi.phosh.Stevia'`; GSettings schema ID `mobi.phosh.osk` and completer schemas (`mobi.phosh.osk.Completers`, `mobi.phosh.osk.Terminal`); internal `pos` C symbol/resource namespace (`/mobi/phosh/stevia/`, `Pos*`, `pos-*`) and copyright/license headers, upstream URLs, and commit SHA.
- Host `/opt/omnipha` chroot build recipe builds with `-Dgtk_doc=false -Dman=false -Duim=disabled -Dgovarnam=disabled -Dsystemd_user_unit_dir=/opt/omnipha/lib/systemd/user` against `hunspell` only (`presage` omitted to avoid unused runtime dependencies and `test-completer-presage` timeout under `qemu-user-aarch64`).

- Debian trixie packaging (`debian/control`, `debian/rules`, `debian/changelog`):
  - Provide versioned `phosh-osk-stevia (= ${binary:Version})` / `phosh-osk-stub (= ${binary:Version})` and relax `Breaks: phosh-mobile-settings (<< 0.46~)` so `rudder` co-installs cleanly with Debian 13's `phosh-mobile-settings` (`0.46.0-1`).
  - Skip `dh_installman` when `nodoc` build profile is active, pass `-Dsystemd_user_unit_dir=/usr/lib/systemd/user` (matching `debian/rudder.install`), and honor `nocheck` (`-Dtests=false`).
  - Raise `Phosh-OSK` `update-alternatives` priority in `debian/rudder.alternatives` from 30 to 60 so `rudder` takes precedence over `squeekboard` (50) while remaining removable.

- `src/pos-app.c`, `src/pos-wayland.c`, `src/pos-output.c`: gate input-surface creation on available outputs (`pos_wayland_get_n_outputs > 0`), dispose unmapped/live `input_surface` and reset `osk_dbus:visible` when `n_outputs == 0` in `on_outputs_changed`, recreate `input_surface` cleanly in `on_input_surface_gone` and `on_outputs_changed`, avoid mapping a hidden layer surface on startup, register the weak ref before presenting, guard `xdg_output_manager == NULL`, and allow `PosWayland` construction on non-Wayland displays for unit tests (`omnipha/rudder#10`, refs `omnipha/linux-samsung-s21-exynos2100#70`).
- `src/pos-input-surface.c`, `src/contrib/layersurface.c`, `src/pos-input-method.c`, `src/pos-virtual-keyboard.c`: track `delayed_init` timer to avoid post-destroy UAF, settle hidden unmapped visibility immediately, map on `SetVisible(true)` without stalling 400 ms on an unmapped frame clock, skip `SetVisible(TRUE)` show/animation when zero monitors/outputs exist, and guard `priv->layer_surface == NULL` / non-Wayland surfaces for tests (`omnipha/rudder#10`, refs `omnipha/linux-samsung-s21-exynos2100#70`).
- `src/contrib/layersurface.c`: track the scale factor of the last painted buffer committed by GDK and defer out-of-band `wl_surface_commit()` calls until GDK redraws at the new output scale, and freeze frame updates / out-of-band commits until the initial `zwlr_layer_surface_v1.configure` event arrives (`omnipha/rudder#10`).
- `src/pos-size-manager.c`: clamp portrait auto-scaling to `POS_INPUT_SURFACE_DEFAULT_HEIGHT` via `MAX()` (matching landscape) so synthetic low-DPI physical dimensions such as `simpledrm`'s `381x817mm` do not shrink the OSK height to 50 px (`omnipha/rudder#17`).
- `src/pos-logind-session.c`: pass `GWeakRef` to all async `GDBusProxy`/`GetSession` callbacks, ignore `G_IO_ERROR_CANCELLED`, and connect `g-properties-changed` with `g_signal_connect_object()` so rapid output off/on disposal of `PosInputSurface`/`PosLogindSession` cannot write into or dereference a freed `PosLogindSession` (`omnipha/rudder#23`).
- `src/pos-input-surface.c`, `src/pos-vk-driver.c`: support clipboard paste over `PosVkDriver` (`zwp_virtual_keyboard_v1`) via `send_string_via_vk()` (deduplicated/batched overlay keymaps, `\r`/`\n`/`\t` -> `KEY_ENTER`/`KEY_TAB`, shared with emoji insertion), clear pending `keymap_delayed_id` before re-arming, and map `KEY_ENTER`/`KEY_TAB` with deduplication and keycode bounds checks in `pos_vk_driver_set_overlay_keymap()` (`omnipha/rudder#30`).
- `src/pos-completion-bar.c`, `src/ui/completion-bar.ui`, `src/pos-input-surface.c`: hide `PosCompletionBar`'s `mode_button` when both `mode-symbol` is empty/`NULL` and `mode-menu` is `NULL` (instead of rendering an empty ghost pill button on non-`uim` completers such as `hunspell` and `presage`), reset `mode-*` completion-bar properties when clearing `self->completer`, and clear `self->mode_actions` in `pos_completion_bar_finalize()`.
- Complete non-ABI OSK naming cleanup (`omnipha/linux-qualcomm-sm8450#49`): rename `G_LOG_DOMAIN` across `src/` from `pos-*`/`phosh-layer-surface` to `rudder-*`, move `PRESAGE_DICT_DIR` and `debian/rudder.links` from `/usr/share/phosh/osk/presage` to `/usr/share/rudder/presage` (keeping `phosh/osk/presage` as runtime compatibility fallback), update `data/mobi.phosh.Stevia.metainfo.xml.in` `<name>`/`<summary>` to `Rudder` / `On Screen Keyboard for Deck`, clean up non-ABI doc/tool references, and downgrade `G_DBUS_ERROR_SERVICE_UNKNOWN` in `pos_app_session_register()` when `org.gnome.SessionManager` is absent to `g_debug`. Kept ABI IDs (`sm.puri.OSK0`, `mobi.phosh.osk*`, `mobi.phosh.OSK.*`, `mobi.phosh.Stevia`) remain unchanged.

## Following upstream

Upstream is not merged automatically. Look at upstream releases and security fixes, and port what is needed by hand. Note the upstream version or commit in the commit message.
