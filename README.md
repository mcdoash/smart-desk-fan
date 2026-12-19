  # Smart Desk Fan, Clock, and Thermometer

  Displays the current date, temperature, and humidity on a 16x2 LCD.
  Displays time on a 4 digit 7-segment display.
  Keeps track of the day's average temperature and lowest/highest temperature.
  Controls a fan based on current temperature, motion detection, and button input.
  Display and fan power set on/off based on button input and motion detection.

  ## The Circuit
  ![Circuit diagram](layout.png)
  - 16x2 LCD connected to a 74HC595 shift register to pins 11(MOSI), 13(SCK), 10(latch) with a potentiometer controlling contrast and the backlight power controlled by a transitor on pin 2
  - TM1637 4 digit 7-segment display module connected to A0 and A1
  - DS3231 real time clock connected to A5(SCL) and A4(SDA)
  - DHT11 temperature and huminity sensor connected to pin 7
  - 5v fan connected to a transistor on pin A2
  - RGB LED connected to pins 6, 5, and 3
  - HC-SR501 motion detector connected to pin 9
  - SPST switch connected to pin 4