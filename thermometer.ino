/*
  Sketch title

  Displays the current date, time, temperature, and humidity on a 16x2 LCD. Keeps track of the day's average temperature and lowest/highest temperature. Also controls a fan based on current temperature, motion detection, and button input.

  The circuit:
  * 16x2 LCD connected to pins A0, A1, 5, 4, 3, 2 with a potentiometer controlling contrast
  * DS3231 real time clock connected to SCL and SDA
  * DHT22 temperature and huminity sensor connected to pin 7
  * 5v fan connected to a transistor on pin 13
  * RGB LED connected to pins 11, 10, and 9
  * HC-SR501 motion detector connected to pin 6
  * Buttons connected to pins 12 and 8

  Created August 26, 2020
  By Ashley McDonald
  Modified September  , 2020
  By Ashley McDonald

  http://url/of/online/tutorial.cc
*/

#include <dht.h>
#include <LiquidCrystal.h>
#include <TM1637Display.h>
#include <Wire.h>
#include <RTClib.h>

//LCD pins
#define RS A0
#define EN A1
#define D4 5
#define D5 4
#define D6 3
#define D7 2

//TM1637 display module pins
//#define CLK 2
//#define DIO 3

#define DHT22 7
#define PIR 6
#define FAN 13
#define FAN_BTN 8

//RGB LED pins
#define RED 11
#define GREEN 10
#define BLUE 9

dht DHT;
LiquidCrystal lcd(RS, EN, D4, D5, D6, D7);
RTC_DS3231 rtc;

int temp, humid, maxTemp, minTemp, avgTemp, numTemps = 0;
int temps[96]; //get temp every 15 minutes (24 * 4 = 96)
bool fanOn = false, fanSet = false; //fan's current state and whether it has been set manually
DateTime now, fanSetTime, lastMotion;
char dateStr[] = "DDD DD  hh:mmap"; //shortened day of the week, 2 digit day, 12 hour format hour:minute am/pm
bool motion = false, active = true;

//custom chars for LCD
byte upArrow[] = {B00100, B01110, B10101, B00100, B00100, B00100, B00100, B00100};
byte downArrow[] = {B00100, B00100, B00100, B00100, B00100, B10101, B01110, B00100};


void setup() {
  //inital read for min/max temp
  DHT.read22(DHT22);
  minTemp = maxTemp = avgTemp = DHT.temperature;

  //set pin modes
  pinMode(FAN, OUTPUT);
  digitalWrite(FAN, LOW);

  //set rgb led modes
  pinMode(RED, OUTPUT);
  pinMode(GREEN, OUTPUT);
  pinMode(BLUE, OUTPUT);

  pinMode(FAN_BTN, INPUT);
  pinMode(PIR, INPUT);

  //start LCD and create custom characters
  lcd.begin(16, 2);
  lcd.createChar(1, upArrow);
  lcd.createChar(2, downArrow);

  //start serial and rtc
  Serial.begin(9600);
  rtc.begin();
  //if(rtc.lostPower()) {
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  //}

  //initial display and LED
  displayTime();
  readTemp();
  displayData();
  setLedColour();

  delay(500);
}

void loop() {  
  displayTime();
  motionDetection();
  setFan();

  //update temp every minute
  if(now.second() == 0){
    readTemp();
    displayData();
    setLedColour();
  }
  delay(100);
}

//Update time and displaya it on the first line of the LCD
void displayTime() {
  now = rtc.now();
  lcd.setCursor(0, 0);
  lcd.print(now.toString(dateStr));
}

//Updates current temperature and humidity. Stores current temperature and updates average every 15 minutes. Resets values once a day
void readTemp() {
  DHT.read22(DHT22);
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
  
  //reset stats at midnight
  if(now.hour() == 24 && now.minute() == 0) {
    minTemp = maxTemp = avgTemp = temp;
    memset(temps, 0, sizeof(temps)); //reset temp list
    numTemps = 0;
  }
}

//Display temperature and humidity data on the second line of the LCD
void displayData() {
  lcd.setCursor(0, 1);
  lcd.print(temp);
  lcd.print((char)223); //degree symbol
  lcd.print("C");
  lcd.print(" ");
  
  //display an up arrow if current temperature is higher than average, down arrow if lower, and equal sign if equal
  if(temp > avgTemp) {
    lcd.write(byte(1));
  }
  else if (temp == avgTemp) {
    lcd.print("=");
  }
  else {
    lcd.write(byte(2));
  }
  //print humidity
  lcd.print("  ");
  lcd.print(humid);
  lcd.print("%");
}

//Set RGB LED colour based on current temp 
void setLedColour() {
  if(temp < -20) {
    changeColour(204, 255, 255); //very light blue
  }
  else if(temp < -10) {
    changeColour(75, 204, 255); //light blue
  }
  else if(temp < 0) {
    changeColour(0, 0, 255); //dark blue
  }
  else if(temp < 10) {
    changeColour(255, 220, 20); //yellow
  }
  else if(temp < 20) {
    changeColour(255, 175, 0); //light orange
  }
  else if(temp < 30) {
    changeColour(255, 70, 0); //dark orange
  }
  else if(temp >= 30) {
    changeColour(255, 20, 0); //red
  }
}

//Change the colour of an RGB LED
void changeColour(int r, int g, int b) {
  analogWrite(RED, r);
  analogWrite(GREEN, g);
  analogWrite(BLUE, b);
}

/*
  Sets the fan based on current temperature, motion detection, and button input.
  
  Fan state conditions(in order of priority):
    1. Off if there has been no motion detected in the last half hour
    2. On/off toggled by button input, reset every two hours
    3. On if tempurature is 25°C or higher
*/
void setFan() {
  //reset fan set state every 2 hours
  if(minutesSince(fanSetTime) > 120) {
    fanSet = false;
  }
  //check for fan button input
  if(digitalRead(FAN_BTN)){
    fanOn = !fanOn; //flip fan status
    fanSet = true;
    Serial.println("pressed");
    fanSetTime = now; //set the last time fan was set to current time
  }
  //if user is considered inactive, turn off the fan
  if(!active) {
    digitalWrite(FAN, LOW);
  }
  else {
    //if temp is greater than or equal to 25 degrees and has not been set manually, or has been set to on, turn the fan on
    if((temp >= 25 && !fanSet) || (fanOn && fanSet)) {  
      digitalWrite(FAN, HIGH);
      fanOn = true;
    }
    //if temp is less than 25 degrees and has not been set manually, or has been set to off, turn the fan off
    else if((temp < 25 && !fanSet) || (!fanOn && fanSet)) {
      digitalWrite(FAN, LOW);
      fanOn = false;
    }
  }
}


//determine if user is currently active by checking for motion in the past half hour
void motionDetection() {
  motion = digitalRead(PIR);
  if(motion) {
    lastMotion = now;
    active = true;
  }
  //set as inactive if no motion in the last half hour
  else if(minutesSince(lastMotion) > 30){
    active = false;
  }
}


//Returns the number of minutes elapsed since a certain date
int minutesSince(DateTime date) {
  return (now.secondstime() - date.secondstime()) / 60;
}
