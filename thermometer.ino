#include <dht.h>
#include <LiquidCrystal.h>

//lcd pins
#define RS A0
#define EN A1
#define D4 5
#define D5 4
#define D6 3
#define D7 2

#define DHT11 7
#define FAN 13

//rgb led pins
#define RED 11
#define GREEN 10
#define BLUE 9

#define POW_BTN
#define FAN_BTN 8

dht DHT;
LiquidCrystal lcd(RS, EN, D4, D5, D6, D7);

int temp, humid, maxTemp, minTemp;
bool fanOn = false, fanSet = false, powerOn = true;
long waitTime = 0;

void setup() {
  DHT.read11(DHT11);
  minTemp = maxTemp = DHT.temperature;
  
  pinMode(FAN, OUTPUT);
  digitalWrite(FAN, LOW);
  
  pinMode(RED, OUTPUT);
  pinMode(GREEN, OUTPUT);
  pinMode(BLUE, OUTPUT);

  //pinMode(POW_BTN, INPUT);
  pinMode(FAN_BTN, INPUT);
  
  lcd.begin(16, 2);
  Serial.begin(9600);
}

void loop() {  
  /*if(digitalRead(POW_BTN)){
    powerOn = !powerOn;
    if(!powerOn) {
      
    }
  }*/
  if(digitalRead(FAN_BTN)){
    Serial.println("fan btn pressed");
    fanOn = !fanOn;
    fanSet = true;
  }
  
  if(powerOn) {
    readTemp();
    displayData();
    setLedColour();
    setFan();
  }
  
  delay(100);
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
}

void displayData() {
  lcd.setCursor(0, 0);
  lcd.print(temp);
  lcd.print((char)223);
  lcd.print("C");
  lcd.print("  ");
  lcd.print(humid);
  lcd.print("%"); 
  lcd.setCursor(0, 1);
  lcd.print("Min ");
  lcd.print(minTemp);
  lcd.print((char)223);
  lcd.print("  Max ");
  lcd.print(maxTemp);
  lcd.print((char)223);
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


void setFan() {
  if((temp > 25 && !fanSet) || (fanOn && fanSet)) {  
    digitalWrite(FAN, HIGH);
  }
  if((temp <= 25 && !fanSet) || (!fanOn && fanSet)) {
    digitalWrite(FAN, LOW);
  }
}
