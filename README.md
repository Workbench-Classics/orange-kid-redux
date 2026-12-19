# Orange Kid Redux

![Orange Kid Redux: time, roughly](store/banner.png)

A watchface that tells the time roughly, in big blocky words:
"A little after / Seven / Thirty". See it in action on its
[project page](https://workbenchclassics.com/projects/orange-kid-redux/), or
**[get it from the Pebble store](https://apps.repebble.com/5166272454f14a3f91c0e529)**.

By [Workbench Classics](https://workbenchclassics.com). It is a rewrite for current Pebble watches, and it exists
thanks to the people who made it first:

- [ConvOK](https://github.com/ice2097/ConvOK) by ice2097 (2013), "Conversation
  with Orange Kid", the original idea
- [Pebble-OrangeKid](https://github.com/ihtnc/Pebble-OrangeKid) by ihtnc
  (2013-2014), which added the sliding words, the settings and the wording rules
  used here
- [Orange Kid](https://www.dafont.com/orange-kid.font), the font, by Ray Larabie
  of Typodermic

Orange Kid is a character in the game EarthBound. This project is not connected
with Nintendo.

## Support

This watchface is free. If you enjoy it, you can support it with a purchase from
[workbenchclassics.com](https://workbenchclassics.com), our small shop for
electronics protoboards.

## How it reads the time

| Minutes past the quarter | Words |
| --- | --- |
| 0 | It is ... |
| 1 to 6 | A little after ... |
| 7 to 11 | A bit before ... (the next quarter) |
| 12 to 14 | Almost ... (the next quarter) |

That is the default. It can also be fuzzier. At 7:33 PM:

| How fuzzy? | Words |
| --- | --- |
| Quarter hour | A little after Seven Thirty |
| Half hour | Around Seven Thirty |
| Hour | It is Seven-ish |
| Part of the day | It is Evening |

## Settings

In the Pebble phone app, open the watchface's settings. Everything new is off
until you turn it on, apart from the date and the low battery warning.

- **Style**: Classic (big words that slide) or Dialogue (words that type
  themselves out, like a game's text box). Without the border, the date is typed
  out too
- **Border**: a game-style frame around the words and the date, with a choice of
  flavors, or your own two colors
- **How fuzzy?**: see above
- **Hours**: "Seven o'Clock" or "Nineteen Hundred"
- **When to say "It is"**: only on the exact minute, or also 30 seconds or a
  minute either side
- **Flick for the exact time**: flick your wrist to see the time in digits for a
  few seconds
- **Colors** for the time, the background, and the date and battery (color
  watches only). If the time and background match, the time turns black or white
- **Swap time and background colors**: never, in the morning, or always
- **Date**: "Wed Dec 16", "Wed 16 Dec", or off
- **Low battery icon**: only when low, always (shows how full it is), or off
- **Bluetooth alerts**: vibrate when the phone disconnects or reconnects, with
  reminders that tail off while it stays away. Silent during Quiet Time.
- **Opening credits**: show the original credits when the watchface opens

## Supported watches

All of them: Pebble Time 2 (emery), Pebble Round 2 (gabbro), Pebble 2 Duo
(flint), Pebble 2 (diorite), Pebble Time and Time Steel (basalt), Pebble Time
Round (chalk), and the original Pebble and Pebble Steel (aplite).

## Building

Install the [Pebble SDK](https://developer.repebble.com/sdk/), then run these in
this folder:

```
npm install
pebble build
pebble install --emulator emery
```

To put it on a real watch, open the Pebble phone app, go to the Devices tab, tap
the three dots next to the watch and turn on Dev Connection. Then:

```
pebble login
pebble install --cloudpebble
```

To check the time wording against the original's rules:

```
cc -o /tmp/fuzzy_time_test tests/fuzzy_time_test.c src/c/fuzzy_time.c && /tmp/fuzzy_time_test
```

## Where things are

| File | What it does |
| --- | --- |
| `src/c/main.c` | Decides what to show and when |
| `src/c/fuzzy_time.c` | Turns a time into words |
| `src/c/face_classic.c` | The sliding words |
| `src/c/face_dialogue.c` | The typed words |
| `src/c/text_window.c` | The border |
| `src/c/strip.c` | The date and battery |
| `src/c/lines.c` | Where each line goes |
| `src/c/palette.c` | Colors |
| `src/c/pixel_font.c` | Draws the blocky letters to fit any screen |
| `src/c/pixel_font_data.h` | The letter shapes, made by `tools/make_font_data.py` |
| `src/c/settings.c` | Receives and saves settings |
| `src/c/bluetooth_alert.c` | Vibration on disconnect and reconnect |
| `src/pkjs/` | The settings page shown on the phone |
| `store/` | Images for the store, recorded by `tools/record_store_images.py`, and icons and banners made by `tools/make_banners.py` |

## License

MIT, see [LICENSE](LICENSE). The font in `tools/orange_kid.otf` is
[CC0](https://creativecommons.org/publicdomain/zero/1.0/) (no rights reserved).
