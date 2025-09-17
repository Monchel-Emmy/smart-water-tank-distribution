#define BLYNK_TEMPLATE_ID "TMPL4bvzW-9is"
#define BLYNK_TEMPLATE_NAME "IoT water distribution system"
#define BLYNK_AUTH_TOKEN "nZGagTwmwpbhDy1qpVWeF6LGZnd4CDML"


#include <WiFi.h>
#include <HTTPClient.h>
#include <UrlEncode.h>
#include <BlynkSimpleEsp32.h>

// WiFi credentials
char ssid[] = "Olive";
char pass[] = "Olive123";  
// Pins
#define WATER_SENSOR 34       
#define pump 19               
#define RED 12
#define YELLOW 13
#define BLUE 14
#define FLOW_SENSOR 15

// Flow sensor variables
volatile int pulseCount = 0;
unsigned long lastFlowTime = 0;

// Pump and alert
bool pumpStatus = false;      
bool alertSent = false;

// Interrupt for flow sensor
void IRAM_ATTR countPulse() {
  pulseCount++;
}

void setup() {
  Serial.begin(115200);
  pinMode(pump, OUTPUT);
  pinMode(RED, OUTPUT);
  pinMode(YELLOW, OUTPUT);
  pinMode(BLUE, OUTPUT);
  digitalWrite(pump, LOW);

  pinMode(FLOW_SENSOR, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(FLOW_SENSOR), countPulse, FALLING);

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
}
// Read and send flood sensor data
void sendSensorData() {
  int waterValue = analogRead(WATER_SENSOR);
  Blynk.virtualWrite(V1, waterValue);

  Serial.print("Water Level: ");
  Serial.println(waterValue);

  if (waterValue <= 600 && !alertSent) {
    digitalWrite(RED, HIGH);
    digitalWrite(YELLOW, LOW);
    digitalWrite(BLUE, LOW);
    digitalWrite(pump, HIGH);
    alertSent = true;
    pumpStatus = true;
  } else if (waterValue > 600 && waterValue <= 3000) {
    digitalWrite(YELLOW, HIGH);
    digitalWrite(RED, LOW);
    digitalWrite(BLUE, LOW);
    // digitalWrite(pump, LOW);
    // alertSent = false;
    // pumpStatus = false;
  } else if (waterValue > 3000) {
    digitalWrite(BLUE, HIGH);
    digitalWrite(RED, LOW);
    digitalWrite(YELLOW, LOW);
    digitalWrite(pump, LOW);
    alertSent = false;
    pumpStatus = false;
  }
}
// Read and send flow sensor data
void readWaterFlow() {
  if (millis() - lastFlowTime >= 1000) {
    detachInterrupt(digitalPinToInterrupt(FLOW_SENSOR));

    float flowRate = (pulseCount / 5.5); // L/min
    float flowMilliLitres = (flowRate / 60.0) * 1000.0;

    Serial.print("Flow Rate: ");
    Serial.print(flowRate, 2);
    Serial.print(" L/min\t");
    Serial.print(flowMilliLitres, 0);
    Serial.println(" mL/s");

    Blynk.virtualWrite(V3, flowRate);  // Send to Blynk

    int waterLevel = analogRead(WATER_SENSOR);

    // Send to server
    HTTPClient http;
    http.begin("http://parkingtest.atwebpages.com/save_sensor_data.php");
    http.addHeader("Content-Type", "application/x-www-form-urlencoded");

    String postData = "water_Level=" + String(waterLevel) + "&Flow_Rate=" + String(flowRate, 2);
    int httpResponseCode = http.POST(postData);

    if (httpResponseCode > 0) {
      String response = http.getString();
      Serial.print("Server response: ");
      Serial.println(response);
    } else {
      Serial.print("Error sending data: ");
      Serial.println(httpResponseCode);
    }

    http.end();

    pulseCount = 0;
    lastFlowTime = millis();
    attachInterrupt(digitalPinToInterrupt(FLOW_SENSOR), countPulse, FALLING);
  }
}

// Manual pump control from Blynk
BLYNK_WRITE(V2) {
  pumpStatus = param.asInt();
  digitalWrite(pump, pumpStatus);
}

void loop() {
  Blynk.run();
  sendSensorData();
  readWaterFlow();
  delay(1000);
}
