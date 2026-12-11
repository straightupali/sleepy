# Sleepy dashboard preview

A standalone page that runs the phone dashboard against a simulated Sleepy, so you can look at the UI without the device.
Open `index.html` in a browser. PIN: `123456`. All data and AI replies are simulated.

This folder is a proposal. The tabs, Settings page, icons, combined chart and shorter text are not in `web_ui.h` yet.
The Settings page also needs firmware endpoints that do not exist yet: `/api/settings`, `/api/calibrate`, `/api/pin`, `/api/action`.

Files
- `device.js`  simulated device: answers `/api/*` like `web_server.h`, same score formulas as `scores.h`, same alert logic as `automations.h`
- `layout.js`  Home / Insights / Control / Settings tabs (moves the existing cards)
- `settings.js` the proposed Settings cards
- `icons.js`   drawn icons, switches, WiFi signal bars
- `chart.js`   one chart with all four readings
- `copy.js`    shorter help text
- `build.py`   `python3 build.py [git-ref]` reads `web_ui.h` from the repo (default `origin/master`), injects the files above, writes `index.html`. It checks that removing the injections gives back the original page exactly.
