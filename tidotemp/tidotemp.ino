/*
Name: Tid o Temp
Author: Ville Wennergren
Description: Ett program som visar tiden och temperaturen med hjälp av en skärm, en servo och en NeoPixel-ring
*/

// Include Libraries
#include <Wire.h>
#include <RTClib.h>
#include "uRTCLib.h"
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>
#include <Servo.h>
#include <Adafruit_NeoPixel.h>

// NeoPixel Inställningar
#define NEOPIXEL_PIN 6         
#define NUMPIXELS 24           

// OLED Settings
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Objekt
uRTCLib rtc(0x68);
RTC_DS3231 rtcTime;
Servo servo;
Adafruit_NeoPixel pixels(NUMPIXELS, NEOPIXEL_PIN, NEO_GRB + NEO_KHZ800);

// Veckodagar
char daysOfTheWeek[7][12] = { "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" };

// Knappinställningar
const int buttonPin = 3;
int buttonState = 0;    

// Setup  
void setup() {
  Serial.begin(9600);
  URTCLIB_WIRE.begin();
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();

  servo.attach(9);

  // Konfigurera knapp-pinnen som INPUT_PULLUP 
  pinMode(buttonPin, INPUT_PULLUP);

  // Ställ in tid automatiskt (kör EN gång)
  rtcTime.begin();  
  // rtcTime.adjust(DateTime(F(__DATE__), F(__TIME__)) + TimeSpan(0, 0, 0, 10)); //+ 10 sekunder för att få korrekt tid

  // NeoPixel setup
  pixels.begin();
  pixels.show();
}

// Loop
void loop() {
  rtc.refresh();

  // Läs av knappens status
  buttonState = digitalRead(buttonPin);

  // Om knappen är intryckt, visa stor tid
  if (buttonState == LOW) {
    displayLargeTime();
  } else {
    // Annars visa orginalet
    displayStandardView();
  }

  // Servo temperaturvisare
  float temp = rtc.temp() / 100.0;
  int servoAngle = map(temp * 10, 0, 500, 0, 180);
  servoAngle = constrain(servoAngle, 0, 180);
  servo.write(servoAngle);

  // UPPDATERA NEOPIXEL FÄRG BASERAT PÅ TEMP
  updateNeoPixelTempColor(temp);


  delay(50); 
}

// Funktion för standardvisning
void displayStandardView() {
  DateTime now = rtcTime.now();
  int h = now.hour();
  int m = now.minute();
  int s = now.second();
  int d = now.day();
  int mo = now.month();
  int y = now.year();
  int dow = now.dayOfTheWeek();
  float temp = rtc.temp() / 100.0;

  display.clearDisplay();

  // Digital tid
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  if(h<10) display.print("0"); display.print(h);
  display.print(":");
  if(m<10) display.print("0"); display.print(m);
  display.print(":");
  if(s<10) display.print("0"); display.print(s);

  // Datum + temperatur
  display.setTextSize(1);
  display.setCursor(0, 20);
  display.print(daysOfTheWeek[dow]);
  display.print(" ");
  display.print(d); display.print("/"); display.print(mo); display.print("/"); display.println(y);
  display.print("Temp: "); display.print(temp, 1); display.write(248); display.println("C"); // 248 = °

  // Analog klocka 
  int cx = 96; // centrum x
  int cy = 48; // centrum y
  int r = 15;  // radie

  display.drawCircle(cx, cy, r, SSD1306_WHITE); // klockans kant

  // Beräkna vinklar för visare
  float angleH = (h % 12 + m / 60.0) * 30; // 360/12=30°
  float angleM = (m + s / 60.0) * 6;       // 360/60=6°
  float angleS = s * 6;

  // Rita visarna
  drawHand(cx, cy, angleH, r - 5); // timvisare
  drawHand(cx, cy, angleM, r - 3); // minutvisare
  drawHand(cx, cy, angleS, r - 1); // sekundvisare

  display.display(); 
}

// Funktion för att visa stor tid när knappen är intryckt
void displayLargeTime() {
  DateTime now = rtcTime.now();
  int h = now.hour();
  int m = now.minute();
  int s = now.second();

  display.clearDisplay();

  // Digital tid, stor
  display.setTextSize(2,5); 
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(15, 15); 
  
  if(h<10) display.print("0"); display.print(h);
  display.print(":");
  if(m<10) display.print("0"); display.print(m);
  display.print(":");
  if(s<10) display.print("0"); display.print(s);

  display.display();
}

// Funktion för att rita visare (oförändrad)
void drawHand(int cx, int cy, float angle, int length) {
  float rad = radians(angle - 90);
  int x = cx + length * cos(rad);
  int y = cy + length * sin(rad);
  display.drawLine(cx, cy, x, y, SSD1306_WHITE);
}

//RingLight temp visare
void updateNeoPixelTempColor(float temp) {
    float minTemp = 15.0;
    float maxTemp = 35.0;

    // Begränsa temperaturen inom intervallet för att få rätt färg-mapping
    temp = constrain(temp, minTemp, maxTemp);

    // Mappa temperaturen till ett värde mellan 0 (kallt/blått) och 255 (varmt/rött)
    // Mapning från [minTemp, maxTemp] till [0, 255]
    int colorValue = map(temp * 100, minTemp * 100, maxTemp * 100, 0, 255);
    
    // Invertera värdet för att få blått när det är kallt (lågt värde)
    int blue = 255 - colorValue;
    int red = colorValue;
    int green = 0; 

    // Se till att färgerna håller sig inom 0-255 intervallet
    red = constrain(red, 0, 255);
    blue = constrain(blue, 0, 255);

    // Sätt färgen för alla pixlar på ringen
    for(int i=0; i<NUMPIXELS; i++) {
        // Funktionen setPixelColor tar R, G, B värden
        pixels.setPixelColor(i, pixels.Color(red, green, blue)); 
    }
    pixels.show(); 
}
