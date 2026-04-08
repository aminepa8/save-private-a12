# 🪖 Operation: Save Private A12

> ⚠️ **DISCLAIMER**
>
> This project is for **personal, educational use only**. It is designed to restore internet connectivity to a device with broken hardware using equipment you own.
>
> - Only use on networks and devices you own or have explicit permission to use.
> - The author is not responsible for any misuse or damages.
> - By using this software, you agree to use it legally and ethically.

---

A WiFi → USB Ethernet bridge built on the ESP32-S3.  
Gives internet access to a phone with broken WiFi/Bluetooth via USB-C OTG — no root required.

> **The story:** My Samsung A12's WiFi chip died. Instead of buying a new phone, I turned a $10 ESP32-S3 into a USB Ethernet adapter that bridges my home WiFi directly to the A12 over USB.  
> **Blog post:** [Coming soon]  
> **Author:** Mohammed Amine Moulay (MLY) — Security Engineer

---

## 📸 In Action


![Serial shell on A12](images/shell.png)
*Configuring WiFi credentials via Serial USB Terminal app on the A12 itself*

---

## 🏁 Milestones

### ✅ Milestone 1 — Shell + WiFi working (April 2026)

First successful test: serial shell fully operational on the Samsung A12 via USB OTG.
WiFi credentials set, saved to flash, and connected — all from the A12 itself using Serial USB Terminal.

```
[WiFi] Connecting to: AC47
...........
[WiFi] ✓ Connected!
IP      : 10.246.45.236
Gateway : 10.246.45.43
DNS     : 10.246.45.43
RSSI    : -35 dBm
```

**What worked:**
- `setwifi` → credentials set directly from the phone
- `save` → persisted to NVS flash (survives reboots and power cuts)
- `connect` → WiFi connected in ~3 seconds at -35 dBm (excellent signal)
- Shell running entirely from the A12 via USB OTG — no PC needed

**Next:** USB ECM bridge so the A12 gets actual internet routed through the ESP32.

### ✅ Milestone 2 — Ping + Internet Routing confirmed (April 2026)

Ping command added and tested — ESP32 successfully resolves and reaches google.com over WiFi.
Proves the internet routing layer works end-to-end before tackling the USB bridge.

![Ping working on A12](images/ping.png)
*ping google.com — 4 sent, 4 received, 0% loss, avg 161ms. Green LED = WiFi online.*

```
[Ping] google.com (142.251.142.142) — 4 packets
Reply from 142.251.142.142: seq=1 time=45 ms
Reply from 142.251.142.142: seq=2 time=170 ms
Reply from 142.251.142.142: seq=3 time=215 ms
Reply from 142.251.142.142: seq=4 time=215 ms

--- google.com ping stats ---
4 sent, 4 received, 0% loss
avg RTT: 161 ms
✓ Host is reachable
```

**What worked:**
- `ping google.com` → hostname resolved to `142.251.142.142`
- 4/4 packets received, 0% loss
- TCP reachability check (no ICMP kernel panic 😅)
- Green LED visible on ESP32 confirming WiFi online state

**Next:** USB ECM bridge — make the A12's "Ethernet tethering" pick up the ESP32 as a USB network adapter.

### ⏳ Milestone 3 — USB ECM Bridge (in progress)

Making the A12's "Ethernet tethering" option recognize the ESP32 as a USB Ethernet adapter.
Once this works, the A12 will have full internet with no WiFi chip required.

---

## 🧠 How It Works

```
[Home Router] ──WiFi──► [ESP32-S3] ──USB-C OTG──► [Samsung A12]
                          presents as               sees it as
                        USB ECM device           Ethernet adapter
                                                Settings → Tethering
                                               → Ethernet tethering ✓
```

The ESP32-S3 connects to your home WiFi as a station, then presents itself to Android as a **USB ECM (Ethernet Control Model)** device. Android has native support for USB Ethernet adapters — no drivers, no root, no ADB needed.

WiFi credentials are stored in **ESP32 NVS flash** — they survive reboots and power cuts.

---

## 🛠️ Hardware

| Component | Details |
|-----------|---------|
| Board | 4D Systems GEN4-ESP32-S3 (ESP32S3-R8N16) |
| Phone | Samsung Galaxy A12 (broken WiFi) |
| Cable | USB-C OTG cable or USB-C to Micro-USB OTG adapter |
| LED | Onboard WS2812B NeoPixel (GPIO 48) — status indicator |

