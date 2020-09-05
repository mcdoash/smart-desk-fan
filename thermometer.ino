#include <dht.h>
#include <LiquidCrystal.h>
#include <Wire.h>
#include "RTClib.h"

//lcd pins
#define RS A0
#define EN A1
#define D4 5
#define D5 4
#define D6 3
#define D7 2

#define DHT11 7
#define FAN 13
#define FAN_BTN 8

//rgb led pins
#define RED 11
#define GREEN 10
#define BLUE 9

dht DHT;
LiquidCrystal lcd(RS, EN, D4, D5, D6, D7);
RTC_DS3231 rtc;

int temp, humid, maxTemp, minTemp, avgTemp, numTemps = 0;
int temps[96]; //get temp every 15 minutes (24 * 4 = 96)
bool fanOn = false, fanSet = false;
DateTime now;
char dateStr[] = "DDD DD  hh:mmap";

//custom chars for lcd
byte upArrow[] = {B00100, B01110, B10101, B00100, B00100, B00100, B00100, B00100};
byte downArrow[] = {B00100, B00100, B00100, B00100, B00100, B10101, B01110, B00100};


void setup() {
  //inital read for min/max temp
  DHT.read11(DHT11);
  minTemp = maxTemp = avgTemp = DHT.temperature;
  
  pinMode(FAN, OUTPUT);
  digitalWrite(FAN, LOW);
  
  pinMode(RED, OUTPUT);
  pinMode(GREEN, OUTPUT);
  pinMode(BLUE, OUTPUT);

  pinMode(FAN_BTN, INPUT);
  
  lcd.begin(16, 2);
  lcd.createChar(1, upArrow);
  lcd.createChar(2, downArrow);
  
  Serial.begin(9600);
  rtc.begin();
  //if(rtc.lostPower()) {
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  //}

  //initial display and led
  displayTime();
  readTemp();
  displayData();
  setLedColour();
  
  delay(1000);
}

void loop() {  
  displayTime();
  setFan();

  //update temp every minute
  if(now.second() == 0){
    readTemp();
    displayData();
    setLedColour();
  }
  delay(100);
}


void displayTime() {
  now = rtc.now();
  lcd.setCursor(0, 0);
  lcd.print(now.toString(dateStr));
}

void readTemp() {
  DHT.read11(DHT11);
  temp = DHT.temperature;
  humid = DHT.humidity;

  if(temp < minTemp) {
    minTemp = temp;
  }
  if(temp > maxTemp) {
    maxTemp = temp;
  }

  //record temp & calc average every 15 minutes
  if(now.minute() % 15 == 0) {
    temps[numTemps] = temp;
    numTemps++;
    
    //update average
    avgTemp = 0;
    for(int i=0; i<numTemps; ++i) {
      avgTemp += temps[i];
    }
    avgTemp /= numTemps;
  }
  
  //reset stats every day
  if(now.hour() == 24 && now.minute() == 0) {
    minTemp = maxTemp = avgTemp = temp;
    memset(temps, 0, sizeof(temps)); //reset temp list
    numTemps = 0;
  }
}

void displayData() {
  Serial.println("update");
  lcd.setCursor(0, 1);
  lcd.print(temp);
  lcd.print((char)223);
  lcd.print("C");
  lcd.print(" ");
  
  if(temp > avgTemp) {
    lcd.write(byte(1));
  }
  else if (temp == avgTemp) {
    lcd.print("=");
  }
  else {
    lcd.write(byte(2));
  }
  
  lcd.print("  ");
  lcd.print(humid);
  lcd.print("%");
}

void setLedColour() {
  if(temp < -20) {
    changeColour(204, 255, 255);
  }
  else if(temp < -10) {
    changeColour(75, 204, 255);
  }
  else if(temp < 0) {
    changeColour(0, 0, 255);
  }
  else if(temp < 10) {
    changeColour(255, 220, 20);
  }
  else if(temp < 20) {
    changeColour(255, 175, 0);
  }
  else if(temp < 30) {
    changeColour(255, 70, 0);
  }
  else if(temp >= 30) {
    changeColour(255, 20, 0);
  }
}

void changeColour(int r, int g, int b) {
  analogWrite(RED, r);
  analogWrite(GREEN, g);
  analogWrite(BLUE, b);
}


void setFan() {/*
  Serial.print("set: ");
  Serial.print(fanSet);
  Serial.print(", on: ");
  Serial.println(fanOn);*/
  //reset every 4 hours
  if(now.hour() % 4 == 0) {
    fanSet = false;
  }
  //check for fan button input
  if(digitalRead(FAN_BTN)){
    fanOn = !fanOn;
    fanSet = true;
    Serial.println("pressed");
  }
  //if temp is greater than 25 degrees and has not been set manually, or has been set to on, turn the fan on
  if((temp > 25 && !fanSet) || (fanOn && fanSet)) {  
    digitalWrite(FAN, HIGH);
    fanOn = true;
  }
  //if temp is less than or equal to 25 degrees and has not been set manually, or has been set to off, turn the fan off
  if((temp <= 25 && !fanSet) || (!fanOn && fanSet)) {
    digitalWrite(FAN, LOW);
    fanOn = false;
  }
}
