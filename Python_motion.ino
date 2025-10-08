#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <Servo.h>

// ----------------- WiFi & API -----------------
const char* ssid = "WAZMU";
const char* password = "Dare200win";
const String API_KEY = "super-secret-key-please-change";

// ----------------- Pins -----------------
const int ledPin = D2;    // LED pin
const int servoPin = D5;  // Servo pin

// ----------------- Blink Control -----------------
enum BlinkState { OFF, SLOW, FAST };
BlinkState blinkState = OFF;
unsigned long lastBlink = 0;
unsigned long blinkInterval = 1000;

// ----------------- Motion Flag -----------------
bool motionDetected = false;

// ----------------- Servo -----------------
Servo myservo;

// ----------------- Web Server -----------------
ESP8266WebServer server(80);

// ----------------- Functions -----------------
void setBlink(BlinkState s) {
  blinkState = s;
  if (blinkState == SLOW) blinkInterval = 1000;
  else if (blinkState == FAST) blinkInterval = 200;
  else blinkInterval = 0;

  // Update LED and servo immediately
  if (blinkState == OFF || blinkState == SLOW) {
    digitalWrite(ledPin, LOW);
    myservo.write(0);   // reset servo when no motion
  } 
  else if (blinkState == FAST) {
    myservo.write(45);  // servo moves to 45° on motion
  }
}

// Authorization check
bool checkAuth() {
  String auth = server.header("Authorization");
  return auth == ("Bearer " + API_KEY);
}

// ----------------- Web Handlers -----------------
void handleRoot() {
  String html = "<html><head><title>Security Dashboard</title>";
  html += "<style>body{font-family:Arial;text-align:center;}button{padding:12px;margin:8px;font-size:16px;}</style></head><body>";
  html += "<h1>Security System</h1>";
  html += "<p>Blink: ";
  if (blinkState == FAST) html += "FAST";
  else if (blinkState == SLOW) html += "SLOW";
  else html += "OFF";
  html += "</p>";
  html += motionDetected ? "<h2 style='color:red;'>⚠️ Motion Detected!</h2>" : "<h2 style='color:green;'>✅ No Motion</h2>";
  html += "<p><a href=\"/reset\"><button>Reset</button></a></p>";
  html += "</body></html>";
  server.send(200, "text/html", html);
}

void handleFast() {
  if (!checkAuth()) { server.send(401, "text/plain", "Unauthorized"); return; }
  setBlink(FAST);
  server.send(200, "text/plain", "OK - FAST");
  Serial.println("Received /fast");
}

void handleSlow() {
  if (!checkAuth()) { server.send(401, "text/plain", "Unauthorized"); return; }
  setBlink(SLOW);
  server.send(200, "text/plain", "OK - SLOW");
  Serial.println("Received /slow");
}

void handleAlert() {
  if (!checkAuth()) { server.send(401, "text/plain", "Unauthorized"); return; }
  motionDetected = true;
  setBlink(FAST);      // LED FAST + servo to 45°
  server.send(200, "text/plain", "ALERT TRIGGERED");
  Serial.println("Received /alert");
}

void handleReset() {
  if (!checkAuth()) { server.send(401, "text/plain", "Unauthorized"); return; }
  motionDetected = false;
  setBlink(SLOW);      // LED SLOW + servo back to 0°
  server.send(200, "text/plain", "RESET OK");
  Serial.println("Received /reset");
}

// ----------------- Setup -----------------
void setup() {
  Serial.begin(115200);

  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);

  myservo.attach(servoPin);
  myservo.write(0);   // start at 0°, static
  delay(500);         // allow servo to reach position

  // Connect WiFi
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(400);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("Connected! IP: ");
  Serial.println(WiFi.localIP());

  // Define routes
  server.on("/", HTTP_GET, handleRoot);
  server.on("/fast", HTTP_GET, handleFast);
  server.on("/slow", HTTP_GET, handleSlow);
  server.on("/alert", HTTP_GET, handleAlert);
  server.on("/reset", HTTP_GET, handleReset);

  server.begin();
  Serial.println("Web server started");

  setBlink(SLOW); // default state: slow blink, servo static
}

// ----------------- Loop -----------------
void loop() {
  server.handleClient();

  // LED blinking logic
  if (blinkState != OFF && blinkInterval > 0) {
    unsigned long now = millis();
    if (now - lastBlink >= blinkInterval) {
      int level = digitalRead(ledPin) ^ 1; // toggle LED
      digitalWrite(ledPin, level);
      lastBlink = now;

      // Move servo according to LED state
      if (blinkState == FAST && level == HIGH) {
        myservo.write(45); // move servo to 45° when LED ON
      } else if (blinkState == FAST && level == LOW) {
        myservo.write(0);  // optional: reset servo when LED OFF for "swing" effect
      } 
      // For SLOW or OFF, keep servo at 0°
      else if (blinkState == SLOW || blinkState == OFF) {
        myservo.write(0);
      }
    }
  }
}
