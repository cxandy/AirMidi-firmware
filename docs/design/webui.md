# Web UI (`web/`, `firmware/components/webui`, `lib/captive`)

The browser is the only way to configure the box: set Wi-Fi, read the meters, change settings, upload firmware. It is
plain HTML/CSS/JS, gzipped into the firmware and served by `esp_http_server`, plus a WebSocket for live MIDI between
the page and the jacks. This note covers the one awkward moment in that flow: a phone joining the setup access point.

## The setup portal: nobody is told the address

Setup opens an open access point named after the box at `192.168.4.1`. A phone that joins it has to reach the
config page, but it was never told the address, and iOS in particular will not auto-open a captive portal it cannot
verify. Two small pieces fix this, both active only while the access point is up (`net_state() == NET_AP`):

- **A DNS answer that resolves everything to the box** (`lib/captive.c`). A phone's first move after joining is a
  connectivity check — iOS asks for `captive.apple.com`, Android for `connectivitycheck.gstatic.com` — over UDP 53.
  The portal's DNS task (`net.c`, `dns_task`) answers every A/ANY question with `192.168.4.1` and answers AAAA with
  an empty (not NXDOMAIN) reply, so the check resolves rather than timing out. It drops anything that is not a plain
  query (a reply, a non-QUERY opcode, no question, or a name that does not parse), and never answers for a station:
  the socket lives only in `NET_AP`. 8 host tests cover the reply shape, the drop cases and a fuzz of random
  datagrams.
- **A 302 from the web server's 404 handler** (`webui.c`, `portal_redirect`). With a name now pointing at the box, the
  phone fetches its connectivity URL (`/hotspot-detect.html` and the like), which does not exist here. The handler
  answers `NET_AP` requests with `302 Found` → `http://192.168.4.1/` instead of a 404, and the phone opens the setup
  page on its own. With the network switch on, a 404 stays a 404.

The result: a phone that joins the setup network pops the config page within a second or two, with no address to type
and no "this network has no internet" dead end to fall through.

## The status page points at itself during setup

In `NET_AP` the status page shows a portal card (`#portal` in `web/index.html`): the box's own network name, the
address `http://192.168.4.1/` as a link, and a copy button (with an `execCommand` fallback, since `http://` is not a
secure context and the Clipboard API may be absent). Under it, the box's own name (`http://<name>.local`) is the
address to keep: the access point's address stops working the moment the box joins a network, while mDNS follows it
to whatever address the router hands out.

Adding a network tries it first: `+` posts `POST /api/wifi/try` (the phone app's endpoint), and the box joins
once from its own radio while the access point stays up. A try that joins stores the network; one that fails
returns the reason (wrong password, not found, 5 GHz only) and stores nothing, so a failed first setup does not
leave a bad entry in the list. The page polls `GET /api/wifi/try`; the access point follows the station's channel,
so the phone can drop for a moment and the poll keeps asking.

On success the page shows the address the box got and says the network is saved and that it stayed in setup. The
message offers no way out of its own: setup is the page's only way in, so the `leave setup and use wi-fi` row under
the list is the single tap that leaves, and the one that asks. It asks in the page rather than with `confirm()`: the
captive-portal browser a phone reaches this from can swallow native dialogs, leaving a tap that does nothing. The
switch leaves setup and closes the access point under the page, so the question says where to come back to, and how to
put the box back in setup if the network cannot be joined. Once the tap is made the page repeats that address, while
the connection is still up. Tapping the row a second time puts the question away, so the bar carries only the word
that acts.

With the network switch on the box is busy joining and `try` answers 409, so `+` only stores the network there; the
box tries it the next time it looks for one.

The wifi page can also scan from the box itself (`POST /api/wifi/scan`, then a poll of `GET`), the same pair of
endpoints the phone app uses. Tapping a found network fills in the name and opens the password, so a first setup
does not need the SSID typed blind; with the network switch on the box answers 409 and the page says why.

A text tile (`editable()` in `web/app.js`) commits when it loses focus as well as on Enter: tapping `+`, or the
next tile, blurs it first, so discarding the edit there would try the network with an empty password.

The status page's three switches (Bluetooth, network, ESP-NOW) and its Setup action ask the same way, in the page:
a swallowed native dialog would be a tap that does nothing on the very phone whose browser this page opened in, and
each change takes this page's connection down (Bluetooth or ESP-NOW restarts the box, network off switches the radio
off, entering or leaving Setup closes or moves the access point), so the tap only opens the question and confirms it,
and the bar holds one word: the one that acts. Tapping the switch that asked puts the question away again — the same
tap, in the place the thumb already is — so there is no second word to read. The page saves one key at a time through
`POST /api/settings`, which also keeps the radio semantics in one place.

## Phones

The stylesheet is a 1600-unit canvas, scaled by `--u = 100vw / 1600` with a floor. On a 390px phone that would
put a text row at 25px high and a glyph 25px across, under a finger. A `@media (max-width: 760px)` block at the
end of `style.css` is the phone layout: name and activity dot on one header line, the tabs on the next,
full-width fields 48px high, glyphs 44px, lists 52px, text at 14/18px, and the port meters wrapping instead of
running off the right. The block only overrides; the rules above it stay the desktop layout, so a desktop
window, a landscape phone (844px) and a narrow window above 760px keep what they had. The switch is the viewport
width, not a user-agent test: a narrow desktop window gets the roomy layout too, and a phone asking for the
desktop site cannot dodge it.

The one script change is on the input a tile creates (`editable()` in `app.js`): no autocapitalise, autocorrect
or spell check on names and addresses, `inputmode=numeric` for the sysex wait, and a done key on the keyboard.
None of it is visible behind a desk keyboard.

## What is tested where

- `lib/captive.c`: 8 Unity tests (`test/test_captive.c`) — the A/ANY answer, the empty answer for any other type,
  drops for replies, bad opcodes and an unparseable name, and a fuzz that no datagram produces an over-long reply.
- The portal end to end has no test: it needs a real radio and a real phone, so it is a bench check by hand — join
  the setup access point and the page should open on its own. `tools/hil/web_test.py` covers the page and the API
  with the network switch on, not the portal.
- The wifi page's scan and try use the phone app's pair of endpoints (`POST /api/wifi/scan`, then a poll of `GET`;
  the same for `/api/wifi/try`). No host test; `web_test.py` runs with the network switch on, where the box answers 409.
- The phone layout has no test: it is CSS, checked in a phone-sized browser window and by hand on a phone.
