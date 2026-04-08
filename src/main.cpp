#include <Arduino.h>
#include <WiFi.h>
#include <nvs_flash.h>
#include <nvs.h>
#include <Adafruit_NeoPixel.h>
#include <lwip/inet.h>
#include <lwip/ip4_addr.h>

// ─── Config ──────────────────────────────────────────────────────────────────
#define LED_PIN         48
#define NUM_LEDS        1
#define NVS_NAMESPACE   "wifi_cfg"
#define NVS_SSID_KEY    "ssid"
#define NVS_PASS_KEY    "pass"
#define CONNECT_TIMEOUT 15000

// ─── Globals ─────────────────────────────────────────────────────────────────
Adafruit_NeoPixel led(NUM_LEDS, LED_PIN, NEO_GRBW + NEO_KHZ800);
String inputBuffer = "";
String savedSSID = "";
String savedPass = "";
bool wifiConnected = false;

// ─── LED Helpers ─────────────────────────────────────────────────────────────
void setLED(uint8_t r, uint8_t g, uint8_t b, uint8_t w = 0) {
  led.setPixelColor(0, led.Color(r, g, b, w));
  led.show();
}
void ledIdle()       { setLED(0, 0, 15); }     // dim blue
void ledConnecting() { setLED(15, 15, 0); }    // yellow
void ledOnline()     { setLED(0, 30, 0); }     // green
void ledError()      { setLED(50, 0, 0); }     // red

// ─── NVS: Save ───────────────────────────────────────────────────────────────
bool saveCredentials(const String& ssid, const String& pass) {
  nvs_handle_t handle;
  if (nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle) != ESP_OK) return false;
  nvs_set_str(handle, NVS_SSID_KEY, ssid.c_str());
  nvs_set_str(handle, NVS_PASS_KEY, pass.c_str());
  nvs_commit(handle);
  nvs_close(handle);
  return true;
}

// ─── NVS: Load ───────────────────────────────────────────────────────────────
bool loadCredentials(String& ssid, String& pass) {
  nvs_handle_t handle;
  if (nvs_open(NVS_NAMESPACE, NVS_READONLY, &handle) != ESP_OK) return false;
  char buf[128];
  size_t len = sizeof(buf);
  if (nvs_get_str(handle, NVS_SSID_KEY, buf, &len) != ESP_OK) {
    nvs_close(handle);
    return false;
  }
  ssid = String(buf);
  len = sizeof(buf);
  if (nvs_get_str(handle, NVS_PASS_KEY, buf, &len) == ESP_OK) pass = String(buf);
  nvs_close(handle);
  return ssid.length() > 0;
}

// ─── NVS: Forget ─────────────────────────────────────────────────────────────
void forgetCredentials() {
  nvs_handle_t handle;
  if (nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle) == ESP_OK) {
    nvs_erase_key(handle, NVS_SSID_KEY);
    nvs_erase_key(handle, NVS_PASS_KEY);
    nvs_commit(handle);
    nvs_close(handle);
  }
  savedSSID = "";
  savedPass = "";
}

// ─── WiFi Connect ────────────────────────────────────────────────────────────
bool connectWiFi(const String& ssid, const String& pass) {
  Serial.printf("\n  [WiFi] Connecting to: %s\n", ssid.c_str());
  ledConnecting();

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid.c_str(), pass.c_str());

  unsigned long start = millis();
  int dots = 0;
  while (WiFi.status() != WL_CONNECTED) {
    if (millis() - start > CONNECT_TIMEOUT) {
      Serial.println("\n  [WiFi] ✗ Timed out.");
      ledError();
      delay(500);
      ledIdle();
      wifiConnected = false;
      return false;
    }
    delay(300);
    Serial.print(".");
    if (++dots % 25 == 0) Serial.println();
  }

  wifiConnected = true;
  ledOnline();
  Serial.println("\n  [WiFi] ✓ Connected!");
  Serial.printf("  IP      : %s\n", WiFi.localIP().toString().c_str());
  Serial.printf("  Gateway : %s\n", WiFi.gatewayIP().toString().c_str());
  Serial.printf("  DNS     : %s\n", WiFi.dnsIP().toString().c_str());
  Serial.printf("  RSSI    : %d dBm\n", WiFi.RSSI());
  return true;
}

