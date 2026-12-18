# Web page previews

Screenshots of the firmware's web pages with made-up device data, for checking
UI changes before building or flashing.

```sh
tools/preview/build.sh                     # compile the pages out of the firmware
python3 tools/preview/preview.py            # all pages, or e.g.: preview.py presets settings
MODE=console ROLE=operator python3 tools/preview/preview.py presets
LAYOUT=cols EDIT=1 python3 tools/preview/preview.py presets   # fader layout, preset editor open
```

Needs `g++`, Python with Playwright, and Chrome (`/usr/bin/google-chrome`).
Writes `shots/<page>-desktop.png` (1280 px wide) and `shots/<page>-phone.png`
(390 px wide). The pages are the real ones from the sketch's `web_pages.h` and
`web_styles.h`; only the device's API answers and the websocket are faked.
