#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_ADXL345_U.h>
#include <LiquidCrystal_I2C.h>
#include <TinyGPSPlus.h>


LiquidCrystal_I2C lcd(0x27, 16, 2);
Adafruit_ADXL345_Unified accel = Adafruit_ADXL345_Unified(12345);
HardwareSerial gpsSerial(1);   // UART1 ===> RX=16, TX=17
HardwareSerial gsmSerial(2);   // UART2 ===> RX=26, TX=27
TinyGPSPlus gps;


const float CRASH_THRESHOLD = 20.0;
String phoneNumber = "+919629080840";// you have to change your number...
bool crashTriggered = false;

void checkGSM();
void displayGPSInfo();
void handleCrash();
void sendLocationSMS();
bool isCallActive();
String readGSM();


void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);

  lcd.init();
  lcd.backlight();
  lcd.print("Starting...");

  gpsSerial.begin(9600, SERIAL_8N1, 16, 17);
  gsmSerial.begin(9600, SERIAL_8N1, 26, 27);

  if (!accel.begin()) {
    lcd.clear();
    lcd.print("ADXL ERROR!");
    while (1);
  }
  accel.setRange(ADXL345_RANGE_16_G);

 
  delay(3000);
  while (gpsSerial.available())
    gps.encode(gpsSerial.read());
  if (gps.charsProcessed() < 10) {
    Serial.println(F("No GPS detected: check wiring."));
    lcd.clear();
    lcd.print("GPS WIRING ERR");
    while (true);
  }
  Serial.println("GPS wiring OK — acquiring in background.");

  
  checkGSM();

  Serial.println("System Ready.");
  lcd.clear();
  lcd.print("System Ready");
  delay(1000);
}


void loop() {
 
  while (gpsSerial.available())
    gps.encode(gpsSerial.read());

  if (!crashTriggered) {
    sensors_event_t event;
    accel.getEvent(&event);

    float total = sqrt(
      event.acceleration.x * event.acceleration.x +
      event.acceleration.y * event.acceleration.y +
      event.acceleration.z * event.acceleration.z
    );
    float impact = abs(total - 9.8);

    Serial.print("Impact: ");
    Serial.println(impact);

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Impact:");
    lcd.print(impact, 1);

    if (impact >= CRASH_THRESHOLD) {
      crashTriggered = true;
      handleCrash();
    } else {
      lcd.setCursor(0, 1);
      lcd.print(gps.location.isValid() ? "GPS OK" : "GPS acquiring");
    }

    delay(300);
  }
}


String readGSM() {
  String response = "";
  unsigned long t = millis();
  while (millis() - t < 3000) {   
    while (gsmSerial.available()) {
      char c = (char)gsmSerial.read();
      response += c;
    }
  }
  response.trim();
  Serial.println("RAW: [" + response + "]");  
  return response;
}


void checkGSM() {
  lcd.clear();
  lcd.print("GSM Checking...");
  Serial.println("=== GSM DIAGNOSTICS ===");

  delay(3000);  


  gsmSerial.println("ATE0");
  delay(2000);
  String r = readGSM();
  Serial.println("ATE0: " + r);

 
  bool gsmOK = false;
  for (int i = 0; i < 5; i++) {
    gsmSerial.println("AT");
    delay(1000);
    r = readGSM();
    Serial.println("AT attempt " + String(i+1) + ": [" + r + "]");
    if (r.indexOf("OK") != -1) {
      gsmOK = true;
      break;
    }
  }

  if (!gsmOK) {
    Serial.println("GSM not responding after 5 attempts!");
    Serial.println("Check: 1) Power supply  2) RX/TX pins  3) Baud rate");
    lcd.clear();
    lcd.print("GSM FAIL!");
    while (1);
  }
  Serial.println("GSM module OK");

 
  gsmSerial.println("AT+CPIN?");
  delay(1000);
  r = readGSM();
  Serial.println("CPIN: " + r);
  if (r.indexOf("READY") == -1) {
    Serial.println("SIM not ready! Insert SIM or check PIN lock.");
    lcd.clear();
    lcd.print("SIM NOT READY!");
    while (1);
  }
  Serial.println("SIM ready");

 
  Serial.println("Waiting for network...");
  lcd.clear();
  lcd.print("Network...");
  bool netOK = false;
  for (int i = 0; i < 20; i++) {
    gsmSerial.println("AT+CREG?");
    delay(1000);
    r = readGSM();
    Serial.println("CREG: " + r);
    if (r.indexOf(",1") != -1 || r.indexOf(",5") != -1) {
      Serial.println("Network registered!");
      lcd.clear();
      lcd.print("Network OK");
      netOK = true;
      delay(500);
      break;
    }
  }
  if (!netOK) {
    Serial.println("Network NOT registered! Check BSNL SIM/coverage.");
    lcd.clear();
    lcd.print("NO NETWORK!");
    while (1);
  }


  gsmSerial.println("AT+CSQ");
  delay(500);
  r = readGSM();
  Serial.println("Signal CSQ: " + r);
  lcd.clear();
  lcd.print("Signal OK");

  gsmSerial.println("AT+CMGF=1");
  delay(500);
  r = readGSM();
  Serial.println("CMGF: " + r);


  gsmSerial.println("AT+CSCS=\"GSM\"");
  delay(500);
  r = readGSM();
  Serial.println("CSCS: " + r);

  Serial.println("=== GSM READY ===");
  lcd.clear();
  lcd.print("GSM Ready");
  delay(1000);
}


