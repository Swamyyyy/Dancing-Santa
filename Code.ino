
// ==================================================
// Project: Dancing Santa - Magic Christmas Chimney
// Board: Arduino Nano (ATmega328P)
// Developed for: Kitolit
// ==================================================

#include <Servo.h>
#include <MD_Parola.h>
#include <MD_MAX72xx.h>
#include <SPI.h>

// ---------- ULTRASONIC SENSOR ----------
#define TRIG_PIN 9
#define ECHO_PIN 10

#define DETECT_DISTANCE 15
#define RESET_DISTANCE 20

bool armed = true;

// ---------- SERVO MOTOR ----------
#define SERVO_PIN 4

#define LEFT_ANGLE 60
#define RIGHT_ANGLE 120
#define CENTER_ANGLE 90

Servo santaServo;

bool dancing = false;

int servoPosition = CENTER_ANGLE;
int servoDirection = 1;

unsigned long lastServoUpdate = 0;

const int servoInterval = 40;
const int servoStep = 3;

// ---------- RGB LED (COMMON ANODE) ----------
#define RED_PIN 5
#define GREEN_PIN 6
#define BLUE_PIN 3

int redValue = 0;
int greenValue = 0;
int blueValue = 0;

int targetRed = 0;
int targetGreen = 0;
int targetBlue = 0;

bool colourActive = false;

unsigned long lastColourChange = 0;
unsigned long lastFadeUpdate = 0;

// ---------- PASSIVE BUZZER ----------
#define BUZZER 8

#define C4 262
#define D4 294
#define E4 330
#define F4 349
#define G4 392

// Jingle Bells melody
int melody[] = {
  E4,E4,E4, E4,E4,E4,
  E4,G4,C4,D4,E4,

  F4,F4,F4,F4,F4,
  E4,E4,E4,E4,
  D4,D4,E4,D4,G4,

  E4,E4,E4, E4,E4,E4,
  E4,G4,C4,D4,E4,

  F4,F4,F4,F4,F4,
  E4,E4,E4,E4,
  G4,G4,F4,D4,C4
};

int duration[] = {
  250,250,500, 250,250,500,
  250,250,375,125,1000,

  250,250,375,125,250,
  250,250,125,125,
  250,250,250,500,500,

  250,250,500, 250,250,500,
  250,250,375,125,1000,

  250,250,375,125,250,
  250,250,125,125,
  250,250,250,250,1000
};

const int totalNotes =
  sizeof(melody) / sizeof(melody[0]);

// ---------- MAX7219 DOT MATRIX ----------
#define HARDWARE_TYPE MD_MAX72XX::FC16_HW
#define MAX_DEVICES 4

#define DATA_PIN 11
#define CLK_PIN 13
#define CS_PIN 7

MD_Parola display(
  HARDWARE_TYPE,
  DATA_PIN,
  CLK_PIN,
  CS_PIN,
  MAX_DEVICES
);

// ==================================================
// ULTRASONIC DISTANCE MEASUREMENT
// ==================================================

float getDistance()
{
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG_PIN, LOW);

  unsigned long time =
    pulseIn(ECHO_PIN, HIGH, 25000UL);

  if (time == 0)
    return 999;

  return time * 0.0343 / 2.0;
}

// ==================================================
// DOT MATRIX DISPLAY
// ==================================================

void showMessage(const char* message)
{
  display.displayClear();

  display.displayScroll(
    message,
    PA_CENTER,
    PA_SCROLL_LEFT,
    60
  );

  display.displayReset();
}

void updateDisplay()
{
  if (display.displayAnimate())
  {
    display.displayReset();
  }
}

// ==================================================
// START SANTA DANCE
// ==================================================

void startDance()
{
  dancing = true;

  servoPosition = CENTER_ANGLE;
  servoDirection = 1;

  lastServoUpdate = millis();
}

// ==================================================
// CONTINUOUS LEFT AND RIGHT SERVO MOVEMENT
// ==================================================

void updateServo()
{
  if (!dancing)
    return;

  unsigned long now = millis();

  if (now - lastServoUpdate >= servoInterval)
  {
    lastServoUpdate = now;

    servoPosition += servoDirection * servoStep;

    if (servoPosition >= RIGHT_ANGLE)
    {
      servoPosition = RIGHT_ANGLE;
      servoDirection = -1;
    }
    else if (servoPosition <= LEFT_ANGLE)
    {
      servoPosition = LEFT_ANGLE;
      servoDirection = 1;
    }

    santaServo.write(servoPosition);
  }
}

// ==================================================
// SMOOTH RANDOM RGB COLOUR TRANSITIONS
// ==================================================