---

## 💡 LED Status

| Color | Meaning |
|-------|---------|
| 🔵 Dim Blue | Idle / no WiFi configured |
| 🟡 Yellow | Connecting to WiFi |
| 🟢 Green | WiFi connected, waiting for A12 |
| 🩵 Cyan | Bridge active — A12 has internet |
| 🔴 Red | Error |

---

## 📱 Setup on Samsung A12

1. Plug ESP32 into A12 via USB-C OTG cable
2. Go to: **Settings → Connections → Mobile Hotspot and Tethering**
3. Enable **"Ethernet tethering"**
4. Open **Serial USB Terminal** app → connect at **115200 baud**
5. Configure WiFi (see commands below)

---

## 🖥️ Shell Commands

```
  private-a12 > scan                    → Scan nearby WiFi networks
  private-a12 > setwifi <SSID> <PASS>   → Set WiFi credentials
  private-a12 > save                    → Save credentials to flash (survives reboot)
  private-a12 > connect                 → Connect to WiFi now
  private-a12 > forget                  → Clear saved credentials
  private-a12 > status                  → Show IP, signal, bridge status
  private-a12 > reboot                  → Restart ESP32
  private-a12 > help                    → Show command menu
```

### Example session
```
  private-a12 > scan
  Found 3 network(s):
  #    SSID                             RSSI   Ch      Security
  1    MyHomeWiFi                       -42    6       WPA2
  2    Neighbor_5G                      -71    36      WPA3

  private-a12 > setwifi MyHomeWiFi mypassword123
  Credentials set → SSID: MyHomeWiFi | PASS: *************

  private-a12 > save
  ✓ Saved to flash: SSID=MyHomeWiFi
  Will auto-connect on next reboot.

  private-a12 > connect
  [WiFi] Connecting to: MyHomeWiFi
  ....
  [WiFi] ✓ Connected!
  IP Address : 192.168.1.105
  Gateway    : 192.168.1.1

  private-a12 > status
  WiFi      : ✓ Connected
  SSID      : MyHomeWiFi
  IP        : 192.168.1.105
  RSSI      : -44 dBm
  USB Bridge: ✓ Active (A12 should have internet)
```

---

## 💻 Flash the ESP32

### Requirements
- [PlatformIO](https://platformio.org/)
- Linux / macOS / Windows

### Clone & Flash
```bash
git clone https://github.com/aminepa8/save-private-a12
cd save-private-a12
pio run --target upload
pio device monitor
```

### First flash bootloader trick (ESP32-S3)
If upload fails:
1. Run `pio run --target upload`
2. When you see `Connecting......`
3. Hold **IO0 (BOOT)** → tap **EN (RESET)** → release **IO0**

---

## 🗺️ Roadmap

**Phase 1 — Shell & WiFi** ✅
- [x] WiFi station connection with NVS credential storage
- [x] Interactive serial shell (scan, setwifi, save, connect, status)
- [x] LED status indicator (idle / connecting / online / error)
- [x] WiFi watchdog / auto-reconnect on drop
- [x] Tested on Samsung A12 via USB OTG — Serial USB Terminal app
- [x] ping command — hostname resolution + TCP reachability (0% loss to google.com)

**Phase 2 — USB ECM Bridge** ⏳
- [ ] USB ECM device enumeration (A12 sees ESP32 as Ethernet adapter)
- [ ] Full packet bridge (lwIP netif ↔ USB ECM)
- [ ] DHCP server for A12
- [ ] DNS forwarding

**Phase 3 — Polish** 📋
- [ ] Signal strength live monitor in shell
- [ ] Multi-network fallback (try saved networks in order)
- [ ] Web config page served over USB
- [ ] Battery-powered portable mode

---

## 📄 License

MIT License — see [LICENSE](LICENSE)

---

## 🙏 Credits

Built with:
- [Adafruit NeoPixel](https://github.com/adafruit/Adafruit_NeoPixel)
- [ESP-IDF TinyUSB](https://github.com/espressif/esp-idf/tree/master/components/tinyusb)
- [PlatformIO](https://platformio.org/)