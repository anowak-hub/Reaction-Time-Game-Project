// Libraries
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Initialize LCD
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Game settings
const int TOTAL_ROUNDS = 3;
const unsigned long FALSE_START_PENALTY = 50;  // ms
const unsigned long NO_PRESS_TIME = 3000;       // ms (also the reaction window)

// Ready state
int lastP1 = LOW;
int lastP2 = LOW;
bool p1Ready = false;
bool p2Ready = false;

void setup() {
  Serial.begin(9600);
  pinMode(2, INPUT);   // Player 1
  pinMode(3, INPUT);   // Player 2
  pinMode(9, OUTPUT);  // LED
  pinMode(7, OUTPUT);  // Active buzzer

  lcd.init();
  lcd.backlight();
  randomSeed(analogRead(0));

  showReadyScreen();
}

void loop() {
  int player1 = digitalRead(2);
  int player2 = digitalRead(3);

  // Ready up
  if (player1 == HIGH && lastP1 == LOW) p1Ready = true;
  if (player2 == HIGH && lastP2 == LOW) p2Ready = true;

  if ((p1Ready || p2Ready) && !(p1Ready && p2Ready)) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print(p1Ready ? "P1 Ready" : "P1 Waiting");
    lcd.setCursor(0, 1);
    lcd.print(p2Ready ? "P2 Ready" : "P2 Waiting");
  }

  // Both ready: play the full game, then reset
  if (p1Ready && p2Ready) {
    playGame();
    p1Ready = false;
    p2Ready = false;
    showReadyScreen();
  }

  lastP1 = player1;
  lastP2 = player2;
  delay(20);
}

void printCentered(const char* text, int row) {
  int col = (16 - strlen(text)) / 2;
  if (col < 0) col = 0;
  lcd.setCursor(col, row);
  lcd.print(text);
}

void showReadyScreen() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Both Players");
  lcd.setCursor(0, 1);
  lcd.print("Press to Start");
}

// Plays all rounds and announces the winner
void playGame() {
  unsigned long total1 = 0, total2 = 0;

  // Intro countdown
  lcd.clear();
  lcd.setCursor(1, 0);
  lcd.print("The Game Will");
  lcd.setCursor(4, 1);
  lcd.print("Begin In");
  delay(2000);

  for (int i = 5; i > 0; i--) {
    lcd.clear();
    lcd.setCursor(7, 0);
    lcd.print(i);
    delay(1000);
  }

  for (int round = 1; round <= TOTAL_ROUNDS; round++) {
    // Round title
    lcd.clear();
    lcd.setCursor(4, 0);
    lcd.print("Round ");
    lcd.print(round);
    delay(2000);

    unsigned long s1, s2;
    playRound(s1, s2);
    total1 += s1;
    total2 += s2;
  }

  showFinalResults(total1, total2);
}

// Plays one round and returns each player's score for that round
void playRound(unsigned long &score1, unsigned long &score2) {
  // Wait for both buttons to be released
  while (digitalRead(2) == HIGH || digitalRead(3) == HIGH) {}

  lcd.clear();
  lcd.setCursor(2, 0);
  lcd.print("Watch/Listen");
  lcd.setCursor(4, 1);
  lcd.print("Carefully");

  // Random wait, watching for false starts
  bool fs1 = false, fs2 = false;
  unsigned long waitTime = random(3000, 10000);
  unsigned long waitStart = millis();

  while (millis() - waitStart < waitTime) {
    if (digitalRead(2) == HIGH) fs1 = true;
    if (digitalRead(3) == HIGH) fs2 = true;
  }

  // Signal: LED or buzzer
  if (random(2) == 0) digitalWrite(9, HIGH);
  else digitalWrite(7, HIGH);

  unsigned long start = millis();
  unsigned long t1 = 0, t2 = 0;

  // Only players without a false start can score
  while (((t1 == 0 && !fs1) || (t2 == 0 && !fs2)) && millis() - start < NO_PRESS_TIME) {
    if (!fs1 && t1 == 0 && digitalRead(2) == HIGH) t1 = millis() - start;
    if (!fs2 && t2 == 0 && digitalRead(3) == HIGH) t2 = millis() - start;
  }

  digitalWrite(9, LOW);
  digitalWrite(7, LOW);

  // No press counts as the max time
  if (!fs1 && t1 == 0) t1 = NO_PRESS_TIME;
  if (!fs2 && t2 == 0) t2 = NO_PRESS_TIME;

  // Scoring
  if (fs1 && fs2) {
    score1 = 0;
    score2 = 0;
  } else if (fs1) {
    score1 = t2 + FALSE_START_PENALTY;
    score2 = t2;
  } else if (fs2) {
    score2 = t1 + FALSE_START_PENALTY;
    score1 = t1;
  } else {
    score1 = t1;
    score2 = t2;
  }

  // Show round results
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("P1: ");
  lcd.print(score1);
  lcd.print("ms");
  if (fs1) lcd.print(" FS");

  lcd.setCursor(0, 1);
  lcd.print("P2: ");
  lcd.print(score2);
  lcd.print("ms");
  if (fs2) lcd.print(" FS");

  delay(4000);
}

void showFinalResults(unsigned long total1, unsigned long total2) {
  // Totals
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("P1 Total: ");
  lcd.print(total1);
  lcd.setCursor(0, 1);
  lcd.print("P2 Total: ");
  lcd.print(total2);
  delay(4000);

  // Winner or tie
  lcd.clear();
  if (total1 < total2) {
    printCentered("Player 1", 0);
    printCentered("Wins!", 1);
  } else if (total2 < total1) {
    printCentered("Player 2", 0);
    printCentered("Wins!", 1);
  } else {
    printCentered("It's a Tie!", 0);
    lcd.setCursor(0, 1);
    lcd.print("Both: ");
    lcd.print(total1);
    lcd.print("ms");
  }
  delay(6000);
}