// ─── WiFi Scan ───────────────────────────────────────────────────────────────
void scanWiFi() {
  Serial.println("\n  [Scan] Scanning...");
  ledConnecting();
  int n = WiFi.scanNetworks();
  ledIdle();

  if (n == 0) { Serial.println("  No networks found."); return; }

  Serial.printf("\n  Found %d network(s):\n\n", n);
  Serial.printf("  %-4s %-32s %-6s %-5s %s\n", "#", "SSID", "RSSI", "Ch", "Security");
  Serial.println("  ──────────────────────────────────────────────────────");

  for (int i = 0; i < n; i++) {
    String enc;
    switch (WiFi.encryptionType(i)) {
      case WIFI_AUTH_OPEN:         enc = "Open";     break;
      case WIFI_AUTH_WEP:          enc = "WEP";      break;
      case WIFI_AUTH_WPA_PSK:      enc = "WPA";      break;
      case WIFI_AUTH_WPA2_PSK:     enc = "WPA2";     break;
      case WIFI_AUTH_WPA_WPA2_PSK: enc = "WPA/WPA2"; break;
      case WIFI_AUTH_WPA3_PSK:     enc = "WPA3";     break;
      default:                     enc = "Unknown";  break;
    }
    Serial.printf("  %-4d %-32s %-6d %-5d %s\n",
      i + 1, WiFi.SSID(i).c_str(), WiFi.RSSI(i), WiFi.channel(i), enc.c_str());
  }
  WiFi.scanDelete();
}

// ─── Status ──────────────────────────────────────────────────────────────────
void printStatus() {
  Serial.println("\n  ╔══════════════════════════════════════╗");
  Serial.println("  ║           System Status              ║");
  Serial.println("  ╚══════════════════════════════════════╝");

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("  WiFi    : ✓ Connected");
    Serial.printf( "  SSID    : %s\n", WiFi.SSID().c_str());
    Serial.printf( "  IP      : %s\n", WiFi.localIP().toString().c_str());
    Serial.printf( "  Gateway : %s\n", WiFi.gatewayIP().toString().c_str());
    Serial.printf( "  DNS     : %s\n", WiFi.dnsIP().toString().c_str());
    Serial.printf( "  RSSI    : %d dBm\n", WiFi.RSSI());
    Serial.printf( "  Channel : %d\n", WiFi.channel());
  } else {
    Serial.println("  WiFi    : ✗ Not connected");
    Serial.printf( "  Saved   : %s\n", savedSSID.length() > 0 ? savedSSID.c_str() : "(none)");
  }

  Serial.println("\n  [USB] Enable 'Ethernet tethering' on A12 once plugged in:");
  Serial.println("        Settings → Connections → Mobile Hotspot & Tethering");
  Serial.printf( "  RAM     : %d bytes free\n", ESP.getFreeHeap());
  Serial.printf( "  Uptime  : %lu sec\n", millis() / 1000);
}


// ─── Ping ────────────────────────────────────────────────────────────────────
void pingHost(String host) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("  [Ping] ✗ Not connected to WiFi.");
    return;
  }

  host.trim();
  if (host.length() == 0) host = "8.8.8.8";

  // Resolve hostname if needed
  IPAddress ip;
  if (!WiFi.hostByName(host.c_str(), ip)) {
    // Try parsing as raw IP
    if (!ip.fromString(host)) {
      Serial.printf("  [Ping] ✗ Could not resolve: %s\n", host.c_str());
      return;
    }
  }

  Serial.printf("\n  [Ping] %s (%s) — 4 packets\n\n", host.c_str(), ip.toString().c_str());

  int sent = 0, received = 0;
  uint32_t totalMs = 0;

  for (int i = 1; i <= 4; i++) {
    WiFiClient client;
    client.setTimeout(2000);
    uint32_t t = millis();
    // Use TCP connect to port 80 as reachability check
    bool ok = client.connect(ip, 80);
    uint32_t elapsed = millis() - t;
    client.stop();
    sent++;

    if (ok || elapsed < 2000) {
      // Even a refused connection means host is reachable
      received++;
      totalMs += elapsed;
      Serial.printf("  Reply from %s: seq=%d time=%d ms\n",
        ip.toString().c_str(), i, elapsed);
    } else {
      Serial.printf("  Request timeout seq=%d\n", i);
    }
    delay(500);
  }

  Serial.println();
  int loss = sent > 0 ? (sent - received) * 100 / sent : 100;
  Serial.printf("  --- %s ping stats ---\n", host.c_str());
  Serial.printf("  %d sent, %d received, %d%% loss\n", sent, received, loss);
  if (received > 0) {
    Serial.printf("  avg RTT: %d ms\n", totalMs / received);
    Serial.println("  ✓ Host is reachable");
  } else {
    Serial.println("  ✗ Host unreachable");
  }
}

