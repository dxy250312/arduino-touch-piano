#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <SPI.h>
#include <XPT2046_Touchscreen.h>

// TFT屏幕引脚定义
#define TFT_CS 10
#define TFT_RST -1
#define TFT_DC 7
#define TFT_BL 9

Adafruit_ST7789 tft = Adafruit_ST7789(TFT_CS, TFT_DC, TFT_RST);

// 触摸屏引脚
#define CS_PIN 4
#define TIRQ_PIN 3
XPT2046_Touchscreen ts(CS_PIN, TIRQ_PIN);

// 蜂鸣器引脚定义
#define BUZZER_PIN A0

// 屏幕尺寸
const int screenWidth = 240;
const int screenHeight = 320;

// 颜色定义
#define ST77XX_DARKGRAY 0x4208

// 音符频率定义 (Hz)
#define NOTE_C4  262
#define NOTE_D4  294
#define NOTE_E4  330
#define NOTE_F4  349
#define NOTE_G4  392
#define NOTE_A4  440
#define NOTE_B4  494
#define NOTE_C5  523

// 钢琴键定义
struct Key {
  int x, y, width, height;
  int note;
  uint16_t color;
  String label;
  String solfege;
};

// 使用唱名do re mi fa so la ti do
Key keys[8] = {
  {0, 150, 30, 140, NOTE_C4, ST77XX_WHITE, "C", "Do"},    // C4
  {30, 150, 30, 140, NOTE_D4, ST77XX_WHITE, "D", "Re"},   // D4
  {60, 150, 30, 140, NOTE_E4, ST77XX_WHITE, "E", "Mi"},   // E4
  {90, 150, 30, 140, NOTE_F4, ST77XX_WHITE, "F", "Fa"},   // F4
  {120, 150, 30, 140, NOTE_G4, ST77XX_WHITE, "G", "So"},  // G4
  {150, 150, 30, 140, NOTE_A4, ST77XX_WHITE, "A", "La"},  // A4
  {180, 150, 30, 140, NOTE_B4, ST77XX_WHITE, "B", "Ti"},  // B4
  {210, 150, 30, 140, NOTE_C5, ST77XX_WHITE, "C", "Do"}   // C5
};

// 旋律记录
int melody[50];
int melodyIndex = 0;
bool isRecording = false;
bool lastTouchState = false;
bool isPlayingNote = false;

// 触摸校准参数
int rawMinX = 440, rawMaxX = 3594;
int rawMinY = 363, rawMaxY = 3720;

void setup() {
  Serial.begin(115200);
  Serial.println("Adafruit ST7789 Touch Piano with Sound");

  // 初始化背光
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);

  // 初始化蜂鸣器
  pinMode(BUZZER_PIN, OUTPUT);

  // 初始化TFT屏幕
  tft.init(240, 320);
  tft.setRotation(2);
  tft.fillScreen(ST77XX_BLACK);

  // 初始化触摸屏
  ts.begin();
  ts.setRotation(2);

  // 绘制界面
  drawInterface();

  // 播放启动音
  playStartupSound();

  Serial.println("Touch Piano Ready! Touch the keys to play.");
}

void loop() {
  // 检测触摸
  if (ts.tirqTouched()) {
    if (ts.touched()) {
      TS_Point p = ts.getPoint();

      // 坐标映射
      int touchX = map(p.x, rawMinX, rawMaxX, screenWidth, 0);
      int touchY = map(p.y, rawMinY, rawMaxY, 0, screenHeight);

      // 确保坐标在屏幕范围内
      touchX = constrain(touchX, 0, screenWidth - 1);
      touchY = constrain(touchY, 0, screenHeight - 1);

      // 只在触摸开始时处理
      if (!lastTouchState) {
        processTouch(touchX, touchY);
        lastTouchState = true;
      }
      delay(100);
    }
  } else {
    if (lastTouchState) {
      delay(50);
    }
    lastTouchState = false;
  }
}

void processTouch(int x, int y) {
  // 检查功能按钮（顶部区域：y < 60）
  if (y < 60) {
    if (x >= 10 && x <= 70) {
      toggleRecording();
      return;
    } else if (x >= 90 && x <= 150) {
      playMelody();
      return;
    } else if (x >= 170 && x <= 230) {
      clearMelody();
      return;
    }
    return;
  }

  // 检查钢琴键区域 (y >= 150)
  if (y >= 150 && y <= 290) {
    // 计算是哪个键
    int keyIndex = -1;

    // 根据X坐标确定按了哪个键
    if (x >= 0 && x < 30) keyIndex = 0;    // C/Do
    else if (x >= 30 && x < 60) keyIndex = 1;  // D/Re
    else if (x >= 60 && x < 90) keyIndex = 2;  // E/Mi
    else if (x >= 90 && x < 120) keyIndex = 3;  // F/Fa
    else if (x >= 120 && x < 150) keyIndex = 4; // G/So
    else if (x >= 150 && x < 180) keyIndex = 5; // A/La
    else if (x >= 180 && x < 210) keyIndex = 6; // B/Ti
    else if (x >= 210 && x < 240) keyIndex = 7; // C/Do

    if (keyIndex != -1) {
      playKey(keyIndex);
      return;
    }
  }
}

