#include <WiFi.h>
#include <WebServer.h>

const char* apSSID = "Smart_Flood_Monitor";
const char* apPassword = "Flood1234";

WebServer server(80);

#define TRIG_PIN 5
#define ECHO_PIN 18
#define RAIN_PIN 34

#define GREEN_LED 25
#define YELLOW_LED 26
#define RED_LED 27
#define BUZZER_PIN 14

const float EMPTY_DISTANCE = 25.0;
const float WARNING_DISTANCE = 15.0;
const float DANGER_DISTANCE = 8.0;

const int RAIN_THRESHOLD = 2000;
const bool WET_WHEN_BELOW_THRESHOLD = true;

float distanceCM = -1;
float waterLevel = 0;
float waterPercentage = 0;

int rainValue = 0;
bool raining = false;
bool sensorError = false;

String waterStatus = "INITIALIZING";

unsigned long previousReadTime = 0;
const unsigned long READ_INTERVAL = 1000;

const char webpage[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Smart Flood Monitoring</title>

<style>
* {
  box-sizing: border-box;
}

body {
  margin: 0;
  padding: 16px;
  font-family: Arial, sans-serif;
  background: #f1f5f9;
  color: #172554;
}

.container {
  max-width: 600px;
  margin: auto;
}

header {
  background: #102a56;
  color: white;
  text-align: center;
  padding: 22px 12px;
  border-radius: 14px;
}

header h2 {
  margin: 0 0 8px;
  font-size: 21px;
}

header p {
  margin: 0;
  font-size: 13px;
}

.connection {
  margin-top: 10px;
  color: #b9f6ca;
  font-size: 13px;
}

.grid {
  display: grid;
  grid-template-columns: 1fr 1fr;
  gap: 12px;
  margin-top: 18px;
}

.card {
  background: white;
  border-radius: 12px;
  padding: 18px 12px;
  text-align: center;
  box-shadow: 0 2px 8px #00000010;
}

.card h3 {
  margin: 0 0 12px;
  font-size: 14px;
  color: #64748b;
}

.value {
  font-size: 27px;
  font-weight: bold;
  color: #102a56;
}

.status {
  margin-top: 16px;
  padding: 20px;
  text-align: center;
  border-radius: 12px;
  background: #e2e8f0;
  font-weight: bold;
}

.normal {
  background: #dcfce7;
  color: #166534;
}

.warning {
  background: #fef3c7;
  color: #92400e;
}

.danger {
  background: #fee2e2;
  color: #991b1b;
}

.error {
  background: #e2e8f0;
  color: #334155;
}

.alert {
  display: none;
  margin-top: 14px;
  padding: 17px;
  border-radius: 12px;
  background: #991b1b;
  color: white;
  text-align: center;
  font-weight: bold;
}

.footer {
  text-align: center;
  margin-top: 20px;
  font-size: 12px;
  color: #64748b;
}
</style>
</head>

<body>
<div class="container">

<header>
  <h2>SMART FLOOD MONITORING</h2>
  <p>ESP32 Based Flood Detection System</p>
  <div class="connection" id="connection">
    Connecting...
  </div>
</header>

<div class="grid">

  <div class="card">
    <h3>Water Level</h3>
    <div class="value" id="level">--%</div>
  </div>

  <div class="card">
    <h3>Sensor Distance</h3>
    <div class="value" id="distance">-- cm</div>
  </div>

  <div class="card">
    <h3>Rainfall Status</h3>
    <div class="value" id="rain">--</div>
  </div>

  <div class="card">
    <h3>Water Condition</h3>
    <div class="value" id="condition">--</div>
  </div>

</div>

<div class="status" id="statusBox">
  Waiting for sensor readings...
</div>

<div class="alert" id="dangerAlert">
  DANGER ALERT!<br>
  Water level has reached the danger threshold.
</div>

<div class="footer">
  Live readings update automatically every second.
  <br><br>
  Smart Flood Detection and Early Warning System
</div>

</div>

<script>
let previousStatus = "";

async function updateDashboard() {
  try {
    const response = await fetch('/data', {
      cache: 'no-store'
    });

    if (!response.ok) {
      throw new Error("Server unavailable");
    }

    const data = await response.json();

    document.getElementById("connection").innerText =
      "ESP32 CONNECTED";

    document.getElementById("level").innerText =
      data.percentage + "%";

    document.getElementById("distance").innerText =
      data.distance < 0 ? "-- cm" : data.distance + " cm";

    document.getElementById("rain").innerText =
      data.rain ? "DETECTED" : "NOT DETECTED";

    document.getElementById("condition").innerText =
      data.status;

    const statusBox = document.getElementById("statusBox");
    const dangerAlert = document.getElementById("dangerAlert");

    statusBox.className = "status";
    statusBox.innerText = "CURRENT CONDITION: " + data.status;

    if (data.error) {
      statusBox.classList.add("error");
      statusBox.innerText = "ULTRASONIC SENSOR ERROR";
      dangerAlert.style.display = "none";
    }
    else if (data.status === "DANGER") {
      statusBox.classList.add("danger");
      dangerAlert.style.display = "block";
    }
    else if (data.status === "WARNING") {
      statusBox.classList.add("warning");
      dangerAlert.style.display = "none";
    }
    else {
      statusBox.classList.add("normal");
      dangerAlert.style.display = "none";
    }

    previousStatus = data.status;

  } catch (error) {
    document.getElementById("connection").innerText =
      "CONNECTION LOST";

    document.getElementById("statusBox").innerText =
      "Unable to receive sensor readings.";

    document.getElementById("statusBox").className =
      "status error";

    document.getElementById("dangerAlert").style.display =
      "none";
  }
}

updateDashboard();
setInterval(updateDashboard, 1000);
</script>

</body>
</html>
)rawliteral";

float readUltrasonicDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration = pulseIn(ECHO_PIN, HIGH, 30000);

  if (duration == 0) {
    return -1;
  }

  return duration * 0.0343 / 2.0;
}

void updateSensors() {
  distanceCM = readUltrasonicDistance();

  rainValue = analogRead(RAIN_PIN);

  if (WET_WHEN_BELOW_THRESHOLD) {
    raining = rainValue < RAIN_THRESHOLD;
  } else {
    raining = rainValue > RAIN_THRESHOLD;
  }

  sensorError = distanceCM < 0;

  if (sensorError) {
    waterLevel = 0;
    waterPercentage = 0;
    waterStatus = "SENSOR ERROR";

    digitalWrite(GREEN_LED, LOW);
    digitalWrite(YELLOW_LED, LOW);
    digitalWrite(RED_LED, LOW);
    digitalWrite(BUZZER_PIN, LOW);

    return;
  }

  waterLevel = EMPTY_DISTANCE - distanceCM;

  if (waterLevel < 0) {
    waterLevel = 0;
  }

  waterPercentage =
    (waterLevel / EMPTY_DISTANCE) * 100.0;

  if (waterPercentage > 100) {
    waterPercentage = 100;
  }

  if (distanceCM <= DANGER_DISTANCE) {
    waterStatus = "DANGER";
  }
  else if (distanceCM <= WARNING_DISTANCE) {
    waterStatus = "WARNING";
  }
  else {
    waterStatus = "NORMAL";
  }

  digitalWrite(GREEN_LED, waterStatus == "NORMAL");
  digitalWrite(YELLOW_LED, waterStatus == "WARNING");
  digitalWrite(RED_LED, waterStatus == "DANGER");

  digitalWrite(BUZZER_PIN, waterStatus == "DANGER");

  Serial.println("-----------------------");
  Serial.print("Distance: ");
  Serial.print(distanceCM);
  Serial.println(" cm");

  Serial.print("Water Level: ");
  Serial.print(waterPercentage);
  Serial.println("%");

  Serial.print("Rain: ");
  Serial.println(raining ? "Detected" : "Not Detected");

  Serial.print("Status: ");
  Serial.println(waterStatus);

  Serial.print("Rain Sensor Raw Value: ");
  Serial.println(rainValue);
}

void handleRoot() {
  server.send_P(200, "text/html", webpage);
}

void handleData() {
  String json = "{";

  json += "\"distance\":";
  json += String(distanceCM, 1);

  json += ",\"percentage\":";
  json += String(waterPercentage, 1);

  json += ",\"rain\":";
  json += (raining ? "true" : "false");

  json += ",\"status\":\"";
  json += waterStatus;
  json += "\"";

  json += ",\"error\":";
  json += (sensorError ? "true" : "false");

  json += "}";

  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

void setup() {
  Serial.begin(115200);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(RAIN_PIN, INPUT);

  pinMode(GREEN_LED, OUTPUT);
  pinMode(YELLOW_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  digitalWrite(GREEN_LED, LOW);
  digitalWrite(YELLOW_LED, LOW);
  digitalWrite(RED_LED, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  analogReadResolution(12);

  WiFi.mode(WIFI_AP);
  WiFi.softAP(apSSID, apPassword);

  Serial.println();
  Serial.println("SMART FLOOD MONITORING");
  Serial.println("Wi-Fi Access Point Started");

  Serial.print("Wi-Fi Name: ");
  Serial.println(apSSID);

  Serial.print("Dashboard Address: http://");
  Serial.println(WiFi.softAPIP());

  server.on("/", HTTP_GET, handleRoot);
  server.on("/data", HTTP_GET, handleData);

  server.begin();

  updateSensors();
}

void loop() {
  server.handleClient();

  if (millis() - previousReadTime >= READ_INTERVAL) {
    previousReadTime = millis();
    updateSensors();
  }
}