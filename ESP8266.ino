#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <NewPing.h>

#define TRIG_PIN D6
#define ECHO_PIN D7
#define MAX_DISTANCE 30
#define LED_PIN D0

// Relay pins
int relays[5] = {D1, D2, D3, D5, D4};

// Wi-Fi credentials
const char* ssid = "Aman_Jio";
const char* password = "amaN@2007";

ESP8266WebServer server(80);
NewPing sonar(TRIG_PIN, ECHO_PIN, MAX_DISTANCE);

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);

  // Setup relays
  for (int i = 0; i < 5; i++) {
    pinMode(relays[i], OUTPUT);
    digitalWrite(relays[i], HIGH);
  }
  digitalWrite(relays[3], LOW);

  // Blink LED while connecting
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    digitalWrite(LED_PIN, !digitalRead(LED_PIN));
    delay(400);
    Serial.print(".");
  }

  digitalWrite(LED_PIN, LOW);
  Serial.println("\nWiFi Connected!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  // Route handlers
  server.on("/", handleRoot);
  server.on("/toggle", handleToggle);
  server.on("/water", handleWaterLevel);
  server.on("/autoPump", handleAutoPump);

  server.begin();
  Serial.println("HTTP server started");
}

void loop() {
  server.handleClient();

  static unsigned long lastPrint = 0;
  if (millis() - lastPrint > 1500) {
    lastPrint = millis();
    float distance = sonar.ping_cm();
    if (distance == 0) distance = MAX_DISTANCE;
    float level = 15.71 - distance;
    level = constrain(level, 0, 15.71);
    lastWaterLevel = level;

    Serial.print("Current Water Level: ");
    Serial.print(level);
    Serial.println(" cm");
  }
}

void handleRoot() {
  String html = R"====(
  <!DOCTYPE html>
  <html>
  <head>
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <style>
      body {
        font-family: 'Poppins', sans-serif;
        background: linear-gradient(135deg, #0f2027, #203a43, #2c5364);
        color: white;
        text-align: center;
        margin: 0;
        padding: 0;
      }
      h1 {font-size: 1.8em; margin-top: 20px;}
      .relay-container {
        display: flex; flex-wrap: wrap; justify-content: center; gap: 15px; margin-top: 20px;
      }
      .relay {
        background: rgba(255,255,255,0.1); border-radius: 10px;
        padding: 15px; width: 140px; box-shadow: 0 0 10px rgba(0,0,0,0.3);
      }
      button {
        background-color: #0078ff; border: none; color: white;
        padding: 8px 15px; border-radius: 6px; font-size: 15px;
        margin-top: 8px; width: 100%; cursor: pointer;
      }
      button:hover { background-color: #005fcc; }
      .water-container {
        background: rgba(255,255,255,0.1); border-radius: 12px;
        padding: 15px; width: 90%; max-width: 400px; margin: 30px auto;
      }
      .bar-outline {
        height: 30px; width: 100%; background-color: rgba(255,255,255,0.2);
        border-radius: 15px; overflow: hidden;
      }
      .bar-fill {
        height: 30px; width: 0%;
        background: linear-gradient(90deg, #00b4db, #0083b0);
        border-radius: 15px; transition: width 0.5s ease;
      }
      .info {margin-top: 20px; font-size: 0.9em; color: #ddd;}
    </style>
    <script>
      // Toggle normal relays
      function toggleRelay(id) {
        fetch('/toggle?relay=' + id);
      }

      // Toggle Auto Pump feature
      function toggleAutoPump() {
        fetch('/autoPump?toggle=1')  // explicit toggle
          .then(res => res.text())
          .then(status => {
            document.getElementById('autoPumpBtn').innerText = "Auto Pump: " + status;
          });
      }


      // Update water level bar
      function updateWaterLevel() {
        fetch('/water')
          .then(res => res.text())
          .then(level => {
            document.getElementById('waterText').innerText = "Current Level: " + level + " cm";
            let percentage = (level / 15.71) * 100;
            document.getElementById('bar').style.width = percentage + "%";
          });
      }

      // Update every second
      setInterval(updateWaterLevel, 1000);

      window.onload = () => {
        updateWaterLevel();

        // Initialize Auto Pump button text
        fetch('/autoPump')
          .then(res => res.text())
          .then(status => {
            document.getElementById('autoPumpBtn').innerText = "Auto Pump: " + status;
          });
      };
    </script>
  </head>
  <body>
    <h1>Smart IoT Dashboard</h1>
    <div class="relay-container">
      <div class="relay"><h3>Green Bulb</h3><button onclick="toggleRelay(0)">Toggle</button></div>
      <div class="relay"><h3>White Bulb</h3><button onclick="toggleRelay(1)">Toggle</button></div>
      <div class="relay"><h3>Orange Bulb</h3><button onclick="toggleRelay(2)">Toggle</button></div>
      <div class="relay"><h3>Smart IoT Light</h3><button onclick="toggleRelay(3)">Toggle</button></div>
      <div class="relay"><h3>Pump</h3><button onclick="toggleRelay(4)">Toggle</button></div>
      <div class="relay"><h3>Auto Pump</h3><button onclick="toggleAutoPump()">Toggle</button></div>
    </div>
    <div class="water-container">
      <h3>Water Level Indicator</h3>
      <div class="bar-outline"><div class="bar-fill" id="bar"></div></div>
      <p id="waterText">Loading...</p>
    </div>
    <div class="info">
      Wi-Fi Connected | IP: )====" + WiFi.localIP().toString() + R"====(
    </div>
  </body>
  </html>
  )====";

  server.send(200, "text/html", html);
}

void handleToggle() {
  if (server.hasArg("relay")) {
    int relay = server.arg("relay").toInt();
    relayStates[relay] = !relayStates[relay];
    digitalWrite(relays[relay], relayStates[relay] ? LOW : HIGH);
  }
  server.send(200, "text/plain", "OK");
}
void handleAutoPump() {
  if (server.hasArg("toggle")) { // Only toggle when explicitly requested
    autoPumpEnabled = !autoPumpEnabled;
    digitalWrite(relays[4], autoPumpEnabled ? LOW : HIGH); // Active LOW
  }
  server.send(200, "text/plain", autoPumpEnabled ? "ON" : "OFF");
}

void handleWaterLevel() {
  const int samples = 5;  
  float sumDistance = 0;

  for (int i = 0; i < samples; i++) {
    float d = sonar.ping_cm();
    if (d == 0) d = MAX_DISTANCE;  
    sumDistance += d;
    delay(10);
  }

  float avgDistance = sumDistance / samples;
  float level = 15.71 - avgDistance;

  if (level < 1.0) level = 0;  
  level = constrain(level, 0, 15.71);

  // Auto Pump Control
  if (autoPumpEnabled) {
    if (level <= pumpOnLevel && !relayStates[4]) {
      digitalWrite(relays[4], LOW);   // turn pump ON
      relayStates[4] = true;
    } 
    else if (level >= pumpOffLevel && relayStates[4]) {
      digitalWrite(relays[4], HIGH);  // turn pump OFF
      relayStates[4] = false;
    }
  }

  server.send(200, "text/plain", String(level, 2));
}

