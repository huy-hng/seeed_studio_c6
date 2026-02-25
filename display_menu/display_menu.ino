#include <Arduino.h>
#include <U8g2lib.h>
#include <Wire.h>

U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, /* reset=*/ U8X8_PIN_NONE);

// Pins
// const int SDA = 8;
// const int SCL = 9;
const int BTN_UP = D0;
const int BTN_DOWN = D1;
const int BTN_SELECT = D2;
const int BTN_BACK = D3;
const int LED_PIN = 15;

// Navigation
int menuIndex = 0;
int screenMode = 0; // 0:Menu, 1:LED, 2:Timer, 3:Game, 4:Info
const char* menuItems[] = {"LED Control", "Timer", "Jump Game", "C3 Pinout"};

// Clock
unsigned long lastMin = 0;
int hh = 17, mm = 05;

// LED
int blinkSpeed = 500;
unsigned long lastBlink = 0;
bool ledState = false;

// Timer State
int timerOptions[] = {1, 10, 30, 60};
int timerOptIdx = 0;
long timeLeft = 0; 
bool timerRunning = false;
unsigned long lastTick = 0;

// Game
int playerY = 48, jumpState = 0, obsX = 128, score = 0;

void setup() {
	Wire.begin(SDA, SCL);
	u8g2.begin();
	u8g2.setBusClock(2000000);
	// u8g2.setBusClock(500000);
	pinMode(BTN_UP, INPUT_PULLUP); pinMode(BTN_DOWN, INPUT_PULLUP);
	pinMode(BTN_SELECT, INPUT_PULLUP); pinMode(BTN_BACK, INPUT_PULLUP);
	pinMode(LED_PIN, OUTPUT);
}

void drawClock() {
	char buf[6];
	sprintf(buf, "%02d:%02d", hh, mm);
	u8g2.setFont(u8g2_font_6x10_tf);
	u8g2.drawStr(95, 63, buf); 
}

void runLED() {
	if (millis() - lastBlink >= blinkSpeed) { lastBlink = millis(); ledState = !ledState; digitalWrite(LED_PIN, ledState); }
	u8g2.drawStr(10, 20, "LED SPEED");
	u8g2.setCursor(10, 40); u8g2.print(blinkSpeed); u8g2.print(" ms");
	if (digitalRead(BTN_UP) == LOW) { blinkSpeed += 50; delay(100); }
	if (digitalRead(BTN_DOWN) == LOW && blinkSpeed > 50) { blinkSpeed -= 50; delay(100); }
}

void runTimer() {
	if (!timerRunning && timeLeft == 0) {
		u8g2.drawStr(10, 20, "Set Time:");
		u8g2.setCursor(10, 40); u8g2.print("> "); u8g2.print(timerOptions[timerOptIdx]); u8g2.print(" min");
		if (digitalRead(BTN_UP) == LOW) { timerOptIdx = (timerOptIdx + 1) % 4; delay(200); }
		if (digitalRead(BTN_SELECT) == LOW) { timeLeft = timerOptions[timerOptIdx] * 60; timerRunning = true; delay(200); }
	} else {
		if (timerRunning && millis() - lastTick >= 1000) { lastTick = millis(); if (timeLeft > 0) timeLeft--; else timerRunning = false; }
		u8g2.setFont(u8g2_font_ncenB14_tr);
		u8g2.setCursor(30, 40); u8g2.print(timeLeft / 60); u8g2.print(":"); u8g2.print(timeLeft % 60);
		u8g2.setFont(u8g2_font_6x10_tf);
		u8g2.drawStr(10, 55, "SEL: Stop | UP: Reset");
		if (digitalRead(BTN_SELECT) == LOW) { timerRunning = !timerRunning; delay(200); }
		if (digitalRead(BTN_UP) == LOW) { timeLeft = 0; timerRunning = false; delay(200); }
	}
}

void runGame() {
	if (jumpState == 0 && digitalRead(BTN_UP) == LOW) jumpState = 1;
	if (jumpState == 1) { playerY -= 4; if (playerY <= 20) jumpState = 2; }
	if (jumpState == 2) { playerY += 4; if (playerY >= 48) { playerY = 48; jumpState = 0; } }
	obsX -= 4; if (obsX < 0) { obsX = 128; score++; }
	if (obsX < 20 && obsX > 5 && playerY > 40) { score = 0; obsX = 128; }
	u8g2.drawBox(10, playerY, 8, 8); u8g2.drawBox(obsX, 48, 6, 8); u8g2.drawHLine(0, 56, 128);
	u8g2.setCursor(0, 10); u8g2.print("Score: "); u8g2.print(score);
}

void runInfo() {
	u8g2.drawStr(0, 15, "C3 Mini Pinout:");
	u8g2.drawStr(0, 30, "I2C: SDA:8 SCL:9");
	u8g2.drawStr(0, 42, "BTNs: 0, 1, 2, 3");
	u8g2.drawStr(0, 54, "LED: GPIO 10");
}


static int start = 0;
static int end = 0;
void loop() {
	u8g2.clearBuffer();

	if (millis() - lastMin >= 60000) { lastMin = millis(); mm++; if (mm > 59) { mm = 0; hh++; } }

	if (screenMode == 0) {
		u8g2.setFont(u8g2_font_6x10_tf);
		for (int i = 0; i < 4; i++) {
			if (i == menuIndex) u8g2.drawButtonUTF8(5, 20 + (i * 11), U8G2_BTN_INV, 85, 1, 1, menuItems[i]);
			else u8g2.drawStr(10, 20 + (i * 11), menuItems[i]);
		}
		if (digitalRead(BTN_UP) == LOW) { menuIndex = (menuIndex - 1 + 4) % 4; delay(150); }
		if (digitalRead(BTN_DOWN) == LOW) { menuIndex = (menuIndex + 1) % 4; delay(150); }
		if (digitalRead(BTN_SELECT) == LOW) { screenMode = menuIndex + 1; delay(200); }
	} else {
		if (screenMode == 1) runLED();
		else if (screenMode == 2) runTimer();
		else if (screenMode == 3) runGame();
		else if (screenMode == 4) runInfo();
		if (digitalRead(BTN_BACK) == LOW) { screenMode = 0; delay(200); }
	}
	drawClock();

	char buf[10];

	sprintf(buf, "%d", end - start);
	u8g2.setFont(u8g2_font_6x10_tf);
	u8g2.drawStr(0, 63, buf);

	start = millis();
	u8g2.sendBuffer();
	end = millis();
}
