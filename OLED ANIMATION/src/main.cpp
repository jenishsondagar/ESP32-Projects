
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// OLED settings
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDR 0x3C

// DOIT V1 default I2C pins
#define OLED_SDA 21
#define OLED_SCL 22

// Onboard BOOT button
#define BOOT_BUTTON 0

Adafruit_SSD1306 display(
  SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1
);

// Game settings
const int groundY = 54;
const int dinoX = 12;
const int dinoW = 16;
const int dinoH = 16;

float dinoY = groundY - dinoH;
float velocityY = 0;

const float jumpPower = -6.8;
const float gravity = 0.55;

int cactusX = 128;
int cactusW = 7;
int cactusH = 15;

unsigned long score = 0;
unsigned long lastFrame = 0;

bool gameOver = false;
bool started = false;
bool lastButtonState = HIGH;

// Draw pixel dinosaur
void drawDino(int x, int y) {
  // Head
  display.fillRect(x + 6, y, 9, 7, SSD1306_WHITE);

  // Nose
  display.fillRect(x + 12, y + 5, 5, 4, SSD1306_WHITE);

  // Eye
  display.drawPixel(x + 12, y + 2, SSD1306_BLACK);

  // Body
  display.fillRect(x + 3, y + 7, 10, 6, SSD1306_WHITE);

  // Tail
  display.fillRect(x, y + 9, 4, 3, SSD1306_WHITE);

  // Legs
  if ((millis() / 100) % 2 == 0) {
    display.fillRect(x + 5, y + 12, 3, 4, SSD1306_WHITE);
    display.fillRect(x + 11, y + 12, 3, 2, SSD1306_WHITE);
  } else {
    display.fillRect(x + 5, y + 12, 3, 2, SSD1306_WHITE);
    display.fillRect(x + 11, y + 12, 3, 4, SSD1306_WHITE);
  }
}

// Draw cactus obstacle
void drawCactus(int x) {
  display.fillRect(x + 2, groundY - cactusH, 3, cactusH,
                   SSD1306_WHITE);

  display.fillRect(x, groundY - 10, 3, 5, SSD1306_WHITE);
  display.fillRect(x + 4, groundY - 7, 3, 4, SSD1306_WHITE);
}

// Reset game
void resetGame() {
  dinoY = groundY - dinoH;
  velocityY = 0;

  cactusX = SCREEN_WIDTH + 5;
  score = 0;

  gameOver = false;
  started = true;
}

// Show start screen
void showStartScreen() {
  display.clearDisplay();

  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(18, 8);
  display.println("DINO RUN");

  drawDino(20, 32);

  display.setTextSize(1);
  display.setCursor(42, 37);
  display.println("BOOT = JUMP");

  display.display();
}

// Main setup
void setup() {
  Serial.begin(115200);

  pinMode(BOOT_BUTTON, INPUT_PULLUP);

  Wire.begin(OLED_SDA, OLED_SCL);

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("OLED not found!");
    while (true) delay(100);
  }

  display.clearDisplay();
  display.display();

  showStartScreen();
}

// Main loop
void loop() {
  bool buttonState = digitalRead(BOOT_BUTTON);

  // Detect a fresh button press
  bool pressed = (lastButtonState == HIGH &&
                  buttonState == LOW);

  lastButtonState = buttonState;

  if (pressed) {
    if (!started || gameOver) {
      resetGame();
    } else if (dinoY >= groundY - dinoH - 0.5) {
      // Jump only when on the ground
      velocityY = jumpPower;
    }
  }

  if (!started) return;

  if (millis() - lastFrame < 25) return;
  lastFrame = millis();

  if (gameOver) {
    display.clearDisplay();

    display.setTextSize(2);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(12, 8);
    display.println("GAME OVER");

    display.setTextSize(1);
    display.setCursor(24, 34);
    display.print("Score: ");
    display.println(score);

    display.setCursor(8, 48);
    display.println("BOOT = RESTART");

    display.display();
    return;
  }

  // Dinosaur physics
  dinoY += velocityY;
  velocityY += gravity;

  if (dinoY > groundY - dinoH) {
    dinoY = groundY - dinoH;
    velocityY = 0;
  }

  // Move cactus
  cactusX -= 3;

  if (cactusX < -cactusW) {
    cactusX = SCREEN_WIDTH + random(15, 55);
    score++;
  }

  // Collision detection
  int dinoTop = (int)dinoY;

  bool hitX = (dinoX + dinoW - 3 > cactusX &&
               dinoX + 3 < cactusX + cactusW);

  bool hitY = (dinoTop + dinoH > groundY - cactusH);

  if (hitX && hitY) {
    gameOver = true;
  }

  // Draw game
  display.clearDisplay();

  // Ground
  display.drawLine(0, groundY, 127, groundY,
                   SSD1306_WHITE);

  // Moving ground marks
  int offset = (millis() / 50) % 20;
  for (int i = 0; i < 7; i++) {
    int x = i * 20 - offset;
    if (x >= 0) {
      display.drawPixel(x, groundY + 4, SSD1306_WHITE);
    }
  }

  drawDino(dinoX, dinoTop);
  drawCactus(cactusX);

  // Score
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(82, 2);
  display.print("S:");
  display.print(score);

  display.display();
}