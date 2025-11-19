#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

const byte motorPins[]  = {11, 10, 6, 5};
const byte buttonPins[] = {9, 8, 7, 2};
const byte N_MOTORS = 4;

const byte PIEZO_PIN     = 4;
const byte SELECT_BUTTON = 13;

const byte MOTOR_POWER = 255;

const unsigned long EASY_TIME   = 6000;
const unsigned long MED_TIME    = 4000;
const unsigned long HARD_TIME   = 2000;

const int GAME_EASY  = 25;
const int GAME_MED   = 20;
const int GAME_HARD  = 15;

enum Difficulty {EASY, MEDIUM, HARD};
Difficulty difficulty = EASY;

unsigned long motorDuration = EASY_TIME;
int gameTime = GAME_EASY;

int  score         = 0;
int  bestScore     = 0;
int  previousScore = 0;
int  remainingTime = 0;

byte activeMotor   = 0;
bool motorRunning  = false;
bool gameOver      = false;

unsigned long lastSecond    = 0;
unsigned long motorStart    = 0;
bool lastButtonState[4]     = {HIGH, HIGH, HIGH, HIGH};
bool lastSelectState        = HIGH;

void setDurations() {
  switch (difficulty) {
    case EASY:   motorDuration = EASY_TIME; gameTime = GAME_EASY; break;
    case MEDIUM: motorDuration = MED_TIME;  gameTime = GAME_MED;  break;
    case HARD:   motorDuration = HARD_TIME; gameTime = GAME_HARD; break;
  }
}

void showDifficultyName() {
  switch (difficulty) {
    case EASY:   lcd.print("Facil");  break;
    case MEDIUM: lcd.print("Medio");  break;
    case HARD:   lcd.print("Dificil");break;
  }
}

void beepOK() {
  tone(PIEZO_PIN, 800, 80);
  delay(100);
  noTone(PIEZO_PIN);
}

void activateMotor(byte idx) {
  analogWrite(motorPins[idx], MOTOR_POWER);
  activeMotor  = idx;
  motorRunning = true;
  motorStart   = millis();
  lcd.setCursor(0, 1);
  lcd.print("Solenoide: ");
  lcd.print(idx + 1);
  lcd.print("  ");
}

void stopMotor(byte idx) {
  analogWrite(motorPins[idx], 0);
  if (idx == activeMotor) motorRunning = false;
}

void nextMotor() {
  byte nxt = (activeMotor + 1) % N_MOTORS;
  activateMotor(nxt);
}

void selectDifficulty() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Selecciona nivel");
  lcd.setCursor(0, 1);
  lcd.print("Btn en D13");

  byte selection = (byte)difficulty;
  unsigned long start = millis();

  while (millis() - start < 5000) {
    bool s = digitalRead(SELECT_BUTTON);
    if (lastSelectState == HIGH && s == LOW) {
      selection = (selection + 1) % 3;
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Dificultad:");
      lcd.setCursor(0, 1);
      difficulty = (Difficulty)selection;
      showDifficultyName();
      beepOK();
      start = millis();
    }
    lastSelectState = s;
  }

  difficulty = (Difficulty)selection;
  setDurations();

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Nivel: ");
  showDifficultyName();
  lcd.setCursor(0, 1);
  lcd.print("Guardado...");
  delay(1500);

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Anterior:");
  lcd.print(previousScore);
  lcd.setCursor(0, 1);
  lcd.print("Maximo:");
  lcd.print(bestScore);
  delay(2000);
}

void startGame() {
  score         = 0;
  remainingTime = gameTime;
  gameOver      = false;
  lastSecond    = millis();

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Tiempo:");
  lcd.print(remainingTime);
  lcd.print("s P:0");

  activateMotor(0);
}

void endGame() {
  gameOver      = true;
  previousScore = score;
  if (score > bestScore) bestScore = score;

  for (byte i = 0; i < N_MOTORS; i++) analogWrite(motorPins[i], 0);

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Fin del juego");
  lcd.setCursor(0, 1);
  lcd.print("Puntaje: ");
  lcd.print(score);

  delay(3000);

  difficulty = (Difficulty)((difficulty + 1) % 3);
  setDurations();
  selectDifficulty();
  startGame();
}

void setup() {
  lcd.init();
  lcd.backlight();

  for (byte i = 0; i < N_MOTORS; i++) {
    pinMode(motorPins[i], OUTPUT);
    analogWrite(motorPins[i], 0);
    pinMode(buttonPins[i], INPUT_PULLUP);
    lastButtonState[i] = digitalRead(buttonPins[i]);
  }

  pinMode(PIEZO_PIN, OUTPUT);
  pinMode(SELECT_BUTTON, INPUT_PULLUP);

  setDurations();
  selectDifficulty();
  startGame();
}

void loop() {
  if (gameOver) return;

  unsigned long now = millis();

  if (now - lastSecond >= 1000) {
    lastSecond = now;
    remainingTime--;

    lcd.setCursor(0, 0);
    lcd.print("Tiempo:");
    if (remainingTime < 10) lcd.print(" ");
    lcd.print(remainingTime);
    lcd.print("s P:");
    lcd.print(score);
    lcd.print(" ");

    if (remainingTime <= 0) {
      endGame();
      return;
    }
  }

  if (motorRunning && (now - motorStart >= motorDuration)) {
    stopMotor(activeMotor);
    nextMotor();
  }

  for (byte i = 0; i < N_MOTORS; i++) {
    bool state = digitalRead(buttonPins[i]);
    if (lastButtonState[i] == HIGH && state == LOW) {
      if (i == activeMotor && motorRunning) {
        score++;
        beepOK();
        stopMotor(i);
        nextMotor();
      }
    }
    lastButtonState[i] = state;
  }
}
