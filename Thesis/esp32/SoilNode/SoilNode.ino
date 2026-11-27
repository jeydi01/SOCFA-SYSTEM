// SoCFA soil sensor node (ESP32 + RS485 soil probe)
//
// Every 10 s: read the probe (moisture, temperature, EC, pH) and send it to
// server.js on the laptop (POST /soil-data), plus a heartbeat (POST /node-status)
// so the dashboard shows the node Online even when the probe gives no reading.
//
// The laptop's address changes every time the phone hotspot starts, so the
// node finds server.js by itself: last address that worked -> usual address
// (.229) -> scan of the hotspot. It also reconnects if Wi-Fi drops.
//
// Before uploading to each node: set NODE_ID (1, 2 or 3) and WIFI_PASSWORD.

#include <WiFi.h>
#include <HTTPClient.h>
#include <Preferences.h>

// ── Change for each node ──────────────────────────────────────────────────────
const int NODE_ID = 1;

// ── Phone hotspot ─────────────────────────────────────────────────────────────
const char* WIFI_SSID     = "no";
const char* WIFI_PASSWORD = "YOUR_HOTSPOT_PASSWORD";

// ── Laptop (server.js) ────────────────────────────────────────────────────────
const uint16_t SERVER_PORT = 3000;
const uint8_t  USUAL_HOST  = 229;            // laptop's usual last number on the hotspot
const unsigned long CYCLE_MS = 10000;        // one reading every 10 s

// RS485 pins (your wiring)
#define RXD2 17
#define TXD2 16

// Modbus request: read 4 registers (moisture, temperature, EC, pH)
byte queryData[] = {0x01, 0x03, 0x00, 0x00, 0x00, 0x04, 0x44, 0x09};
byte receivedData[13];

float soilHumidity;
float soilTemperature;
int   soilEC;
float soilPH;

Preferences prefs;
IPAddress serverIP(0, 0, 0, 0);              // 0.0.0.0 = not found yet
int failedPosts = 0;


// ── Wi-Fi ─────────────────────────────────────────────────────────────────────
bool connectWiFi() {
  if (WiFi.status() == WL_CONNECTED) return true;
  Serial.print("Connecting to Wi-Fi");
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  for (int i = 0; i < 40 && WiFi.status() != WL_CONNECTED; i++) {   // up to 20 s
    delay(500);
    Serial.print(".");
  }
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("\nWi-Fi not found, will retry.");
    return false;
  }
  Serial.print("\nConnected! IP: ");
  Serial.println(WiFi.localIP());
  return true;
}


// ── Find server.js on the hotspot ─────────────────────────────────────────────
bool sameSubnet(IPAddress ip) {
  uint32_t mask = (uint32_t)WiFi.subnetMask();
  return ((uint32_t)ip & mask) == ((uint32_t)WiFi.localIP() & mask);
}

// true if http://ip:3000/api answers "Backend running" (server.js)
bool isSoCFAServer(IPAddress ip) {
  WiFiClient client;
  if (!client.connect(ip, SERVER_PORT, 200)) return false;
  client.print("GET /api HTTP/1.0\r\nHost: socfa\r\n\r\n");
  String reply;
  unsigned long start = millis();
  while (millis() - start < 1000 && (client.connected() || client.available())) {
    while (client.available()) reply += (char)client.read();
    if (reply.indexOf("Backend running") >= 0) break;
    delay(5);
  }
  client.stop();
  return reply.indexOf("Backend running") >= 0;
}

void useServer(IPAddress ip) {
  serverIP = ip;
  failedPosts = 0;
  prefs.putUInt("server", (uint32_t)ip);     // remembered across restarts
  Serial.print("Server found: ");
  Serial.println(ip);
}

