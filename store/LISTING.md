# Find My Watch — Pebble appstore listing

**Name:** Find My Watch
**Category:** Tools & Utilities
**Version:** 1.0.0
**Platforms:** Pebble Time 2 (emery), Pebble 2 Duo (flint) — the watches with a speaker
**UUID:** 1c9894d4-405b-4c85-b51b-3e8bf9735c5a (keep this for every future release)

## Description

The description is in `description.txt` (plain text; the store does not render Markdown).

## Assets (in this folder)

| File | Use |
| --- | --- |
| description.txt | Store description |
| icon_80x80.png | Small icon |
| icon_144x144.png | Large icon |
| emery_lost.png, emery_found.png | Time 2 screenshots (200×228) |
| flint_lost.png, flint_found.png | Pebble 2 Duo screenshots (144×168) |

## Publishing

**The first publish goes live immediately.** For a new app, `pebble publish` always creates
the listing as visible and published (checked in pebble-tool 5.4.0's source), whatever flags you
pass. There is no review step. After that you can hide it or edit the listing at
https://developer.repebble.com/dashboard.

```bash
cd ~/Dev/find-my-watch
pebble login
pebble publish --non-interactive --name "Find My Watch" --category tools \
  --description "$(cat store/description.txt)" \
  --icon-small store/icon_80x80.png --icon-large store/icon_144x144.png \
  --screenshots store/emery_lost.png store/emery_found.png store/flint_lost.png store/flint_found.png
```

Run it from this folder. `--non-interactive` makes it upload the screenshots above instead of
recording new ones from the emulator. The version comes from package.json (1.0.0).

**Later releases:** bump `version` in package.json (e.g. 1.1.0), then run
`pebble publish --release-notes "..."`. Releases of an existing app upload hidden unless you
add `--is-published`, so you can check them in the dashboard first.
