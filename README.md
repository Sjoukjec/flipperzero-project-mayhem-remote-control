# Project Mayhem Remote Control 📺🔥

**Turn your Flipper Zero into a universal IR remote you drive from your phone — over WiFi, from anywhere in the room.**

Your phone is the remote. The Flipper is the blaster. No line of sight, no fumbling for the right clicker, no dead AAA batteries in the couch cushions.

---

## We're Tired of Crappy Remotes

You know the ones. Forty-three rubber buttons, thirty-eight of which you've never pressed. The volume rocker that stops working if you look at it wrong. The "smart" TV remote that needs its *own* batteries to change the input on the thing that's plugged into the wall.

So we built the remote we actually wanted:

- 📱 **Your phone is the remote.** A clean, fast touch UI that installs to your home screen like a real app.
- 📡 **Works over WiFi.** The Flipper does the IR blasting — so you can sit in the next room, behind the couch, wherever. No aiming required.
- ⚡ **Instant.** Tap → HTTP → ESP32 → Flipper → IR, in the blink of an eye. Hold-to-repeat on volume and channel.
- 🎛️ **One remote for every TV.** Switch between Sony, LG, Samsung, Philips, and Panasonic profiles with a single tap.
- 🎬 **Macros.** Chain commands into one button. "Movie night" in a tap — or a little *Chaos Mode* for when your roommate leaves the room. 😈
- 🔌 **100% local. No cloud, no account, no app store.** The whole thing self-hosts on the ESP32. Nothing phones home. Nothing tracks you.
- 🛠️ **Hackable by design.** Open serial JSON protocol between the ESP32 and Flipper. Add buttons, add TVs, add mayhem.

---

## How It Works

```
  📱 iPhone / Android          📡 ESP32-S2 Dev Board        🐬 Flipper Zero        📺 TV
  ┌───────────────┐            ┌──────────────────┐         ┌────────────┐
  │  Web Remote   │  WiFi/HTTP │   Mayhem Bridge  │  UART   │  IR Mayhem │  IR
  │  (PWA)        │ ─────────► │   (web server)   │ ──────► │  (app)     │ ─────► 📺
  └───────────────┘            └──────────────────┘  JSON   └────────────┘  blast
```

1. The **web remote** (a PWA) runs on your phone.
2. It talks over WiFi to the **ESP32-S2 WiFi Dev Board**, which runs `mayhem_bridge`.
3. The bridge forwards commands over the serial UART to the **Flipper Zero**.
4. The Flipper fires the actual **infrared** at your TV.

No line of sight between you and the TV — only the *Flipper* needs to see it.

---

## What You Need

- A **Flipper Zero** running the IR Mayhem app
- The official **Flipper Zero WiFi Dev Board (ESP32-S2)**
- A phone (iPhone or Android) with a browser
- A TV that speaks IR (i.e. basically any TV)

---

## Setup

### 1. Flash the ESP32 bridge

```bash
# From the Arduino IDE or arduino-cli, open:
esp32/mayhem_bridge.ino

# Install the ArduinoJson library, select your ESP32-S2 board, and upload.
```

By default it boots in **Access Point mode**:

| Setting | Value |
|---------|-------|
| WiFi network | `Mayhem` |
| Password | `hauntedtv` |
| Address | `http://mayhem.local` (or the AP's IP) |

Prefer to join your home WiFi instead? Set `WIFI_AP_MODE false` and fill in `STA_SSID` / `STA_PASS` at the top of the sketch.

### 2. Load the web remote

The `web/` folder is the remote UI. Either drop it onto the ESP32's filesystem (SPIFFS/LittleFS), or just open `web/index.html` on your phone and point it at the bridge.

**Pro tip:** On iPhone, tap **Share → Add to Home Screen**. It launches full-screen like a native app. 📲

### 3. Connect the Flipper

Seat the Flipper on the WiFi Dev Board, launch **IR Mayhem**, and start pressing buttons on your phone. That's it.

---

## Controls

| Control | What it does |
|---------|--------------|
| **Power** | Toggle TV power |
| **Volume ▲ / ▼** | Hold to ramp |
| **Channel ▲ / ▼** | Hold to fly through channels |
| **D-Pad + OK** | Navigate menus |
| **Mute / Input** | Exactly what you'd hope |
| **Profiles** | Tap a chip to switch TVs instantly |
| **Macros** | One tap, many commands |

---

## Make It Yours

Adding a new TV is just a profile. Adding a new prank is just a macro. The serial protocol is plain JSON:

```json
{ "cmd": "press",   "profile": "LivingRoom_Sony", "button": "Power" }
{ "cmd": "macro",   "name": "Chaos_Mode" }
{ "cmd": "profile", "name": "LivingRoom_Sony" }
```

Fork it. Add your TV. Add a Konami code. Make the mute button play an airhorn. That's the whole point. 🔥

---

## FAQ

**Do I need to point my phone at the TV?**
No. Only the Flipper needs line of sight. You can be anywhere on the WiFi.

**Does it work on stock Flipper firmware?**
It needs the IR Mayhem app installed. The bridge and web remote are firmware-agnostic.

**Is anything sent to the internet?**
No. It's entirely local — self-hosted on the ESP32. No cloud, no account, no telemetry.

**My TV isn't listed.**
Add a profile with your TV's IR codes. The included profiles are just a starting set.

---

## License

MIT — see [LICENSE](LICENSE). Do whatever you want with it.

---

*Built for people who just want the volume to go up when they press the button.* 📺🔥
