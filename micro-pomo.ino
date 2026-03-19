/*
    MicroPomo V2

    I’ve designed an Arduino-based device to help manage my ADHD. 
    It works as a timer with 30-minute work sessions followed by 5-minute breaks. 
    An alarm sounds and an LED lights up at each transition to indicate when it's time to work or rest. 
    The device features a 128x32 LCD screen that displays the elapsed time 
    along with a fun Tamagotchi-style graphic for extra motivation.

    This is version 2 because I can't make it work on a ATTiny85 :)

    The circuit:
    * Sparkfun Arduino Pro Micro
    * 2 x Push Buttons
    * Buzzer
    * LED
    * 100 ohm resistor
    * 2k Resistor
    * SSD1306 128x64 OLED Screen

    Created 20/05/2025
    By Salvador Huerta "Enrohk"
    https://linktr.ee/salvahl

    Mascot graphics by Jarrod Bentley
    https://zxart.ee/eng/authors/j/jarrod-bentley/fix-it-felix-sprites/

    16x Icons by PIIIXL
    https://piiixl.itch.io/1-bit-icons-part-2

*/

//Library
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Fonts/FreeMonoBold9pt7b.h>
//data for icons and mascot
#include "IconData.h"
//SSD1306 Configuration
#define SCREEN_WIDTH    128 // OLED display width, in pixels
#define SCREEN_HEIGHT   64 // OLED display height, in pixels
#define OLED_RESET      -1 // Reset pin # (or -1 if sharing Arduino reset pin)
#define SCREEN_ADDRESS  0x3C ///< See datasheet for Address; 0x3D for 128x64, 0x3C for 128x32
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

//MACHINE CONFIGURATION
#define pinButtonStart  6
#define pinButtonPlus   9
#define pinLED          10
#define pinBuzzer       15

#define MAX_NUMBER_TIMES 4

//clock variables
byte seconds = 0;
byte minutes = 0;
byte times = 0;
byte numberTimes = 1;
enum {STARTED, RUNNING, RESTING, COMPLETED};
unsigned char clockState; 
//little trick for animation
bool animState = false;

void setup() {
  //Serial to debug ?
  Serial.begin(9600);
  //Setup the pins
  pinMode(pinButtonStart,INPUT_PULLUP);
  pinMode(pinButtonPlus,INPUT_PULLUP);
  pinMode(pinLED, OUTPUT);
  pinMode(pinBuzzer, OUTPUT);

  // SSD1306_SWITCHCAPVCC = generate display voltage from 3.3V internally
  if(!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("SSD1306 allocation failed"));
    for(;;); // Don't proceed, loop forever
  }
  //CLOCK STATE
  clockState = STARTED;
  // Clear the buffer
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);        // Draw white text
  //Draw splash
  display.drawBitmap(0, 0, splashEK, 128, 64, 1);
  // Show the display buffer on the screen. You MUST call display() after
  // drawing commands to make them visible on screen!
  display.display();
  //wait 4 seconds for start
  delay(4000);
}

// LOOP
void loop() {

  animState = !animState;
  checkButton();
  manageClock();
  drawScreen();

  delay(1000);
}

// CUSTOM METHODS

void manageClock() {
  //check the correct state
  if (clockState == RUNNING || clockState == RESTING){
    seconds = seconds + 1;
    //TO CHANGE , TO CHANGE TO CHANGE
    if (seconds >= 60){
      seconds = 0;
      minutes = minutes + 1;
    }
    //check if we are running and we get to the 30 minute limit
    //TO CHANGE , TO CHANGE TO CHANGE
    if (minutes >= 30 && clockState == RUNNING){
      minutes = 0;
      times = times + 1;
      clockState = RESTING;
      emitAlarm();
    }
    //also check if we are resting and we got to the 5 minute limit
    if (minutes >= 5 && clockState == RESTING) {
      emitAlarm();
      //check if we reach number of times
      if (times >= numberTimes) {
        minutes = 0;
        clockState = COMPLETED;
        times = 0;
      }
      else {
        minutes = 0;
        clockState = RUNNING;
      }
    }
  }
  
}

