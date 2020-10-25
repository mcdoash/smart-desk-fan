/*
  Smart Desk Fan, Clock, and Thermometer

  Displays the current date, temperature, and humidity on a 16x2 LCD. Displays time on a 4 digit 7-segment display. Keeps track of the day's average temperature and lowest/highest temperature. Controls a fan based on current temperature, motion detection, and button input. Display and fan power set on/off based on button input and motion detection.

  The circuit:
  * 16x2 LCD connected to a 74HC595 shift register to pins 11(MOSI), 13(SCK), 10(latch) with a potentiometer controlling contrast and the backlight power controlled by a transitor on pin 2
  * TM1637 4 digit 7-segment display module connected to A0 and A1
  * DS3231 real time clock connected to A5(SCL) and A4(SDA)
  * DHT11 temperature and huminity sensor connected to pin 7
  * 5v fan connected to a transistor on pin A2
  * RGB LED connected to pins 6, 5, and 3
  * HC-SR501 motion detector connected to pin 9
  * SPST switch connected to pin 4
  * Momentary push button connected to pin 8

  Created August 26, 2020
  By Ashley McDonald
  Modified September  , 2020
  By Ashley McDonald

  http://url/of/online/tutorial.cc
*/

//libraries 
#include <dht.h>
#include <ShiftedLCD.h>
#include <SPI.h>
#include <TM1637Display.h>
#include <Wire.h>
#include <RTClib.h>

//LCD pin, also connected to 11(MOSI) and 13(SCK) and uses 12(MISO)
#define LATCH 10

//TM1637 display module pins
#define CLK A0
#define DIO A1

//RGB LED pins
#define RED 6
#define GREEN 5
#define BLUE 3

#define DHT11 7
#define PIR 9

//transistor pins
#define FAN A2
#define LCD_POW 2

//button pins
#define FAN_BTN 8
#define POW_BTN 4

dht DHT;
LiquidCrystal lcd(LATCH);
RTC_DS3231 rtc;
TM1637Display timeDisplay(CLK, DIO);

//temperature variables
int temp, humid, maxTemp, minTemp, avgTemp, numTemps = 0;
int temps[96]; //get temp every 15 minutes (24 * 4 = 96)

bool powerSet = false, lastPowerState, fanSet = false; //state of manual button set
bool motion = false, powerOn = true, fanOn = false;

//time variables
DateTime now;
char dateStr[] = "DDD DD"; //shortened day of the week, shortened month name, 2-digit day, 4-digit year

//variables for keeping track of the last time an action occured
unsigned long fanSetTime, powerSetTime, lastMotion, btnWaitTime = 0;

//custom chars for LCD
byte upArrow[] = {B00100, B01110, B10101, B00100, B00100, B00100, B00100, B00100};
byte downArrow[] = {B00100, B00100, B00100, B00100, B00100, B10101, B01110, B00100};


void setup() {
  //inital read to initialize temperature variables
  DHT.read11(DHT11);
  minTemp = maxTemp = avgTemp = DHT.temperature;

  //set fan pin modes
  pinMode(FAN, OUTPUT);
  digitalWrite(FAN, LOW);
  pinMode(FAN_BTN, INPUT);

  //start LCD and create custom characters
  lcd.begin(16, 2);
  lcd.createChar(1, upArrow);
  lcd.createChar(2, downArrow);
 
  //set LCD power pin modes
  pinMode(LCD_POW, OUTPUT);
  digitalWrite(LCD_POW, HIGH);
  pinMode(POW_BTN, INPUT_PULLUP);
  lastPowerState = digitalRead(POW_BTN);

  pinMode(PIR, INPUT);

  //set RBG LED modes
  pinMode(RED, OUTPUT);
  pinMode(GREEN, OUTPUT);
  pinMode(BLUE, OUTPUT);

  //format 4 digit 7 segment display
  timeDisplay.setBrightness(1);
  timeDisplay.clear();

  //start clock
  rtc.begin();
  if(rtc.lostPower()) {
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }

  //initial display and LED
  displayTime();
  readTemp();
  displayData();
  setLedColour();

  Serial.begin(9600);
  delay(500);
}


void loop() {  
  powerBtnCheck();
  motionDetection();
  
  if(powerOn) {
    displayTime();
    setFan();
  
    //update temp every minute
    if(now.second() == 0){
      readTemp();
      displayData();
      setLedColour();
      Serial.print("fan: ");
      Serial.println(fanOn);
      Serial.print("fan set: ");
      Serial.println(fanSet);
      Serial.print(now.hour());
      Serial.print(":");
      Serial.println(now.minute());
      Serial.println();
    }
  }
  
  delay(100);
}


/*
  Checks if the power button has been pressed and sets whether the power has been manually set.
*/
void powerBtnCheck() {
  //reset power set state every 2 hours to allow for motion detection
  if(millis() - powerSetTime > (120 * 60000)) {
    powerSet = false;
  }

  //power button state is off
  if(!digitalRead(POW_BTN) && lastPowerState) {
    powerOn = false;
    powerSet = true;
    lastPowerState = false;
    powerSetTime = millis(); //set the last time power was set to current time
    powerStateChange();
  }
  //power just turned on
  else if(digitalRead(POW_BTN) && !lastPowerState) {
    powerOn = true;
    powerSet = true;
    lastPowerState = true;
    powerSetTime = millis(); //set the last time power was set to current time
    powerStateChange();
  }
}