void playKey(int keyIndex) {
  if (keyIndex < 0 || keyIndex >= 8) return;

  // 停止当前播放的音符（如果有）
  if (isPlayingNote) {
    noTone(BUZZER_PIN);
  }

  // 高亮按键
  tft.fillRect(keys[keyIndex].x, keys[keyIndex].y,
               keys[keyIndex].width, keys[keyIndex].height, ST77XX_YELLOW);

  // 显示音符唱名
  tft.setCursor(keys[keyIndex].x + 5, keys[keyIndex].y + 40);
  tft.setTextColor(ST77XX_BLACK);
  tft.setTextSize(1);
  tft.print(keys[keyIndex].solfege);

  // 显示音符标签
  tft.setCursor(keys[keyIndex].x + 10, keys[keyIndex].y + 60);
  tft.setTextColor(ST77XX_BLACK);
  tft.setTextSize(2);
  tft.print(keys[keyIndex].label);

  // 播放音调
  tone(BUZZER_PIN, keys[keyIndex].note, 300);
  isPlayingNote = true;

  Serial.print("Playing: ");
  Serial.print(keys[keyIndex].label);
  Serial.print(" (");
  Serial.print(keys[keyIndex].note);
  Serial.println(" Hz)");

  // 记录旋律（如果正在录制）
  if (isRecording && melodyIndex < 50) {
    melody[melodyIndex++] = keyIndex;
    updateRecordIndicator();
    Serial.print("Recorded note ");
    Serial.print(melodyIndex);
    Serial.print(": ");
    Serial.println(keys[keyIndex].label);
  }

  delay(300);

  // 停止音调
  noTone(BUZZER_PIN);
  isPlayingNote = false;

  // 恢复按键颜色
  tft.fillRect(keys[keyIndex].x, keys[keyIndex].y,
               keys[keyIndex].width, keys[keyIndex].height, keys[keyIndex].color);

  // 重新显示音符唱名
  tft.setCursor(keys[keyIndex].x + 5, keys[keyIndex].y + 40);
  tft.setTextColor(ST77XX_BLACK);
  tft.setTextSize(1);
  tft.print(keys[keyIndex].solfege);

  // 重新显示音符标签
  tft.setCursor(keys[keyIndex].x + 10, keys[keyIndex].y + 60);
  tft.setTextColor(ST77XX_BLACK);
  tft.setTextSize(2);
  tft.print(keys[keyIndex].label);

  // 重新显示频率
  tft.setCursor(keys[keyIndex].x + 5, keys[keyIndex].y + 90);
  tft.setTextColor(ST77XX_DARKGRAY);
  tft.setTextSize(1);
  tft.print(keys[keyIndex].note);
  tft.print("Hz");

  // 画边框
  tft.drawRect(keys[keyIndex].x, keys[keyIndex].y,
               keys[keyIndex].width, keys[keyIndex].height, ST77XX_BLACK);
}

void toggleRecording() {
  isRecording = !isRecording;
  tft.fillRect(10, 40, 60, 30, isRecording ? ST77XX_RED : ST77XX_BLUE);
  tft.setCursor(15, 45);
  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(1);
  tft.print(isRecording ? "STOP" : "REC");

  if (isRecording) {
    melodyIndex = 0;
    Serial.println("=== Recording started ===");

    // 显示录制状态
    tft.fillRect(0, 80, screenWidth, 30, ST77XX_BLACK);
    tft.setCursor(70, 85);
    tft.setTextColor(ST77XX_RED);
    tft.setTextSize(1);
    tft.print("RECORDING...");
  } else {
    Serial.println("=== Recording stopped ===");
    Serial.print("Recorded ");
    Serial.print(melodyIndex);
    Serial.println(" notes");

    // 显示录制完成
    tft.fillRect(0, 80, screenWidth, 30, ST77XX_BLACK);
    tft.setCursor(60, 85);
    tft.setTextColor(ST77XX_GREEN);
    tft.setTextSize(1);
    tft.print("Recording saved!");
    delay(1500);
    drawInterface();
  }
}

