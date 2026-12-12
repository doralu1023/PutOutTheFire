#ifndef UI_COMMON_H
#define UI_COMMON_H

#include "raylib.h"

#include <string>

// 三款 UI 共用的小工具：中日文字型、自動換行、按鈕判定、補間動畫。

extern Font gFont;

// 從系統找一個有中日文的字型，只載入 text 裡出現的字（加上英數符號）。
// 找不到時退回 raylib 預設字型（中文會變成問號）。
bool LoadGameFont(const std::string& text, int pixelSize);
void UnloadGameFont();

void DrawT(const std::string& s, float x, float y, float size, Color c);
float MeasureT(const std::string& s, float size);
// 置中畫字
void DrawTCenter(const std::string& s, float cx, float y, float size, Color c);

// 在 box 寬度內自動換行（支援 \n），回傳實際用掉的高度；draw=false 只量高度
float DrawWrapped(const std::string& s, Rectangle box, float size, float lineGap, Color c, bool draw = true);
// 打字機效果：只畫前 count 個字
float DrawWrappedPartial(const std::string& s, Rectangle box, float size, float lineGap, Color c, int count);
int CountChars(const std::string& s);

bool IsHover(Rectangle r);
bool IsClicked(Rectangle r);

// 0→1 的緩動曲線
float EaseOut(float t);
float Clamp01(float t);
// 兩個顏色之間插值
Color Mix(Color a, Color b, float t);

std::string Signed(int v);   // 正數加 +

// 截圖模式：./ui_xxx --shot 畫面名稱 檔名.png
// 畫面名稱：title / comment / lookup / question / result / report / ending
struct ShotMode {
    bool on;
    std::string scene;
    std::string file;
    int frame;
};
ShotMode ParseShot(int argc, char** argv);

// 指令列有 de 或 --de 就用德文題庫 data/de，否則用日文題庫 data
std::string DataDirFromArgs(int argc, char** argv);

#endif
