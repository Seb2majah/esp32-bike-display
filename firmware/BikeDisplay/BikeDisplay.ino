#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <esp_timer.h>

constexpr int SDA_PIN = 21;
constexpr int SCL_PIN = 22;
constexpr int SECONDS_PER_DAY = 86400;
constexpr char WIFI_NAME[] = "BikeDisplay";
constexpr char WIFI_PASSWORD[] = "BikeDemo2026";

Adafruit_SSD1306 oled(128, 64, &Wire, -1);
WebServer server(80);
bool serverReady = false;
bool clockSet = false;
int syncedSeconds = 0;
int64_t syncedAt = 0;
int64_t lastDraw = 0;
String turn;
String distanceMeters;

const char CONTROL_PAGE[] = R"html(
<!doctype html>
<html lang="en">
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Bike Display</title>
<style>
body{font:18px system-ui;max-width:32rem;margin:2rem auto;padding:0 1rem}
button,input,select{font:inherit;padding:.6rem;margin:.35rem 0}
label{display:block}button{cursor:pointer}
</style>
<h1>Bike Display</h1>
<button id="sync">Sync phone time</button>
<form id="cue">
  <label for="direction">Direction</label>
  <select id="direction" name="turn">
    <option value="left">Left</option>
    <option value="right">Right</option>
    <option value="straight">Straight</option>
    <option value="clear">Clear instruction</option>
  </select>
  <label for="distance">Distance in meters (optional)</label>
  <input id="distance" name="meters" type="number" min="0" max="999" step="1">
  <button type="submit">Send instruction</button>
</form>
<p id="status" role="status"></p>
<script>
async function send(path, fields) {
  const status = document.querySelector('#status');
  try {
    const response = await fetch(path, {method:'POST', body:new URLSearchParams(fields)});
    status.textContent = await response.text();
  } catch {
    status.textContent = 'Connection lost. Rejoin the BikeDisplay Wi-Fi and reload.';
  }
}
document.querySelector('#sync').addEventListener('click', () => {
  const now = new Date();
  const seconds = now.getHours()*3600 + now.getMinutes()*60 + now.getSeconds();
  send('/clock', {seconds});
});
const form = document.querySelector('#cue');
form.addEventListener('submit', event => {
  event.preventDefault();
  send('/turn', new FormData(form));
});
</script>
</html>
)html";

bool isNumberInRange(const String &value, unsigned int maxValue) {
  if (value.isEmpty() || value.length() > 5) return false;
  for (unsigned int i = 0; i < value.length(); ++i) {
    if (value[i] < '0' || value[i] > '9') return false;
  }
  return static_cast<unsigned long>(value.toInt()) <= maxValue;
}

void drawArrow() {
  if (turn == "left") {
    oled.fillRect(16, 43, 18, 6, SSD1306_WHITE);
    oled.fillTriangle(8, 46, 19, 36, 19, 56, SSD1306_WHITE);
  } else if (turn == "right") {
    oled.fillRect(8, 43, 18, 6, SSD1306_WHITE);
    oled.fillTriangle(34, 46, 23, 36, 23, 56, SSD1306_WHITE);
  } else {
    oled.fillRect(18, 43, 6, 15, SSD1306_WHITE);
    oled.fillTriangle(21, 34, 11, 46, 31, 46, SSD1306_WHITE);
  }
}

void drawScreen() {
  lastDraw = esp_timer_get_time();
  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(3);
  oled.setCursor(0, 0);
  char timeText[9] = "--:--";
  if (clockSet) {
    // Keep the phone's local time moving after the phone disconnects.
    int64_t elapsed = (lastDraw - syncedAt) / 1000000;
    int seconds = (syncedSeconds + elapsed) % SECONDS_PER_DAY;
    snprintf(timeText, sizeof(timeText), "%02d:%02d", seconds / 3600, (seconds / 60) % 60);
  }
  oled.print(timeText);
  oled.drawFastHLine(0, 26, 128, SSD1306_WHITE);
  if (turn.isEmpty()) {
    oled.setCursor(0, 36);
    oled.setTextSize(1);
    oled.println(clockSet ? "No turn sent" : "Wi-Fi: BikeDisplay");
    if (!clockSet) oled.print("Open 192.168.4.1");
  } else {
    drawArrow();
    oled.setCursor(42, 34);
    oled.setTextSize(2);
    if (turn == "left") oled.print("LEFT");
    else if (turn == "right") oled.print("RIGHT");
    else oled.print("AHEAD");

    if (!distanceMeters.isEmpty()) {
      oled.setTextSize(1);
      oled.setCursor(42, 53);
      oled.print(distanceMeters);
      oled.print(" m");
    }
  }
  oled.display();
}

void setClock() {
  String seconds = server.arg("seconds");
  if (!isNumberInRange(seconds, SECONDS_PER_DAY - 1)) {
    server.send(400, "text/plain", "Invalid clock value.");
    return;
  }
  syncedSeconds = seconds.toInt();
  syncedAt = esp_timer_get_time();
  clockSet = true;
  drawScreen();
  server.send(200, "text/plain", "Clock synced.");
}

void setTurn() {
  String nextTurn = server.arg("turn");
  String meters = server.arg("meters");
  if (nextTurn == "clear") {
    turn = "";
    distanceMeters = "";
  } else {
    if (nextTurn != "left" && nextTurn != "right" && nextTurn != "straight") {
      server.send(400, "text/plain", "Unknown direction.");
      return;
    }
    if (!meters.isEmpty() && !isNumberInRange(meters, 999)) {
      server.send(400, "text/plain", "Enter a distance from 0 to 999 meters.");
      return;
    }
    turn = nextTurn;
    distanceMeters = meters;
  }
  drawScreen();
  server.send(200, "text/plain", turn.isEmpty() ? "Instruction cleared." : "Instruction sent.");
}

void setup() {
  Serial.begin(115200);
  Wire.begin(SDA_PIN, SCL_PIN, 100000);
  // Look for the display at either common SSD1306 address.
  uint8_t address = 0;
  for (uint8_t candidate = 0x3C; candidate <= 0x3D; ++candidate) {
    Wire.beginTransmission(candidate);
    if (Wire.endTransmission() == 0) {
      address = candidate;
      break;
    }
  }

  if (address == 0 || !oled.begin(SSD1306_SWITCHCAPVCC, address, true, false)) {
    Serial.println("OLED startup failed. Check wiring and module type, then reset.");
    return;
  }

  drawScreen();
  WiFi.mode(WIFI_AP);
  if (!WiFi.softAP(WIFI_NAME, WIFI_PASSWORD)) {
    Serial.println("Wi-Fi startup failed. Reset the ESP32 and check USB power.");
    oled.clearDisplay();
    oled.setTextSize(1);
    oled.setCursor(0, 0);
    oled.print("Wi-Fi startup failed");
    oled.display();
    return;
  }

  Serial.print("Open http://");
  Serial.println(WiFi.softAPIP());
  server.on("/", HTTP_GET, [] { server.send(200, "text/html", CONTROL_PAGE); });
  server.on("/clock", HTTP_POST, setClock);
  server.on("/turn", HTTP_POST, setTurn);
  server.begin();
  serverReady = true;
}

void loop() {
  if (serverReady) server.handleClient();
  if (clockSet && esp_timer_get_time() - lastDraw >= 250000) drawScreen();
  delay(2);
}