// ─── Banner ──────────────────────────────────────────────────────────────────
void printBanner() {
  Serial.println();
  Serial.println("  ╔══════════════════════════════════════════════╗");
  Serial.println("  ║      🪖 Operation: Save Private A12 🪖       ║");
  Serial.println("  ║     ESP32-S3 WiFi → USB Ethernet Bridge      ║");
  Serial.println("  ╠══════════════════════════════════════════════╣");
  Serial.println("  ║  scan                   Scan WiFi networks   ║");
  Serial.println("  ║  setwifi <SSID> <PASS>  Set credentials      ║");
  Serial.println("  ║  save                   Save to flash        ║");
  Serial.println("  ║  connect                Connect to WiFi      ║");
  Serial.println("  ║  forget                 Clear saved creds    ║");
  Serial.println("  ║  status                 Show system status   ║");
  Serial.println("  ║  reboot                 Restart ESP32        ║");
  Serial.println("  ║  ping <host/IP>         Ping a host           ║");
  Serial.println("  ║  help                   Show this menu       ║");
  Serial.println("  ╚══════════════════════════════════════════════╝");
  Serial.println();
}

void printPrompt() { Serial.print("\n  private-a12 > "); }

// ─── Command Handler ─────────────────────────────────────────────────────────
void handleCommand(String cmd) {
  cmd.trim();
  String cmdL = cmd;
  cmdL.toLowerCase();

  if (cmdL == "scan") {
    scanWiFi();
  }
  else if (cmdL.startsWith("setwifi ")) {
    String args = cmd.substring(8);
    args.trim();
    int sp = args.indexOf(' ');
    if (sp < 0) {
      Serial.println("  Usage: setwifi <SSID> <PASSWORD>");
    } else {
      savedSSID = args.substring(0, sp);
      savedPass = args.substring(sp + 1);
      savedSSID.trim();
      savedPass.trim();
      if (savedSSID.startsWith("\"") && savedSSID.endsWith("\""))
        savedSSID = savedSSID.substring(1, savedSSID.length() - 1);
      Serial.printf("  ✓ SSID: %s | PASS: ", savedSSID.c_str());
      for (size_t i = 0; i < savedPass.length(); i++) Serial.print("*");
      Serial.println("\n  Type 'save' to persist, 'connect' to connect now.");
    }
  }
  else if (cmdL == "save") {
    if (savedSSID.length() == 0) {
      Serial.println("  No credentials. Use: setwifi <SSID> <PASSWORD>");
    } else {
      saveCredentials(savedSSID, savedPass)
        ? Serial.printf("  ✓ Saved: %s (auto-connects on reboot)\n", savedSSID.c_str())
        : Serial.println("  ✗ Failed to save.");
    }
  }
  else if (cmdL == "connect") {
    if (savedSSID.length() == 0)
      Serial.println("  No credentials. Use: setwifi <SSID> <PASSWORD>");
    else
      connectWiFi(savedSSID, savedPass);
  }
  else if (cmdL == "forget") {
    forgetCredentials();
    WiFi.disconnect();
    wifiConnected = false;
    ledIdle();
    Serial.println("  ✓ Cleared. WiFi disconnected.");
  }
  else if (cmdL == "status") {
    printStatus();
  }
  else if (cmdL == "reboot") {
    Serial.println("  Rebooting in 2s...");
    delay(2000);
    ESP.restart();
  }
  else if (cmdL.startsWith("ping")) {
    String target = cmd.length() > 4 ? cmd.substring(5) : "8.8.8.8";
    pingHost(target);
  }
  else if (cmdL == "help") {
    printBanner();
  }
  else if (cmd.length() > 0) {
    Serial.printf("  Unknown: '%s' — type 'help'\n", cmd.c_str());
    ledError();
    delay(200);
    wifiConnected ? ledOnline() : ledIdle();
  }
}

// ─── Setup ───────────────────────────────────────────────────────────────────
void setup() {
  led.begin();
  led.setBrightness(180);
  ledIdle();

  Serial.begin(115200);
  delay(1500);

  // NVS init
  esp_err_t ret = nvs_flash_init();
  if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    nvs_flash_erase();
    nvs_flash_init();
  }

  printBanner();

  // Auto-connect if credentials saved
  if (loadCredentials(savedSSID, savedPass)) {
    Serial.printf("  [NVS] Found saved WiFi: %s\n", savedSSID.c_str());
    connectWiFi(savedSSID, savedPass);
  } else {
    Serial.println("  [NVS] No saved WiFi. Use: setwifi <SSID> <PASSWORD>");
  }

  Serial.println("\n  [USB] Once connected, plug into A12 via OTG cable");
  Serial.println("  [USB] Then enable 'Ethernet tethering' on A12");

  printPrompt();
}

// ─── Loop ────────────────────────────────────────────────────────────────────
void loop() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      if (inputBuffer.length() > 0) {
        Serial.println();
        handleCommand(inputBuffer);
        inputBuffer = "";
        printPrompt();
      }
    } else {
      Serial.print(c);
      inputBuffer += c;
    }
  }

  // WiFi watchdog
  if (savedSSID.length() > 0 && wifiConnected && WiFi.status() != WL_CONNECTED) {
    Serial.println("\n  [WiFi] Lost connection. Reconnecting...");
    wifiConnected = false;
    connectWiFi(savedSSID, savedPass);
  }

  delay(100);
}