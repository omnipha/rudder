# rudder

The Omnipha on-screen keyboard for deck: touch typing, emoji layout, word completion.

Part of [Omnipha](https://github.com/omnipha): kernels and userspace for current phones, running Debian. rudder is an independent fork of [stevia](https://gitlab.gnome.org/World/Phosh/stevia) (v0.59.0) and is developed here from now on. It is not affiliated with or endorsed by the upstream project.

rudder is part of a three-repo set: [deck](https://github.com/omnipha/deck) (shell), [keel](https://github.com/omnipha/keel) (compositor), rudder (on-screen keyboard). The shared mobile Chromium setup for this stack lives in [deck (`contrib/console-ui/`)](https://github.com/omnipha/deck/tree/main/contrib/console-ui).

## Status

- Renamed from upstream `phosh-osk-stevia` to `rudder` (`omnipha/rudder#1`).
- Origin, credits and deviations: [DOWNSTREAM.md](DOWNSTREAM.md).

## Build

```sh
sudo apt -y install build-essential
sudo apt -y build-dep .
meson setup -Dgtk_doc=false _build
meson compile -C _build
xvfb-run meson test -C _build
```

## Run

Start deck first, then:

```sh
_build/run --replace
```

`--replace` temporarily replaces a running instance. Word completion and speech input are described in `doc/rudder.rst`.

## Layout

- `src/` keyboard code, `data/` layouts and schemas, `doc/` manpage, `debian/` packaging.
- Requires meson >= 1.1.

## License

Mainly GPL-3.0-or-later. Individual files carry other licenses; see `COPYING` (GPL-3.0), `debian/copyright` (protocol files under Expat/MIT). Copyright notices in source files are unchanged.

## Credits

Based on the work of the Phosh authors and contributors (Purism SPC, the GNOME community and others).

## Contributing

See [AGENTS.md](AGENTS.md) and the [org conventions](https://github.com/omnipha/.github). English only, one fix per PR, sign commits (`git commit -s`).
