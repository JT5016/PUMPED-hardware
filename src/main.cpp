#include "max6675.h"
#include "time.h"
#include <Wire.h>
#include <WiFi.h>
#include <LiquidCrystal_I2C.h>
#include <Arduino.h>
#include <HX711.h>
#include <HardwareSerial.h>
#include <Adafruit_Thermal.h>
#include <HTTPClient.h>
#include <WebServer.h>
#include <Preferences.h>
#include <ArduinoJson.h>

// HX711 circuit wiring
const int LOADCELL_DOUT_PIN = 23;
const int LOADCELL_SCK_PIN = 4;

HX711 scale;

void setup() {

  Serial.begin(9600);
  Serial.println("Initializing the scale");
  scale.begin(LOADCELL_DOUT_PIN, LOADCELL_SCK_PIN);
  scale.set_scale();
  scale.tare(); 
}

void loop() {
  Serial.println("one reading: ");
  Serial.print(scale.get_units(), 1);
   delay(1000);

}
/*
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

//–– Wi-Fi credentials ––//
//const char* ssid = "Damar";
//const char* password = "SD2pumped";
const char* ssid = "JDphone";
const char* password = "Jd102902!";


//–– Server ––//
const char* serverBase = "http://172.20.10.9:5001";

//–– Globals ––//
String jwtToken = "";
float fakeVolume = 17.5;

//–– Helpers ––//
bool loginAndGetToken() {
  HTTPClient http;
  http.begin(String(serverBase) + "/auth/login");
  http.addHeader("Content-Type", "application/json");

  // Updated with your password
  String loginPayload = "{\"username\":\"jason1029\",\"password\":\"Jd102902!\"}";
  int status = http.POST(loginPayload);

  if (status != 200) {
    Serial.printf("[LOGIN] failed, code=%d\n", status);
    http.end();
    return false;
  }

  String body = http.getString();
  http.end();

  // parse {"message":"Login successful","token":"..."}
  JsonDocument doc;
  auto err = deserializeJson(doc, body);
  if (err) {
    Serial.println("[LOGIN] JSON parse failed");
    return false;
  }

  jwtToken = doc["token"].as<String>();
  Serial.println("[LOGIN] got token:");
  Serial.println(jwtToken);
  return true;
}

void setup() {
  Serial.begin(9600);
  WiFi.begin(ssid, password);
  Serial.print("Connecting to Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWi-Fi connected!");

  // 1) Login on boot
  if (!loginAndGetToken()) {
    Serial.println("Login failed – measurements will 401 until fixed.");
  }
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi dropped, reconnecting...");
    WiFi.reconnect();
    delay(1000);
    return;
  }

  HTTPClient http;
  http.begin(String(serverBase) + "/measurements");
  http.addHeader("Content-Type", "application/json");
  http.addHeader("Authorization", "Bearer " + jwtToken);

  // build payload
  String payload = String("{\"volume\":") + String(fakeVolume, 2) + String("}");
  int status = http.POST(payload);

  if (status == 401) {
    // token expired or invalid → re-login once
    Serial.println("[POST] 401 Unauthorized, refreshing token...");
    http.end();
    if (loginAndGetToken()) {
      // retry once
      http.begin(String(serverBase) + "/measurements");
      http.addHeader("Content-Type", "application/json");
      http.addHeader("Authorization", "Bearer " + jwtToken);
      status = http.POST(payload);
    }
  }

  if (status > 0) {
    Serial.printf("[POST] code: %d\n", status);
    String resp = http.getString();
    Serial.printf("  Body: %s\n", resp.c_str());
  } else {
    Serial.printf("[POST] failed: %s\n", http.errorToString(status).c_str());
  }

  http.end();
  delay(10000);
}

 /*
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

//–– Server ––//
const char* serverBase = "http://172.20.10.9:5001"; //Isaiah hotspot
// U
//–– Globals ––//
String jwtToken = "";
float fakeVolume = 16.3;

Preferences prefs;
WebServer server(80);
//–– Provisioning flag ––
volatile bool credsSaved;

//quick HTML code for input form//
void handleRoot() {
  server.send(200, "text/html",
    "<h1>PUMPED Setup</h1>"
    "<form action=\"/save\" method=\"POST\">"
      "Username:<br><input name=\"user\"><br>"
      "Password:<br><input name=\"pass\" type=\"password\"><br><br>"
      "WiFi SSID:<br><input name=\"wssid\"><br>"
      "WiFi Pass:<br><input name=\"wpass\" type=\"password\"><br><br>"
      "<input type=\"submit\" value=\"Save\">"
    "</form>"
  );
}

void handleSave() {
  prefs.begin("auth", false);
  prefs.putString("user",      server.arg("user"));
  prefs.putString("pass",      server.arg("pass"));
  prefs.putString("wifi_ssid", server.arg("wssid"));
  prefs.putString("wifi_pass", server.arg("wpass"));
  prefs.end();
  credsSaved = true;  // signal to exit provisioning
  server.send(200, "text/html",
    "<p>✅ Saved!</p>"
  );
}

//–– Login & get JWT ––//
bool loginAndGetToken() {
  prefs.begin("auth", true);
  String user = prefs.getString("user");
  String pass = prefs.getString("pass");
  prefs.end();

  HTTPClient http;
  http.begin(String(serverBase) + "/auth/login");
  http.addHeader("Content-Type", "application/json");
  String loginPayload = "{\"username\":\"" + user + "\",\"password\":\"" + pass + "\"}";
  int status = http.POST(loginPayload);

  if (status != 200) {
    Serial.printf("[LOGIN] failed, code=%d\n", status);
    http.end();
    return false;
  }

  String body = http.getString();
  http.end();

  DynamicJsonDocument doc(512);
  if (deserializeJson(doc, body)) {
    Serial.println("[LOGIN] JSON parse failed");
    return false;
  }

  jwtToken = doc["token"].as<String>();
  Serial.println("[LOGIN] got token:");
  Serial.println(jwtToken);
  return true;
}

void setup() {
  Serial.begin(9600);
  delay(500);

  // 1) Start AP-only mode + form server
  WiFi.mode(WIFI_MODE_AP);
  WiFi.softAP("PUMPED-Setup");
  server.on("/",   HTTP_GET,  handleRoot);
  server.on("/save",HTTP_POST, handleSave);
  server.begin();
  Serial.print("AP up: connect to Wi‑Fi “PUMPED-Setup”, IP=");
  Serial.println(WiFi.softAPIP());
  Serial.println("Awaiting credentials via form…");


  prefs.begin("auth", true);
  bool haveCreds = 
       prefs.isKey("user")      && prefs.getString("user").length()      &&
       prefs.isKey("pass")      && prefs.getString("pass").length()      &&
       prefs.isKey("wifi_ssid") && prefs.getString("wifi_ssid").length() &&
       prefs.isKey("wifi_pass") && prefs.getString("wifi_pass").length();
  prefs.end();

  if (haveCreds) {
    credsSaved = true;
    Serial.println("Credentials already saved—giving 30 Seconds to reenter if needed.");
    uint32_t start = millis();
    while (millis() - start < 15000) {
      server.handleClient();
      delay(1);
    }
  }
  // This loop only runs if credsSaved is still false
  while (!credsSaved) {
    server.handleClient();
    delay(1);
  }

  prefs.begin("auth", true);
  String useSsid = prefs.getString("wifi_ssid");
  String usePass = prefs.getString("wifi_pass");


  WiFi.mode(WIFI_MODE_APSTA);  // keep AP up + join hotspot
  WiFi.begin(useSsid.c_str(), usePass.c_str());
  Serial.printf("Joining hotspot '%s'…\n", useSsid.c_str());
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
    server.handleClient();  // still serve form if they re‑provision
  }
  Serial.println("\n✔ Hotspot connected, IP = " + WiFi.localIP().toString());

  // 4) Fetch JWT once
  if (!loginAndGetToken()) {
    Serial.println("❌ Login failed; demo will 401 until fixed.");
  } else {
    Serial.println("✅ Provisioned; entering main loop");
  }
}

void loop() {
  // Always serve provisioning form
  server.handleClient();

  // Keep Wi‑Fi alive
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi‑Fi dropped, reconnecting…");
    WiFi.reconnect();
    delay(1000);
    return;
  }

  // Send measurement
  HTTPClient http;
  http.begin(String(serverBase) + "/measurements");
  http.addHeader("Content-Type", "application/json");
  http.addHeader("Authorization", "Bearer " + jwtToken);
  String payload = String("{\"volume\":") + String(fakeVolume, 2) + String("}");
  int status = http.POST(payload);

  // Auto‑refresh token on 401
  if (status == 401) {
    Serial.println("[POST] 401 Unauthorized; refreshing token");
    http.end();
    if (loginAndGetToken()) {
      http.begin(String(serverBase) + "/measurements");
      http.addHeader("Content-Type", "application/json");
      http.addHeader("Authorization", "Bearer " + jwtToken);
      status = http.POST(payload);
    }
  }

  if (status > 0) {
    Serial.printf("[POST] code: %d\n", status);
    String resp = http.getString();
    Serial.printf("  Body: %s\n", resp.c_str());
  } else {
    Serial.printf("[POST] failed: %s\n", http.errorToString(status).c_str());
  }
  http.end();

  delay(60000);  // wait 1 minute between posts
}
  */