void drawScreen() {
  display.clearDisplay();
  display.setTextColor(WHITE);

  //Set a bigger font
  display.setFont(&FreeMonoBold9pt7b);
  //Block Data
  display.drawRect(0, 17, 90, 46, WHITE);
  display.drawFastHLine(0, 40, 90, WHITE);
  display.drawFastVLine(45, 17, 46, WHITE);
  //MINUTES
  display.drawBitmap(2, 19, iconMinutes, ICON_SIZE, ICON_SIZE, 1);
  display.setCursor(21,32);
  display.print(minutes);
  //SECONDS
  display.drawBitmap(48, 19, iconSeconds, ICON_SIZE, ICON_SIZE, 1);
  display.setCursor(66,32);
  display.print(seconds);
  //TIMES
  display.drawBitmap(2, 42, iconTimes, ICON_SIZE, ICON_SIZE, 1);
  display.setCursor(21, 55);
  display.print(times);
  display.drawBitmap(48, 42, iconNum, ICON_SIZE, ICON_SIZE, 1);
  display.setCursor(66, 55);
  display.print(numberTimes);
  //TOP BAR DATA
  display.drawRect(0, 0, 128, 15, WHITE);
  display.fillRect(4, 4, 7, 7, WHITE);
  display.fillRect(117, 4, 7, 7, WHITE);
  //reset font
  display.setFont();
  display.setCursor(16,4);
  //display.print(clockState);
  //draw mascot
  switch (clockState) {
    case STARTED: // Nothing happening, waiting for switchInput
      display.print("EMPIEZA YA !!!");
      if (animState){
        display.drawBitmap(MASCOT_X, MASCOT_Y, mascot_idle_a, MASCOT_SIZE, MASCOT_SIZE, 1);
      }
      else {
        display.drawBitmap(MASCOT_X, MASCOT_Y, mascot_idle_b, MASCOT_SIZE, MASCOT_SIZE, 1);
      }
      break;
    case RUNNING:
      display.print("A TRABAJAR !!");
      if (animState){
        display.drawBitmap(MASCOT_X, MASCOT_Y, mascot_comp_a, MASCOT_SIZE, MASCOT_SIZE, 1);
      }
      else {
        display.drawBitmap(MASCOT_X, MASCOT_Y, mascot_comp_b, MASCOT_SIZE, MASCOT_SIZE, 1);
      }
      break;
    case RESTING:
      display.print("5 MINUTOS !");
      if (animState){
        display.drawBitmap(MASCOT_X, MASCOT_Y, mascot_run_a, MASCOT_SIZE, MASCOT_SIZE, 1);
      }
      else {
        display.drawBitmap(MASCOT_X, MASCOT_Y, mascot_run_b, MASCOT_SIZE, MASCOT_SIZE, 1);
      }
      break;
    case COMPLETED:
      display.print("FELICIDADES!");
      if (animState){
        display.drawBitmap(MASCOT_X, MASCOT_Y, mascot_rest_a, MASCOT_SIZE, MASCOT_SIZE, 1);
      }
      else {
        display.drawBitmap(MASCOT_X, MASCOT_Y, mascot_rest_b, MASCOT_SIZE, MASCOT_SIZE, 1);
      }
      break;
  }
  //finally show all the graphics
  display.display();
}

// CHECK FOR BUTTON INPUT
void checkButton () {
  //check if we push the button and we are in a good state, no pauses
  if (digitalRead(pinButtonStart) == LOW) {
    if (clockState == STARTED){
      clockState = RUNNING;
    }
    if (clockState == COMPLETED) {
      //reset times
      clockState = RUNNING;
    }
  }
  //check the button to add times
  if (digitalRead(pinButtonPlus) == LOW) {
    if (clockState == STARTED){
      numberTimes = numberTimes + 1;
      if (numberTimes > MAX_NUMBER_TIMES){
        numberTimes = 1;
      }
      delay(600);
    }
  }
}


//EMIT ALARM BEEP FROM THE BUZZER PIN
void emitAlarm () {
  tone(pinBuzzer, 784);
  digitalWrite(pinLED, HIGH);
  delay(500);
  tone(pinBuzzer, 392);
  digitalWrite(pinLED, LOW);
  delay(500);
  tone(pinBuzzer, 784);
  digitalWrite(pinLED, HIGH);
  delay(500);
  tone(pinBuzzer, 392);
  digitalWrite(pinLED, LOW);
  delay(500);
  tone(pinBuzzer, 784);
  digitalWrite(pinLED, HIGH);
  delay(500);
  tone(pinBuzzer, 392);
  digitalWrite(pinLED, LOW);
  delay(500);
  tone(pinBuzzer, 784);
  digitalWrite(pinLED, HIGH);
  delay(500);
  tone(pinBuzzer, 392);
  digitalWrite(pinLED, LOW);
  delay(500);
  
  //disable 
  digitalWrite(pinLED, LOW);
  noTone(pinBuzzer);
}
