# Find My Watch

A Pebble watchapp for finding a watch lost somewhere in the house. It turns the watch
into a lost baby penguin that cries out with a loud, repeating siren through the
speaker, and vibrates, until you find it. Then it cheers.

| Lost | Found |
| --- | --- |
| ![Lost](store/emery_lost.png) | ![Found](store/emery_found.png) |

## How it works

- **Start it from your phone:** in the Pebble app, open Find My Watch's settings. That
  opens the app on your watch and it starts ringing right away. You can also start it
  from the watch's app menu.
- **Stop it when you find it:** press any button on the watch, or tap **Stop alarm** on
  the same settings page in the Pebble app.
- It gives up after 5 minutes to save the battery. Press Select to ring again.

Needs a watch with a speaker: Pebble Time 2 (`emery`) or Pebble 2 Duo (`flint`). If the
speaker is muted in Settings or by Quiet Time, it can only vibrate, and the screen says so.

## Building

Install the Pebble SDK (see <https://developer.repebble.com/sdk/>), then:

```sh
pebble build
pebble install --emulator emery          # try it in the emulator
pebble install --phone <phone-ip>        # install on your watch via the Pebble app
```

## Project layout

```
src/c/find-my-watch.c   Watch app: siren, vibration, penguin animation, buttons
src/pkjs/index.js       Phone side: the settings page with Stop / Ring again buttons
resources/images/       Penguin sprites and menu icon (generated)
tools/make_penguin.py   Generates the pixel-art sprites and the store icons
store/                  Appstore listing: description, icons, screenshots
```

The art is drawn by `tools/make_penguin.py` on a 32×32 grid and scaled up by whole
steps so it stays pixel-crisp. To change it, edit the script and run:

```sh
uv run --no-project --with pillow python tools/make_penguin.py
```

## License

MIT. See [LICENSE](LICENSE).