void playMelody() {
  if (melodyIndex == 0) {
    Serial.println("No melody to play");

    // 显示提示信息
    tft.fillRect(0, 80, screenWidth, 30, ST77XX_BLACK);
    tft.setCursor(50, 85);
    tft.setTextColor(ST77XX_RED);
    tft.setTextSize(1);
    tft.print("No melody recorded!");
    delay(1500);
    drawInterface();
    return;
  }

  Serial.println("=== Playing melody ===");
  tft.fillRect(90, 40, 60, 30, ST77XX_GREEN);
  tft.setCursor(95, 45);
  tft.setTextColor(ST77XX_WHITE);
  tft.print("PLAYING");

  // 显示播放状态
  tft.fillRect(0, 80, screenWidth, 30, ST77XX_BLACK);
  tft.setCursor(80, 85);
  tft.setTextColor(ST77XX_CYAN);
  tft.setTextSize(1);
  tft.print("Playing melody...");

  for (int i = 0; i < melodyIndex; i++) {
    Serial.print("Playing note ");
    Serial.print(i+1);
    Serial.print("/");
    Serial.print(melodyIndex);
    Serial.print(": ");
    Serial.println(keys[melody[i]].label);

    // 播放旋律中的音符（不显示高亮效果，只播放声音）
    playMelodyNote(melody[i]);
    delay(200); // 音符之间的间隔
  }

  tft.fillRect(90, 40, 60, 30, ST77XX_GREEN);
  tft.setCursor(95, 45);
  tft.print("PLAY");

  // 显示播放完成
  tft.fillRect(0, 80, screenWidth, 30, ST77XX_BLACK);
  tft.setCursor(85, 85);
  tft.setTextColor(ST77XX_GREEN);
  tft.setTextSize(1);
  tft.print("Play finished!");
  delay(1500);
  drawInterface();

  Serial.println("=== Melody playback finished ===");
}

// 专门用于播放旋律的音符（不显示高亮效果）
void playMelodyNote(int keyIndex) {
  if (keyIndex < 0 || keyIndex >= 8) return;

  // 停止当前播放的音符
  if (isPlayingNote) {
    noTone(BUZZER_PIN);
  }

  // 播放音调
  tone(BUZZER_PIN, keys[keyIndex].note, 300);
  isPlayingNote = true;

  delay(300);

  // 停止音调
  noTone(BUZZER_PIN);
  isPlayingNote = false;
}

void clearMelody() {
  melodyIndex = 0;
  Serial.println("Melody cleared");

  // 显示清除提示
  tft.fillRect(0, 80, screenWidth, 30, ST77XX_BLACK);
  tft.setCursor(80, 85);
  tft.setTextColor(ST77XX_GREEN);
  tft.setTextSize(1);
  tft.print("Melody cleared!");
  delay(1000);
  drawInterface();
}

void updateRecordIndicator() {
  tft.fillRect(220, 45, 10, 10, melodyIndex % 2 ? ST77XX_WHITE : ST77XX_RED);
}

void playStartupSound() {
  // 播放启动音
  int startupNotes[] = {NOTE_C4, NOTE_E4, NOTE_G4, NOTE_C5};
  for (int i = 0; i < 4; i++) {
    tone(BUZZER_PIN, startupNotes[i], 100);
    delay(150);
  }
  noTone(BUZZER_PIN);
  delay(500);
}

void drawInterface() {
  tft.fillScreen(ST77XX_BLACK);

  // 绘制标题 - 放在顶部中央
  tft.setCursor(70, 5);
  tft.setTextColor(ST77XX_CYAN);
  tft.setTextSize(2);
  tft.print("TOUCH PIANO");

  // 绘制功能按钮 - 下移避免与标题重叠
  tft.fillRect(10, 40, 60, 30, ST77XX_BLUE);
  tft.setCursor(15, 45);
  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(1);
  tft.print("REC");

  tft.fillRect(90, 40, 60, 30, ST77XX_GREEN);
  tft.setCursor(95, 45);
  tft.print("PLAY");

  tft.fillRect(170, 40, 60, 30, ST77XX_ORANGE);
  tft.setCursor(175, 45);
  tft.print("CLEAR");

  // 绘制状态指示区域
  tft.fillRect(0, 80, screenWidth, 30, ST77XX_BLACK);
  tft.setCursor(70, 85);
  tft.setTextColor(ST77XX_YELLOW);
  tft.setTextSize(1);
  tft.print("Ready to play");

  // 绘制钢琴键
  for (int i = 0; i < 8; i++) {
    tft.fillRect(keys[i].x, keys[i].y, keys[i].width, keys[i].height, keys[i].color);
    tft.drawRect(keys[i].x, keys[i].y, keys[i].width, keys[i].height, ST77XX_BLACK);

    // 绘制音符唱名 (do re mi fa so la ti do)
    tft.setCursor(keys[i].x + 5, keys[i].y + 40);
    tft.setTextColor(ST77XX_BLACK);
    tft.setTextSize(1);
    tft.print(keys[i].solfege);

    // 绘制音符标签
    tft.setCursor(keys[i].x + 10, keys[i].y + 60);
    tft.setTextColor(ST77XX_BLACK);
    tft.setTextSize(2);
    tft.print(keys[i].label);

    // 绘制频率
    tft.setCursor(keys[i].x + 5, keys[i].y + 90);
    tft.setTextColor(ST77XX_DARKGRAY);
    tft.setTextSize(1);
    tft.print(keys[i].note);
    tft.print("Hz");
  }

  // 绘制底部说明
  tft.setCursor(20, 300);
  tft.setTextColor(ST77XX_WHITE);
  tft.setTextSize(1);
  tft.print("Touch the keys to play music!");
}