bool findServer() {
  IPAddress me = WiFi.localIP();

  // 1. the last address that worked
  IPAddress saved(prefs.getUInt("server", 0));
  if ((uint32_t)saved != 0 && sameSubnet(saved) && isSoCFAServer(saved)) { useServer(saved); return true; }

  // 2. the laptop's usual address on this hotspot
  IPAddress usual(me[0], me[1], me[2], USUAL_HOST);
  if (isSoCFAServer(usual)) { useServer(usual); return true; }

  // 3. scan the hotspot (up to ~1 min)
  Serial.println("Searching the hotspot for the laptop...");
  for (int host = 1; host < 255; host++) {
    if (host == me[3] || host == USUAL_HOST) continue;
    IPAddress ip(me[0], me[1], me[2], host);
    if (isSoCFAServer(ip)) { useServer(ip); return true; }
  }
  Serial.println("Laptop not found. Is server.js running and the laptop on the hotspot?");
  return false;
}


// ── Send to server.js ─────────────────────────────────────────────────────────
int post(const char* path, const char* json) {
  HTTPClient http;
  String url = "http://" + serverIP.toString() + ":" + String(SERVER_PORT) + path;
  http.begin(url);
  http.setTimeout(5000);
  http.addHeader("Content-Type", "application/json");
  int code = http.POST(json);
  http.end();

  if (code > 0) {
    failedPosts = 0;
  } else if (++failedPosts >= 3) {          // laptop gone or its address changed
    Serial.println("Server not answering, searching again.");
    serverIP = IPAddress(0, 0, 0, 0);
  }
  return code;
}


// ── Soil probe ────────────────────────────────────────────────────────────────
bool readSensor() {
  while (Serial2.available()) Serial2.read();          // clear old bytes
  Serial2.write(queryData, sizeof(queryData));
  delay(1000);

  if (Serial2.available() < (int)sizeof(receivedData)) {
    Serial.print("Sensor not responding (bytes: ");
    Serial.print(Serial2.available());
    Serial.println(")");
    return false;
  }
  Serial2.readBytes(receivedData, sizeof(receivedData));
  if (receivedData[0] != 0x01 || receivedData[1] != 0x03) {
    Serial.println("Sensor reply not valid.");
    return false;
  }

  soilHumidity    = ((receivedData[3] << 8) | receivedData[4]) / 10.0;
  soilTemperature = ((receivedData[5] << 8) | receivedData[6]) / 10.0;
  soilEC          =  (receivedData[7] << 8) | receivedData[8];
  soilPH          = ((receivedData[9] << 8) | receivedData[10]) / 10.0;

  Serial.printf("Moisture %.1f %% | Temp %.1f C | EC %d uS/cm | pH %.1f\n",
                soilHumidity, soilTemperature, soilEC, soilPH);
  return true;
}


void setup() {
  Serial.begin(115200);
  Serial2.begin(4800, SERIAL_8N1, RXD2, TXD2);       // RS485
  prefs.begin("socfa", false);
  Serial.printf("\nSoCFA soil node %d\n", NODE_ID);
  connectWiFi();
}

void loop() {
  unsigned long started = millis();

  bool sensorOk = readSensor();

  if (connectWiFi()) {
    if ((uint32_t)serverIP == 0) findServer();

    if ((uint32_t)serverIP != 0) {
      char json[200];
      if (sensorOk) {
        snprintf(json, sizeof(json),
                 "{\"node_id\":%d,\"temperature\":%.1f,\"humidity\":%.1f,\"ec\":%d,\"ph\":%.1f}",
                 NODE_ID, soilTemperature, soilHumidity, soilEC, soilPH);
        Serial.printf("Reading sent: %d\n", post("/soil-data", json));
      }
      snprintf(json, sizeof(json),
               "{\"node_id\":%d,\"sensor_ok\":%s,\"rssi\":%d,\"ip\":\"%s\"}",
               NODE_ID, sensorOk ? "true" : "false", WiFi.RSSI(), WiFi.localIP().toString().c_str());
      post("/node-status", json);
    }
  }

  unsigned long spent = millis() - started;
  if (spent < CYCLE_MS) delay(CYCLE_MS - spent);
}