/*
  Deals with a change of power to on or off. Components effected include the fan, LCD, RGB LED, and 7-segment display.
*/
void powerStateChange() {
  //turn on lcd, rest will be handled in other functions
  if(powerOn) {
    digitalWrite(LCD_POW, HIGH);
    Serial.println("power on");
    readTemp();
    displayData();
    setLedColour();
  }
  //turn off light, displays, and fan
  else {
    Serial.println("power off");
    timeDisplay.clear();
    digitalWrite(LCD_POW, LOW);
    changeColour(0, 0, 0);
    digitalWrite(FAN, LOW);
    fanSet = false; //reset manual fan control
  }
}


/*
  Updates time and displays hours and minutes in 12 hour time on the 7-segment display.
*/
void displayTime() {
  now = rtc.now();
  
  //display time on 7-segment display
  int formatTime = (now.hour() * 100) + now.minute(); //format time into 4 digit number
  if(now.hour() > 12) { //12-hour time
    formatTime -= 1200;
  }
  timeDisplay.showNumberDecEx(formatTime, 0b11100000, false); //display time with middle colon and no leading zeros
}


/*
  Updates current temperature and humidity. Stores current temperature and updates average every 15 minutes. Resets values once a day.
*/
void readTemp() {
  //read temperature and humidity
  DHT.read11(DHT11);
  temp = DHT.temperature;
  humid = DHT.humidity;

  //check for min and max temp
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
    Serial.println("temp list:");
    //update average
    avgTemp = 0;
    for(int i=0; i<numTemps; ++i) {
      avgTemp += temps[i];
      Serial.print("  ");
      Serial.println(temps[i]);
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


/*
  Displays date, temperature, and humidity data on the LCD.
*/
void displayData() {
  //print date
  lcd.setCursor(0, 0);
  lcd.print(now.toString(dateStr));

  //determine and display ordinal indicator
  String orInd = "th"; //default
  if(now.day() % 10 == 1 && now.day()!=11) orInd = "st";
  else if(now.day() % 10 == 2 && now.day()!=12) orInd = "nd";
  else if(now.day() % 10 == 3 && now.day()!=13) orInd = "rd";
  lcd.print(orInd);

  //print temperature
  lcd.print("  ");
  lcd.print(temp);
  lcd.print((char)223); //degree symbol
  lcd.print("C");
  lcd.print(" ");
  
  //display an up arrow if current temperature is higher than average, down arrow if lower, and equal sign if equal
  if(temp > avgTemp) {
    lcd.write(byte(1)); //up arrow
  }
  else if (temp < avgTemp) {
    lcd.write(byte(2)); //down arrow
  }
  else {
    lcd.print("=");
  }

  //move to second line
  lcd.setCursor(0, 1);

  lcd.write(byte(2)); //down arrow
  lcd.print(minTemp);
  lcd.print(" ");
  lcd.write(byte(1)); //up arrow
  lcd.print(maxTemp);
  lcd.print(" ");
  lcd.print("=");
  lcd.print(avgTemp);
    
  //print humidity
  lcd.print("  ");
  lcd.print(humid);
  lcd.print("%");
  
  Serial.print("temp: ");
  Serial.println(temp);
  Serial.print("avg temp: ");
  Serial.println(avgTemp);
  Serial.print("humid: ");
  Serial.println(humid);
}


/*
   Sets RGB LED colour based on current temperature. Colour ranges from blues for below zero to warm colours above zero.
 */
void setLedColour() {
  if     (temp < -20) changeColour(225, 225, 255); //very light blue
  else if(temp < -10) changeColour(100, 100, 255); //light blue
  else if(temp <   0) changeColour(0,   0,   255); //dark blue
  else if(temp <  10) changeColour(25,  255, 0  ); //yellow
  else if(temp <  20) changeColour(75,  255, 0  ); //light orange
  else if(temp <  30) changeColour(180, 200, 0  ); //dark orange
  else if(temp >= 30) changeColour(255, 0,   0  )  //red
}


/*
  Changes the colour of the RGB LED.
  @params   r   brightness value of the red led
            g   brightness value of the green led
            b   brightness value of the blue led
 */
void changeColour(int r, int g, int b) {
  analogWrite(RED, r);
  analogWrite(GREEN, g);
  analogWrite(BLUE, b);
}


/*
  Sets the fan based on current temperature, motion detection, and button input.
  
  Fan state conditions (in order of priority):
    1. Off if there has been no motion detected in the last half hour/user has turned off system
    2. On/off toggled by button input, reset every two hours
    3. On if tempurature is 25°C or higher
*/
void setFan() {
  //reset fan set state every 2 hours
  if(millis() - fanSetTime > (120 * 60000)) {
    fanSet = false;
  }
  //check for fan button input
  if(btnPressed(FAN_BTN)){
    fanOn = !fanOn; //flip fan status
    fanSet = true;
    fanSetTime = millis(); //set the last time fan was set to current time
  }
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


/*
  Determines if user is currently active by checking for motion in the past half hour.
*/
void motionDetection() {
  motion = digitalRead(PIR);
  if(motion) {
    Serial.println("motion");
    lastMotion = millis();
    //turn on if already off and not set by user
    if(!powerOn && !powerSet) {
      powerOn = true;
      powerStateChange();
    }
  }
  //turn power off if no motion in the last 30 minutes
  else if(millis() - lastMotion > (30 * 60000)){
    Serial.println("motion stopped");
    powerOn = false;
    powerStateChange();
  }
  else {
    Serial.println("no motion");
  }
}


/*
  Checks for button input with delay for accuracy.
  @param    pin  the pin to check for button input
  @return        boolean value if button has been pressed
*/
bool btnPressed(int pin) {
  if(digitalRead(pin) && (millis() - btnWaitTime) > 500) {
    btnWaitTime = millis();
    Serial.println("button pressed");
    return true;
  }
  return false;
}
