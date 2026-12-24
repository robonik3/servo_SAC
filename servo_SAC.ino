#include <WiFi.h>
#include <WebServer.h>
#include <mbedtls/md.h> // Native cryptographic hardware library for ESP32
#include <secrets.h>
#include <ArduinoJson.h>
#include <ESP32Servo.h>

WebServer server(80);
Servo lockServo;
const char* SECRET_KEY = TEXT_KEY;

void handleSecureUnlock() {
  if (!server.hasArg("plain")) { server.send(400, "text/plain", "Missing Body"); return; }
  
  // Parse incoming JSON strings (Simplify extracting payload)
  String body = server.arg("plain");

  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, body);

  if (error) {
      server.send(400, "text/plain", "Invalid JSON");
      return;
  }

  String incomingTimestamp = doc["timestamp"] | "";
  String incomingHash = doc["hash"] | "";

  // Re-generate the hash on the hardware level
  String localPayload = incomingTimestamp + SECRET_KEY;
  String calculatedHash = getSHA256(localPayload);

  // Validate match
  if (incomingHash.equals(calculatedHash)) {

    Serial.println("Authentication successful!");

    lockServo.write(90);
    Serial.println("Servo moved to 90 degrees");

    delay(3000);

    lockServo.write(0);
    Serial.println("Servo returned to 0 degrees");

    server.send(200, "text/plain", "ACCESS_GRANTED");
} else {
    server.send(403, "text/plain", "INVALID_AUTHENTICATION_HASH");
  }
}

// Helper function leveraging the ESP32 cryptoprocessor
String getSHA256(String payload) {
  byte shaResult[32];
  mbedtls_md_context_t ctx;
  mbedtls_md_type_t md_type = MBEDTLS_MD_SHA256;
  
  mbedtls_md_init(&ctx);
  mbedtls_md_setup(&ctx, mbedtls_md_info_from_type(md_type), 0);
  mbedtls_md_starts(&ctx);
  mbedtls_md_update(&ctx, (const unsigned char*) payload.c_str(), payload.length());
  mbedtls_md_finish(&ctx, shaResult);
  mbedtls_md_free(&ctx);
  
  String hashStr = "";
  for (int i = 0; i < 32; i++) {
    if (shaResult[i] < 0x10) hashStr += "0";
    hashStr += String(shaResult[i], HEX);
  }
  return hashStr;
}

void setup() {
    Serial.begin(115200);

  // Initialize servo
  lockServo.setPeriodHertz(50);
  lockServo.attach(18, 500, 2400);

  lockServo.write(0);

  Serial.println("Servo initialized!");

    // Connect to Wi-Fi
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.println("Connecting to WiFi...");
    }

    Serial.println("WiFi connected!");
    Serial.println(WiFi.localIP());.

    // Register HTTP endpoint
    server.on("/secure-unlock", HTTP_POST, handleSecureUnlock);

    // Start web server
    server.begin();

    Serial.println("Web server started!");
}

void loop() {
    server.handleClient();
}