void updateColours()
{
  unsigned long now = millis();

  if (colourActive)
  {
    if (now - lastColourChange >= 300)
    {
      lastColourChange = now;

      targetRed = random(0, 256);
      targetGreen = random(0, 256);
      targetBlue = random(0, 256);

      // Prevent very dark colours
      if (targetRed + targetGreen +
          targetBlue < 180)
      {
        targetRed = 255;
      }
    }
  }
  else
  {
    targetRed = 0;
    targetGreen = 0;
    targetBlue = 0;
  }

  if (now - lastFadeUpdate >= 3)
  {
    lastFadeUpdate = now;

    if (redValue < targetRed)
      redValue++;
    else if (redValue > targetRed)
      redValue--;

    if (greenValue < targetGreen)
      greenValue++;
    else if (greenValue > targetGreen)
      greenValue--;

    if (blueValue < targetBlue)
      blueValue++;
    else if (blueValue > targetBlue)
      blueValue--;
  }
}

// ==================================================
// SOFTWARE PWM FOR COMMON ANODE RGB LED
// Avoids hardware timer conflicts with Servo and tone
// ==================================================

void updateRGB()
{
  uint8_t phase = (micros() % 2048UL) / 8;

  digitalWrite(
    RED_PIN,
    !(redValue == 255 || phase < redValue)
  );

  digitalWrite(
    GREEN_PIN,
    !(greenValue == 255 || phase < greenValue)
  );

  digitalWrite(
    BLUE_PIN,
    !(blueValue == 255 || phase < blueValue)
  );
}

// ==================================================
// SMART DELAY
// Keeps servo, RGB and display running during music
// ==================================================

void smartDelay(unsigned long waitTime)
{
  unsigned long startTime = millis();

  while (millis() - startTime < waitTime)
  {
    updateServo();
    updateColours();
    updateRGB();
    updateDisplay();
  }
}

// ==================================================
// PLAY JINGLE BELLS
// ==================================================

void playJingleBells()
{
  for (int i = 0; i < totalNotes; i++)
  {
    int noteTime = duration[i];
    int soundTime = noteTime * 85L / 100;

    tone(BUZZER, melody[i]);

    smartDelay(soundTime);

    noTone(BUZZER);

    smartDelay(noteTime - soundTime);
  }
}

// ==================================================
// RETURN SANTA TO CENTRE POSITION
// ==================================================

void returnToCentre()
{
  dancing = false;

  while (servoPosition != CENTER_ANGLE)
  {
    if (servoPosition < CENTER_ANGLE)
      servoPosition++;
    else
      servoPosition--;

    santaServo.write(servoPosition);

    smartDelay(15);
  }
}

// ==================================================
// CHRISTMAS CELEBRATION
// ==================================================

void christmasCelebration()
{
  // Activate festive RGB lighting
  colourActive = true;

  targetRed = 255;
  targetGreen = 0;
  targetBlue = 100;

  lastColourChange = millis();

  // Display Christmas greeting
  showMessage("MERRY CHRISTMAS");

  // Start dancing
  startDance();

  // Santa dances throughout the entire song
  playJingleBells();

  // Return Santa to centre after the music ends
  returnToCentre();

  showMessage("HO HO HO!");

  smartDelay(1500);

  showMessage("BYE BYE!");

  // Gradually turn off RGB lighting
  colourActive = false;

  smartDelay(2000);

  // Return to standby
  showMessage("HO HO HO");
}

// ==================================================
// SETUP
// ==================================================

void setup()
{
  Serial.begin(9600);

  // Ultrasonic sensor
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  digitalWrite(TRIG_PIN, LOW);

  // Passive buzzer
  pinMode(BUZZER, OUTPUT);

  // RGB LED
  pinMode(RED_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT);

  // Common anode RGB initially OFF
  digitalWrite(RED_PIN, HIGH);
  digitalWrite(GREEN_PIN, HIGH);
  digitalWrite(BLUE_PIN, HIGH);

  randomSeed(analogRead(A0));

  // Initialize servo
  santaServo.attach(SERVO_PIN);
  santaServo.write(CENTER_ANGLE);

  // Initialize dot matrix display
  display.begin();
  display.setIntensity(3);
  display.displayClear();

  showMessage("HO HO HO");
}

// ==================================================
// MAIN LOOP
// ==================================================

void loop()
{
  updateServo();
  updateDisplay();
  updateColours();
  updateRGB();

  static unsigned long lastDetection = 0;

  if (millis() - lastDetection >= 100)
  {
    lastDetection = millis();

    float distance = getDistance();

    Serial.print("Distance: ");
    Serial.println(distance);

    // Activate when a hand is detected
    if (armed &&
        distance >= 2 &&
        distance <= DETECT_DISTANCE)
    {
      armed = false;

      christmasCelebration();
    }

    // Rearm when the hand is removed
    else if (distance > RESET_DISTANCE)
    {
      armed = true;
    }
  }
}
