# Flight Display

ESP32-S3 firmware for a 128×64 LED flight display (two Waveshare P2.5 64×64
HUB75 panels), laid out like a FlightWall. It shows the planes flying over the
house: airline logo and name, route, flight number, aircraft
type, and up to four numbers along the bottom. It slides from one plane to the
next. When nothing is nearby it shows a clock.

```
 +------+  Air Canada
 | logo |  YOW ----------> YYZ       <- big
 +------+
           A320neo           ACA455
 -- . . -----------------------------
   ALT      SPD       VR       DST
  23000     412     +1280     6.2NW
```

A web app on the home Wi-Fi (http://flightdisplay.local) shows what's overhead
on a map, mirrors the LED screen live, and changes every setting. See
[The web app](#the-web-app).

## Parts

- 2× Waveshare RGB Matrix P2.5 64×64
- Waveshare ESP32-S3 N16R8 dev board
- BTF-LIGHTING 5V 6A (30W) power supply + screw-terminal adapter
- Dupont jumper wires (F-F and M-F)

## Software setup (on your PC)

1. Install [VS Code](https://code.visualstudio.com/) and the **PlatformIO IDE** extension.
2. Open this `flight-display` folder in VS Code (File → Open Folder).
3. Click the ✓ (Build) button in the bottom bar. The first build downloads the
   ESP32 toolchain and libraries, which takes a few minutes.
4. **Unplug the 5V brick**, connect the board to your PC over USB-C, then click → (Upload).
   If the upload can't find the board, hold **BOOT**, tap **RESET**, release BOOT, and retry.
5. Click the plug icon (Serial Monitor) to watch the logs.

## Try it in the simulator (no hardware needed)

The `esp32s3-sim` build runs the same firmware in the [Wokwi](https://wokwi.com/)
ESP32-S3 emulator. It uses live flight data and shows the 128×64 screen at 2×
size on a virtual LCD. The only differences from the real build: it joins
Wokwi's virtual Wi-Fi instead of opening the setup portal, and it draws on the
LCD instead of the LED panels.

1. In VS Code, install the **Wokwi Simulator** extension. Then press **F1 →
   "Wokwi: Request a new License"** and follow the browser sign-in. It's free
   for hobby use.
2. Build the simulator version: open the PlatformIO sidebar (alien icon) and go to
   **PROJECT TASKS → esp32s3-sim → General → Build**. The ✓ button in the bottom bar
   builds the real board version (`esp32s3`), not this one.
3. Press **F1 → "Wokwi: Start Simulator"**. A tab opens with the board and the screen.
   The serial log shows in the terminal panel.
4. While it runs, the settings page is at **http://localhost:8180**. Put in your
   dad's coordinates there to see what he'd see.

The first fetch takes a few seconds while it connects and syncs the time. The
simulated board resets each time you restart the simulator, so settings don't
carry over. Wiring, panel and power problems only show up on the real hardware.

## Wiring

### Data: ESP32-S3 → panel 1's input connector

The panels have two 16-pin connectors. Use the one marked **INPUT** (arrows on
the back point away from it). Looking at the connector with the notch at the top:

| HUB75 pin | Signal | ESP32-S3 GPIO |   | HUB75 pin | Signal | ESP32-S3 GPIO |
|---|---|---|---|---|---|---|
| 1 | R1 | 4 | | 2 | G1 | 5 |
| 3 | B1 | 6 | | 4 | GND | GND |
| 5 | R2 | 7 | | 6 | G2 | 15 |
| 7 | B2 | 16 | | 8 | E | 13 |
| 9 | A | 9 | | 10 | B | 10 |
| 11 | C | 11 | | 12 | D | 12 |
| 13 | CLK | 21 | | 14 | LAT | 14 |
| 15 | OE | 17 | | 16 | GND | GND |

That's 14 signal wires plus a ground. Waveshare usually prints the signal names
next to the connector, so check them against this table. If you need different
GPIOs, change them in [src/config.h](src/config.h).

Connect panel 1's **OUTPUT** to panel 2's **INPUT** with the ribbon cable
that came in the box. Panel 1 is on the **right** when you look at the front
(the left from the back), with the white arrows on the back pointing up and right.

### Power (one brick runs everything)

```
5V brick ─► screw-terminal adapter ─┬─► panel 1 power cable
                                    ├─► panel 2 power cable
                                    └─► ESP32-S3 5V and GND pins (M-F jumpers)
```

Check the polarity: + goes to the red wires and the board's **5V** pin, − goes to the black wires and **GND**.

> **Never power the board from USB and the brick at the same time.** Before
> you plug the board into your PC, unplug the brick. Or, while you're
> developing, pull the jumper off the board's **5V** pin: the brick then powers
> only the panels and USB powers the board. Leave the GND jumper connected so
> they share a ground.

## First boot (Wi-Fi setup)

1. Power it on. The display says **Wi-Fi setup**.
2. On a phone, join the Wi-Fi network **FlightDisplay-Setup**. A setup page
   opens. If it doesn't, browse to `http://192.168.4.1`.
3. Pick the home Wi-Fi (it must be **2.4 GHz**) and enter the password.
4. The display shows **Connected!** and its IP address.

Do this at your place to test, then again at Dad's. Use **Change Wi-Fi** on the
settings page before you wrap it, so it opens the setup network when he plugs it in.

## The web app

On a phone or computer on the same Wi-Fi, open **http://flightdisplay.local**.
If that doesn't work (some Android phones), use the IP address shown at boot.
On a phone, "Add to Home Screen" makes it open like an app.

- **Live:** a live copy of the LED screen, a map of the planes overhead and a
  list with route, type, altitude, speed and distance. Tap a plane, then
  **Show on display** to put it on the wall for a minute.
- **Live -> Recently overhead:** planes that flew over and have left, in the
  last hour by default (30 minutes to 12 hours). Each is shown as it was when
  closest to the house. The list holds 150 planes and clears on a restart.
- **Live -> Follow a flight:** type a ticket's flight number (AC455) to keep
  that flight on the display wherever it is, with a countdown to landing.
  See [Following a flight](#following-a-flight).
- **Area:** drag the pin (or tap the map) to set the house, and the radius
  slider for how far out to look. Filters for altitude and
  what to show (passenger airlines, cargo, private and business jets, light
  aircraft, helicopters, military), and **hide flights with unknown routes**.
- **Display:** theme (white like FlightWall, amber, or colour), slide animation,
  which four numbers go along the bottom (track is the direction it travels,
  heading is where the nose points), how many planes to cycle and for how
  long, and units. Also the airline logo manager (below).
- **Settings:** turn the display off and on (off also stops it looking for
  planes; plugging it in always turns it on), day and night brightness, night
  hours, and whether night dims or turns the screen off. Time zone, 24-hour clock, device info,
  restart and Change Wi-Fi.

Changes save as soon as you make them. Keep daytime brightness at **60% or
less** on the 6A supply.

The map and the map tiles load from the internet on the phone (unpkg.com and
OpenStreetMap). Everything else is served by the display itself.

`http://flightdisplay.local/status` (or `/api/state`) shows what it sees as JSON.

### Airline logos

The first time an airline shows up, the display downloads its logo, shrinks
it to 32x32 and keeps it in flash, so each one downloads only once. It tries
these sources in order and keeps the first real logo:

1. **Square** (`pics.avs.io/al_square/...`): square app-icon style logos,
   the best fit for the 32x32 spot.
2. **Kiwi** (`images.kiwi.com/airlines/...`): square logos for some airlines
   the first one lacks (Cargojet, SkyWest...). Unknown airlines redirect to a
   generic plane there, so the display doesn't follow redirects.
3. **Wide** (`pics.avs.io/400/80/...`): wide logos, cropped to the symbol.

If none has a logo (FedEx, UPS...), the screen shows a badge with the airline
code. An extra source of your own can go under Display -> Airline logos ->
Advanced; it's tried first.

**Before giving it away:** tap **Download common airlines** in Display ->
Airline logos. It fetches ~120 airlines seen over Ottawa in the background
(a couple of minutes; the display keeps working), skipping ones already
stored. After that the display doesn't depend on the logo sites for those.

**To change one:** tap it in the logo grid, tap **Change logo** on a plane in
the Live list, or type a code and tap **Find logos for this airline**. The
display downloads every source's version and shows them side by side; tap the
one you want. Or add your own image: type the code, pick an image, tap **Add
logo**. The phone shrinks it before sending, so any size works.

Downloaded and uploaded logos are cleaned up for the LEDs: a white
background is removed, black or grey logos are lit up in light grey, dark
parts that wouldn't light up are trimmed, dim colours are brightened, and for
a wide logo with a symbol beside its name (Air Canada's roundel, Air
Transat's star) only the symbol is kept. A downloaded logo that is only a
name (no symbol) becomes a badge in the logo's own colour.

### Following a flight

Until the flight takes off, the display carries on as normal. Then the flight
stays on screen until 30 minutes after it lands, and following turns itself off.

- Flight numbers are shown the way FlightAware lists them, with the 3-letter
  airline code: AC455 is ACA455, and Jazz's QK625 is JZA625. You can type either.
- Flight numbers repeat every day, so enter it on the day of travel, after any
  earlier flight with the same number has landed.
- The landing time is a rough estimate from distance and speed. Use the
  airline's site for when to leave for the airport.
- The bottom half switches between its numbers and what it's doing: departing,
  flying over a city or ocean, descending, touching down or landed. The line
  along the bottom is green for the part flown.
- Over oceans nobody receives the plane. The display shows how long ago it was
  last heard and keeps counting down.
- If you start following while the plane is over an ocean or the far north, it
  shows up once a receiver hears it, or straight away with a
  [FlightAware key](#flightaware-optional).
- Some airlines add a letter to the callsign: AF328 flies as AFR328X. The
  display finds these when the route database has the same route for both.
- Air Canada Express (Jazz and PAL), Rouge, WestJet Encore, PAL Airlines and
  Canadian North ticket numbers work. Some other
  airlines fly under a different callsign from the ticket (US regional
  partners, some European airlines). For those, enter the callsign shown by a
  flight tracking site, such as EDV4645.
- If night mode is "screen off", the screen still turns off.

### FlightAware (optional)

With a FlightAware key, the display asks FlightAware about a followed flight
that no receiver hears. The app then shows when it leaves and how late it is.
Once it's in the air, the display shows its progress and the time to landing,
and switches to live tracking when a receiver picks it up. Its exact position
isn't shown before that.

1. Sign up for the **Personal** tier of
   [AeroAPI](https://www.flightaware.com/commercial/aeroapi/) and create a key.
2. In the app: Settings -> **FlightAware** -> paste the key and save. Don't put
   it in this repo, which is public. The app never shows it again, but it
   travels over the home Wi-Fi unencrypted when you save it.

A check costs half a cent and the first $5 a month are free (December 2026).
The display checks every 5 minutes in the air, and every 10 to 60 minutes
before that. It stops at 900 checks a month ($4.50). It only counts its own
checks, so don't share the key with other programs.

### Wi-Fi updates

In the app: Settings -> **Check for updates**. The display downloads the latest
release from this GitHub repo, shows its progress and restarts. It needs no
password, but it can only install releases from this repo. If a new version
can't start and get onto Wi-Fi, restarting the display brings back the old one.

To publish an update, raise `FIRMWARE_VERSION` in `src/config.h` and push to
`main`. GitHub builds it and makes the release in a few minutes. The repo must
be public, because the display has no GitHub login.

The first install of this feature needs USB. So does any change to the
partition table or `board_*` lines in `platformio.ini`.

### Changing the app's look

The app is one file, `web/app.html`. PlatformIO turns it into `src/webapp.h`
on every build (`tools/embed_webapp.py`), so edit the HTML and upload.

To try changes without the hardware, run `python tools/preview_app.py` and
open http://localhost:8000. It serves the app with made-up planes.

## Where the data comes from

- **Positions:** [adsb.fi](https://adsb.fi/), a free community ADS-B feed for
  personal, non-commercial use, polled every 12 s. If it doesn't answer, the display asks
  [adsb.lol](https://adsb.lol/), which allows 500 requests a day (under two hours of polling).
  (airplanes.live now requires you to email them before using its API, so it isn't used.)
- **Flights nobody hears:** [FlightAware AeroAPI](https://www.flightaware.com/commercial/aeroapi/), only with your own key.
- **City names:** [GeoNames](https://www.geonames.org/) (CC BY 4.0), about 32,000
  places built into the firmware from `assets/cities.bin` (`tools/make_cities.py`).
- **Routes:** [adsb.lol's copy](https://github.com/adsblol/vrs-standing-data) of the Virtual Radar Server
  route list, then [adsbdb.com](https://www.adsbdb.com/), by callsign, cached on the device. Airline names are from adsbdb.
  Airlines reuse flight numbers, so a route is only shown if it fits where the plane is and
  where it's heading. If neither does, the display shows the airline and flight number without a route.
  Routes for the closest planes are looked up a few at a time, before they reach the screen.
- **Aircraft types:** for Canadian airliners, the
  [Canadian Civil Aircraft Register](https://wwwapps.tc.gc.ca/Saf-Sec-Sur/2/CCARCS-RIACC/DDZip.aspx). GitHub turns it
  into a [short list](https://github.com/SamuelArchibald3/flight-display/releases/tag/registry) every day, which the
  display downloads once a day. For other planes, the positions feed, then [hexdb.io](https://hexdb.io/) if it has none.
- **Logos:** see [Airline logos](#airline-logos).
  Private planes and some charters have no route, so the display falls back to
  the callsign/registration and type.

Both are free, need no account, and are fine for personal use.

This product has been produced by or for the flight-display project and includes
data provided by the Government of Canada. The incorporation of data sourced
from the Government of Canada within this product shall not be construed as
constituting an endorsement by the Government of Canada of our product.

## Troubleshooting

| Symptom | Try |
|---|---|
| Panels stay black | Check that the brick is on and the ribbon goes into **INPUT**. Then set `USE_FM6126A_DRIVER 1` in `config.h`. |
| Bottom half garbled or duplicated top half | The **E** wire (HUB75 pin 8 → GPIO 13) is loose or missing. |
| Colours wrong (e.g. red shows blue) | R/G/B wires swapped. Re-check rows 1–7 of the table. |
| Text shimmering or shifted by a pixel | Toggle `PANEL_CLKPHASE` in `config.h`. Make the jumper wires shorter. |
| Random flicker / glitches after moving it | Loose Dupont connectors. Hot-glue them once it works. |
| Panel 2 shows panel 1's half | The ribbon between the panels goes OUTPUT → INPUT. |
| No serial output | Set `-DARDUINO_USB_CDC_ON_BOOT=0` in `platformio.ini` (your USB-C port goes through a UART chip). |
| Board reboots when the screen gets bright | Lower the brightness. Check the brick is the 6A (30 W) one. |
| "offline" on the clock | Wi-Fi or internet is down. It recovers on its own. |
| Wi-Fi keeps dropping | Keep the board's antenna end (the strip past the metal module) 1-2 cm clear of wires and panels, near the edge of the frame. The display tries low and full transmit power by itself. |
| Badges instead of logos | The logo site is unreachable or doesn't have that airline. Check the URL under Display → Advanced in a browser (swap in a code like AC), or add logos by hand. |
| App map is blank | The phone has no internet (the map comes from the web). The rest of the app still works. |
| `flightdisplay.local` won't open | Use the IP shown at boot. Some Android phones don't support `.local` names. |

## Files

- `src/main.cpp`: startup, Wi-Fi, main loop (polling, cycling, night mode)
- `src/flights.cpp`: fetching planes, filtering, route lookups and cache
- `src/display.cpp`: drawing the flight, clock and message screens, themes, slide animation
- `src/logos.cpp`: downloading, decoding and storing airline logos
- `src/types.cpp`: friendly aircraft names (A20N → A320neo) and aircraft classes
- `src/web.cpp`: the JSON API behind the web app
- `src/follow.cpp`, `src/follow_logic.h`: following one flight until it lands
- `src/recent.cpp`: remembers planes that flew over and left
- `src/flight_kind.h`: sorts flights into passenger, cargo, private, light, helicopter and military
- `test/`: checks for following and kinds of flights, run by GitHub before each release
- `src/cities.cpp`: the nearest city to a followed flight
- `src/ota.cpp`: Wi-Fi updates from GitHub releases
- `.github/workflows/release.yml`: builds and publishes new versions
- `.github/workflows/registry.yml`, `tools/make_registry.py`: the daily list of Canadian airliners
- `src/settings.cpp`: saving settings to flash
- `src/config.h`: pins and panel options
- `web/app.html`: the web app (embedded into `src/webapp.h` at build time)
- `tools/embed_webapp.py`: build step that embeds the app
- `tools/preview_app.py`: runs the app on your PC with fake data