bool isCallActive() {
  gsmSerial.println("AT+CLCC");
  delay(1000);
  String response = readGSM();
  Serial.println("CLCC: " + response);
  return response.indexOf("+CLCC") != -1;
}


void displayGPSInfo() {
  Serial.println(F("-------------------------------------"));
  Serial.println("Location Info:");

  Serial.print("Latitude:  ");
  Serial.print(gps.location.lat(), 6);
  Serial.print(" ");
  Serial.println(gps.location.rawLat().negative ? "S" : "N");

  Serial.print("Longitude: ");
  Serial.print(gps.location.lng(), 6);
  Serial.print(" ");
  Serial.println(gps.location.rawLng().negative ? "W" : "E");

  Serial.print("Fix:        ");
  Serial.println(gps.location.isValid() ? "Valid" : "Invalid");

  Serial.print("Satellites: ");
  Serial.println(gps.satellites.value());

  Serial.print("Altitude:   ");
  Serial.print(gps.altitude.meters());
  Serial.println(" m");

  Serial.print("Speed:      ");
  Serial.print(gps.speed.kmph());
  Serial.println(" km/h");

  Serial.print("Course:     ");
  Serial.print(gps.course.deg());
  Serial.println(" deg");

  Serial.print("Date:       ");
  if (gps.date.isValid())
    Serial.printf("%02d/%02d/%04d\n", gps.date.day(), gps.date.month(), gps.date.year());
  else
    Serial.println("Invalid");

  Serial.print("Time (UTC): ");
  if (gps.time.isValid())
    Serial.printf("%02d:%02d:%02d\n", gps.time.hour(), gps.time.minute(), gps.time.second());
  else
    Serial.println("Invalid");

  Serial.println(F("-------------------------------------"));
}


void handleCrash() {
  lcd.clear();
  lcd.print("CRASH DETECTED!");
  Serial.println("Crash detected! Calling...");

  displayGPSInfo();

  // Make the call
  gsmSerial.println("ATD" + phoneNumber + ";");
  unsigned long startTime = millis();

  while (1) {
    if (!isCallActive()) {
      Serial.println("Call ended.");
      break;
    }
    if (millis() - startTime > 30000) {
      Serial.println("Timeout — hanging up.");
      gsmSerial.println("ATH");
      break;
    }
    delay(1000);
  }

  lcd.setCursor(0, 1);
  lcd.print("Call Done");
  delay(1000);

 
  sendLocationSMS();

  lcd.clear();
  lcd.print("CRASH DETECTED!");
  lcd.setCursor(0, 1);
  lcd.print("Call+SMS Sent");

  while (1);  
}


void sendLocationSMS() {
  
  String message = "Accident Alert!\n";
  message += "---------------------\n";

  if (gps.location.isValid() && gps.location.age() < 5000) {
    float lat = gps.location.lat();
    float lng = gps.location.lng();

    String latDir = gps.location.rawLat().negative ? "S" : "N";
    String lngDir = gps.location.rawLng().negative ? "W" : "E";

    message += "Lat: "    + String(lat, 6) + " " + latDir + "\n";
    message += "Lng: "    + String(lng, 6) + " " + lngDir + "\n";
    message += "Sats: "   + String(gps.satellites.value())   + "\n";
    message += "Alt: "    + String(gps.altitude.meters(), 1) + " m\n";
    message += "Speed: "  + String(gps.speed.kmph(), 1)      + " km/h\n";
    message += "Course: " + String(gps.course.deg(), 1)      + " deg\n";

    if (gps.date.isValid() && gps.time.isValid()) {
      char dt[40];
      sprintf(dt, "Time: %02d/%02d/%04d %02d:%02d UTC\n",
              gps.date.day(), gps.date.month(), gps.date.year(),
              gps.time.hour(), gps.time.minute());
      message += String(dt);
    }

    message += "---------------------\n";
    message += "Maps: http://maps.google.com/?q=";
    message += String(lat, 6) + "," + String(lng, 6);

  } else {
    message += "No GPS fix at crash time.\n";
    message += "Sats seen: " + String(gps.satellites.value());
  }

  Serial.println("Sending SMS to: " + phoneNumber);
  Serial.println(message);

  gsmSerial.println("AT+CMGF=1");
  delay(1000);
  String r = readGSM();
  Serial.println("CMGF: " + r);

  gsmSerial.println("AT+CMGS=\"" + phoneNumber + "\"");
  delay(2000);
  r = readGSM();
  Serial.println("CMGS prompt: " + r);

  gsmSerial.print(message);
  delay(500);
  gsmSerial.write(26);   

  delay(8000);           
  r = readGSM();
  Serial.println("SMS result: " + r);

  if (r.indexOf("+CMGS") != -1) {
  Serial.println("SMS sent successfully!");

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("SMS SENT");
  lcd.setCursor(0, 1);
  lcd.print("SUCCESS");

} else {
  Serial.println("SMS send failed.");

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("SMS FAILED");
}
}