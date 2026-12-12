// 手機社群 App 風 UI
// 米白底、低飽和配色。中間是一支 iPhone，左邊是「數值狀態」卡和快捷鍵，右邊是「便利貼」。
//
// 視覺規則：
//   便利貼（右邊）＝ 淡色紙張、左側色條、右下摺角，只用來「看」，不能點。
//   按鈕         ＝ 深紫實心（主要）或白底外框（次要），滑鼠移上去會浮起、按下會壓下去。
//
// 操作細節：
//   · 滑鼠放開才算點擊（按下後拖出按鈕就取消），可點的東西游標會變成手指
//   · 不能用的按鈕會變灰（時間點數用完、提示卡用完、這則已經查過）
//   · 答題後先標出正確答案和你選的答案，停一下再進結果
//   · 查字典／提示的結果直接出現在留言下面，右邊便利貼也會閃一下
//   · 內容太長時手機畫面可以用滑鼠滾輪捲動
//   · Esc 不會關掉遊戲（避免誤觸），要關請按視窗的關閉鈕

#include "GuiGame.h"
#include "Shot.h"
#include "UiCommon.h"

#include <cmath>
#include <string>

static const int W = 1280;
static const int H = 800;

// ---------- 顏色 ----------
static const Color BG = { 248, 245, 241, 255 };
static const Color INK = { 38, 32, 50, 255 };
static const Color MUTED = { 128, 121, 140, 255 };
static const Color LINE = { 232, 227, 236, 255 };
static const Color TRACK = { 234, 230, 233, 255 };
static const Color PRIMARY = { 56, 40, 82, 255 };       // 深紫：主要按鈕、選中狀態
static const Color SOFT = { 246, 243, 250, 255 };       // 卡片內的淡底
static const Color LAV_TOP = { 247, 243, 251, 255 };    // 手機畫面上方
static const Color LAV_BOT = { 223, 217, 246, 255 };    // 手機畫面下方
static const Color GOOD = { 76, 160, 112, 255 };
static const Color BAD = { 214, 84, 96, 255 };
static const Color ALERT = { 236, 66, 84, 255 };
static const Color AZURE = { 72, 112, 240, 255 };

// 數值顏色（低飽和）
static const Color C_REP = { 214, 122, 135, 255 };
static const Color C_FOL = { 130, 148, 206, 255 };
static const Color C_MOR = { 150, 170, 132, 255 };
static const Color C_STA = { 214, 176, 128, 255 };

// 便利貼紙張與色條
static const Color N_YELLOW = { 253, 242, 220, 255 };
static const Color B_YELLOW = { 240, 182, 50, 255 };
static const Color N_GREEN = { 236, 242, 228, 255 };
static const Color B_GREEN = { 126, 170, 96, 255 };
static const Color N_PURPLE = { 240, 234, 252, 255 };
static const Color B_PURPLE = { 164, 124, 234, 255 };

// ---------- 版面 ----------
static const Rectangle PHONE = { 428, 8, 424, 784 };
static const Rectangle BODY = { 432, 12, 416, 776 };
static const Rectangle SCREEN = { 450, 30, 380, 740 };
static const float SCREEN_R = 44;   // 螢幕圓角半徑
static const float PAD = 16;        // 手機畫面左右留白

// 按鈕圖示
static const int ICON_NONE = 0;
static const int ICON_PLAY = 1;
static const int ICON_REFRESH = 2;
static const int ICON_DOT = 3;

// ---------- 互動狀態 ----------
static bool wantHand = false;        // 這一幀滑鼠是否在可點的東西上
static std::string toast = "";
static float toastTime = 0;
static float dictGlow = 0;           // 字典便利貼閃爍剩餘時間
static float hintGlow = 0;
static int pendingChoice = 0;        // 已選但還沒送出的答案
static float pendingTime = 0;
static float scrollOffset = 0;       // 手機畫面的捲動位置
static float scrollContent = 0;      // 上一幀量到的內容高度
static bool scrollToEnd = false;     // 下一幀自動捲到最底（查字典／提示後）

// 飄起來的愛心／火花
struct Particle {
    float x, y, vy, life;
    bool heart;
};
static Particle particles[40];
static int particleCount = 0;

// ---------- 小工具 ----------

// 圓角半徑（像素）換成 raylib 的 roundness
static float rnd(Rectangle r, float radius) {
    float m = r.width < r.height ? r.width : r.height;
    float v = radius * 2 / m;
    return v > 1 ? 1 : v;
}

// 不管頂點順序都畫得出來的三角形（只用在不透明的形狀）
static void tri(Vector2 a, Vector2 b, Vector2 c, Color col) {
    DrawTriangle(a, b, c, col);
    DrawTriangle(a, c, b, col);
}

// 假粗體：同一段字往右偏 1px 再畫一次
static void DrawBold(const std::string& s, float x, float y, float size, Color c) {
    DrawT(s, x, y, size, c);
    DrawT(s, x + 1, y, size, c);
}

static void DrawBoldCenter(const std::string& s, float cx, float y, float size, Color c) {
    DrawBold(s, cx - MeasureT(s, size) / 2, y, size, c);
}

// 字太長時縮小到放得下（最小 18，給長輩看也要清楚）
static float fitSize(const std::string& s, float maxW, float size) {
    while (size > 18 && MeasureT(s, size) > maxW) size -= 1;
    return size;
}

// 手機畫面某個高度的背景色（漸層）
static Color bgAt(float y) {
    return Mix(LAV_TOP, LAV_BOT, Clamp01((y - SCREEN.y) / SCREEN.height));
}

static void cardShadow(Rectangle r, float radius) {
    DrawRectangleRounded(Rectangle{ r.x, r.y + 4, r.width, r.height }, rnd(r, radius), 16, Fade(PRIMARY, 0.06f));
}

static void whiteCard(Rectangle r, float radius) {
    cardShadow(r, radius);
    DrawRectangleRounded(r, rnd(r, radius), 16, WHITE);
}

static void showToast(const std::string& s) {
    toast = s;
    toastTime = 2.2f;
}

static void spawnParticles(bool heart) {
    particleCount = 0;
    for (int i = 0; i < 40; i++) {
        particles[i].x = SCREEN.x + 30 + GetRandomValue(0, (int)SCREEN.width - 60);
        particles[i].y = SCREEN.y + SCREEN.height - GetRandomValue(0, 200);
        particles[i].vy = 60 + GetRandomValue(0, 120);
        particles[i].life = 1.0f + GetRandomValue(0, 100) / 100.0f;
        particles[i].heart = heart;
        particleCount++;
    }
}

static void drawHeart(float x, float y, float s, Color c) {
    DrawCircle((int)(x - s * 0.5f), (int)y, s * 0.55f, c);
    DrawCircle((int)(x + s * 0.5f), (int)y, s * 0.55f, c);
    DrawTriangle(Vector2{ x - s * 1.05f, y + s * 0.15f }, Vector2{ x, y + s * 1.3f },
                 Vector2{ x + s * 1.05f, y + s * 0.15f }, c);
}

static void drawFlame(float x, float y, float s, Color c) {
    DrawTriangle(Vector2{ x, y - s * 1.4f }, Vector2{ x - s * 0.7f, y + s * 0.4f },
                 Vector2{ x + s * 0.7f, y + s * 0.4f }, c);
    DrawCircle((int)x, (int)(y + s * 0.4f), s * 0.7f, c);
}

static void updateDrawParticles(float dt) {
    for (int i = 0; i < particleCount; i++) {
        Particle& p = particles[i];
        if (p.life <= 0) continue;
        p.y -= p.vy * dt;
        p.life -= dt * 0.6f;
        float a = Clamp01(p.life);
        float wob = sinf(p.y * 0.05f) * 6;
        if (p.heart) drawHeart(p.x + wob, p.y, 8, Fade(C_REP, a));
        else drawFlame(p.x + wob, p.y, 8, Fade(Color{ 240, 140, 70, 255 }, a));
    }
}

// ---------- 圖示（用形狀畫，不用 emoji） ----------

static void iconChevron(float x, float cy, Color c) {
    DrawLineEx(Vector2{ x, cy - 7 }, Vector2{ x + 6, cy }, 2.5f, c);
    DrawLineEx(Vector2{ x + 6, cy }, Vector2{ x, cy + 7 }, 2.5f, c);
}

static void iconAlert(float cx, float cy, float r) {
    DrawCircle((int)cx, (int)cy, r, ALERT);
    DrawRectangleRounded(Rectangle{ cx - 2.5f, cy - r * 0.55f, 5, r * 0.7f }, 1, 6, WHITE);
    DrawCircle((int)cx, (int)(cy + r * 0.42f), 3, WHITE);
}

static void iconChat(float cx, float cy, float r) {
    tri(Vector2{ cx - r * 0.7f, cy + r * 0.5f }, Vector2{ cx - r * 0.95f, cy + r * 1.05f },
        Vector2{ cx - r * 0.2f, cy + r * 0.85f }, AZURE);
    DrawCircle((int)cx, (int)cy, r, AZURE);
    for (int i = -1; i <= 1; i++) DrawCircle((int)(cx + i * r * 0.42f), (int)cy, r * 0.13f, WHITE);
}

static void iconPeople(float cx, float cy, float r) {
    Color side = Mix(AZURE, WHITE, 0.3f);
    DrawCircle((int)(cx - r * 0.62f), (int)(cy - r * 0.35f), r * 0.3f, side);
    DrawCircle((int)(cx + r * 0.62f), (int)(cy - r * 0.35f), r * 0.3f, side);
    DrawRectangleRounded(Rectangle{ cx - r * 1.05f, cy + r * 0.05f, r * 0.85f, r * 0.6f }, 0.8f, 8, side);
    DrawRectangleRounded(Rectangle{ cx + r * 0.2f, cy + r * 0.05f, r * 0.85f, r * 0.6f }, 0.8f, 8, side);
    DrawCircle((int)cx, (int)(cy - r * 0.45f), r * 0.38f, AZURE);
    DrawRectangleRounded(Rectangle{ cx - r * 0.6f, cy + r * 0.05f, r * 1.2f, r * 0.8f }, 0.8f, 8, AZURE);
}

static void iconBars(float x, float y, Color c) {
    DrawRectangle((int)x, (int)y + 8, 5, 12, c);
    DrawRectangle((int)x + 8, (int)y + 2, 5, 18, c);
    DrawRectangle((int)x + 16, (int)y + 11, 5, 9, c);
}

static void iconBolt(float x, float y, Color c) {
    tri(Vector2{ x + 9, y }, Vector2{ x + 2, y + 12 }, Vector2{ x + 9, y + 12 }, c);
    tri(Vector2{ x + 7, y + 9 }, Vector2{ x + 14, y + 9 }, Vector2{ x + 6, y + 22 }, c);
}

static void iconPin(float x, float y, Color c) {
    DrawLineEx(Vector2{ x + 4, y + 22 }, Vector2{ x + 11, y + 14 }, 2.5f, c);
    tri(Vector2{ x + 6, y + 10 }, Vector2{ x + 16, y + 20 }, Vector2{ x + 18, y + 6 }, c);
    DrawRectangleRounded(Rectangle{ x + 13, y + 1, 9, 13 }, 0.5f, 6, c);
}

static void iconBattery(float x, float y, Color c) {
    DrawRectangleRoundedLinesEx(Rectangle{ x, y, 26, 13 }, 0.4f, 6, 1.5f, c);
    DrawRectangleRounded(Rectangle{ x + 2.5f, y + 2.5f, 19, 8 }, 0.3f, 6, c);
    DrawRectangleRounded(Rectangle{ x + 27.5f, y + 4, 2.5f, 5 }, 0.5f, 4, c);
}

static void iconPlay(float cx, float cy, Color c) {
    tri(Vector2{ cx - 6, cy - 9 }, Vector2{ cx - 6, cy + 9 }, Vector2{ cx + 9, cy }, c);
}

static void iconRefresh(float cx, float cy, Color c) {
    DrawRing(Vector2{ cx, cy }, 6.5f, 9, 40, 320, 24, c);
    float a = 320 * DEG2RAD;
    Vector2 p = { cx + 7.75f * cosf(a), cy + 7.75f * sinf(a) };
    tri(Vector2{ p.x - 5, p.y - 4 }, Vector2{ p.x + 5, p.y - 4 }, Vector2{ p.x + 1, p.y + 4 }, c);
}

static void iconDots(float x, float y, Color c) {
    for (int i = 0; i < 3; i++) DrawCircle((int)(x + i * 8), (int)y, 2.2f, c);
}

// ---------- 按鈕 ----------

// 滑鼠在按鈕上放開才算點擊
static bool released(Rectangle r) {
    return IsHover(r) && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
}

static void keyCap(Rectangle r, const std::string& key, bool dark) {
    float w = MeasureT(key, 18) + 16;
    if (w < 32) w = 32;
    Rectangle b = { r.x + r.width - w - 12, r.y + (r.height - 34) / 2, w, 34 };
    DrawRectangleRounded(b, rnd(b, 8), 8, dark ? Fade(WHITE, 0.16f) : Color{ 238, 234, 242, 255 });
    DrawTCenter(key, b.x + w / 2, b.y + 6, 18, dark ? Fade(WHITE, 0.9f) : MUTED);
}

// outline=false：實心（fill 色）；outline=true：白底外框
static bool button(Rectangle r, const std::string& label, Color fill, bool outline, int icon, Color iconCol,
                   const std::string& key, bool enabled, float size) {
    bool hover = enabled && IsHover(r);
    bool down = hover && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    if (hover) wantHand = true;
    float lift = hover && !down ? 2 : 0;
    Rectangle rr = { r.x, r.y - lift + (down ? 1 : 0), r.width, r.height };

    Color text;
    if (outline) {
        Color f = enabled ? Fade(WHITE, hover ? 1.0f : 0.88f) : Fade(WHITE, 0.5f);
        if (down) f = Color{ 240, 236, 246, 255 };
        if (enabled) DrawRectangleRounded(Rectangle{ r.x, r.y + 3, r.width, r.height }, 1, 16, Fade(PRIMARY, 0.05f));
        DrawRectangleRounded(rr, 1, 16, f);
        DrawRectangleRoundedLinesEx(rr, 1, 16, 1.5f, hover ? PRIMARY : Color{ 214, 208, 226, 255 });
        text = enabled ? INK : Color{ 172, 166, 182, 255 };
    } else {
        Color f = enabled ? fill : Color{ 206, 202, 214, 255 };
        if (hover && !down) f = Mix(f, WHITE, 0.1f);
        if (down) f = Mix(f, BLACK, 0.15f);
        if (enabled) DrawRectangleRounded(Rectangle{ r.x, r.y + 5, r.width, r.height }, 1, 16, Fade(fill, 0.25f));
        DrawRectangleRounded(rr, 1, 16, f);
        text = WHITE;
    }

    Color ic = enabled ? (icon == ICON_DOT ? iconCol : text) : text;
    float iconW = icon == ICON_NONE ? 0 : 30;
    float labelW = MeasureT(label, size);
    // 有鍵帽時，文字置中在鍵帽左邊的空間，才不會疊在一起
    float keyW = key == "" ? 0 : (MeasureT(key, 18) + 16 < 32 ? 32 : MeasureT(key, 18) + 16) + 12;
    float avail = rr.width - keyW * 2;
    if (avail < iconW + labelW + 8) avail = rr.width - keyW;
    float startX = rr.x + (rr.width - avail) / 2 + (avail - iconW - labelW) / 2;
    if (avail == rr.width - keyW) startX = rr.x + (avail - iconW - labelW) / 2;
    float cy = rr.y + rr.height / 2;
    if (icon == ICON_PLAY) iconPlay(startX + 10, cy, ic);
    if (icon == ICON_REFRESH) iconRefresh(startX + 10, cy, ic);
    if (icon == ICON_DOT) DrawCircle((int)(startX + 10), (int)cy, 6, ic);
    DrawT(label, startX + iconW, cy - size / 2 - 2, size, text);
    if (key != "") keyCap(rr, key, !outline);
    return enabled && released(r);
}

// ---------- 捲動區域 ----------

// 開始一個可以捲動的區域，回傳內容開始畫的 y
static float beginScroll(Rectangle area) {
    if (IsHover(area)) scrollOffset -= GetMouseWheelMove() * 40;
    float maxOff = scrollContent - area.height;
    if (maxOff < 0) maxOff = 0;
    if (scrollOffset > maxOff) scrollOffset = maxOff;
    if (scrollOffset < 0) scrollOffset = 0;
    BeginScissorMode((int)area.x, (int)area.y, (int)area.width, (int)area.height);
    return area.y - scrollOffset;
}

static void endScroll(Rectangle area, float contentHeight) {
    EndScissorMode();
    scrollContent = contentHeight;
    if (scrollToEnd) {
        scrollOffset = contentHeight > area.height ? contentHeight - area.height : 0;
        scrollToEnd = false;
    }
    if (contentHeight > area.height + 1) {
        float ratio = area.height / contentHeight;
        float barH = area.height * ratio;
        float barY = area.y + (area.height - barH) * (scrollOffset / (contentHeight - area.height));
        DrawRectangleRounded(Rectangle{ area.x + area.width - 7, barY, 4, barH }, 1, 6, Fade(PRIMARY, 0.25f));
        if (scrollOffset < contentHeight - area.height - 2) {
            Color b = bgAt(area.y + area.height);
            DrawRectangleGradientV((int)area.x, (int)(area.y + area.height - 30), (int)area.width - 10, 30,
                                   Fade(b, 0), b);
        }
    }
}

// ---------- 左邊：標題、數值狀態、快捷鍵 ----------

static void statRow(float x, float y, float w, const std::string& label, const std::string& value,
                    float ratio, Color c) {
    DrawCircle((int)(x + 30), (int)(y + 47), 20, Fade(c, 0.2f));
    DrawCircle((int)(x + 30), (int)(y + 47), 9, c);
    DrawT(label, x + 66, y + 8, 21, MUTED);
    DrawBold(value, x + 66, y + 36, 36, INK);
    Rectangle bar = { x + w - 130, y + 56, 120, 12 };
    DrawRectangleRounded(bar, 1, 8, TRACK);
    DrawRectangleRounded(Rectangle{ bar.x, bar.y, bar.width * Clamp01(ratio), bar.height }, 1, 8, c);
}

static float keyPill(float x, float y, const std::string& key, const std::string& label) {
    float kw = MeasureT(key, 19) + 20;
    float lw = MeasureT(label, 19) + 20;
    Rectangle r = { x, y, kw + lw, 40 };
    DrawRectangleRounded(r, 1, 16, Color{ 240, 236, 236, 255 });
    DrawRectangleRoundedLinesEx(r, 1, 16, 1, Color{ 226, 220, 224, 255 });
    DrawRectangleRounded(Rectangle{ x + 3, y + 3, kw, 34 }, 1, 16, Color{ 226, 221, 225, 255 });
    DrawBold(key, x + 13, y + 9, 19, INK);
    DrawT(label, x + kw + 9, y + 9, 19, INK);
    return r.width;
}

static void drawLeftPanel(const GuiGame& g) {
    DrawLineEx(Vector2{ 42, 54 }, Vector2{ 62, 54 }, 2, MUTED);
    DrawBold("社群小編", 72, 38, 27, INK);
    DrawBold("炎上危機", 40, 74, 64, INK);

    Rectangle card = { 36, 170, 340, 436 };
    DrawRectangleRounded(Rectangle{ card.x, card.y + 6, card.width, card.height }, rnd(card, 22), 16, Fade(PRIMARY, 0.05f));
    DrawRectangleRounded(card, rnd(card, 22), 16, WHITE);
    DrawRectangleRoundedLinesEx(card, rnd(card, 22), 16, 1, LINE);
    iconBars(card.x + 24, card.y + 20, INK);
    DrawBold("數值狀態", card.x + 56, card.y + 16, 25, INK);
    if (g.getScreen() != SCREEN_TITLE) {
        std::string day = "第 " + std::to_string(g.getDay()) + " / " + std::to_string(TOTAL_DAYS) + " 天";
        DrawBold(day, card.x + card.width - 24 - MeasureT(day, 21), card.y + 19, 21, PRIMARY);
    }
    const Company& c = g.getCompany();
    float rx = card.x + 18;
    float rw = card.width - 36;
    float y = card.y + 60;
    DrawLine((int)rx, (int)y, (int)(rx + rw), (int)y, LINE);
    statRow(rx, y, rw, "形象", std::to_string(c.getReputation()), c.getReputation() / 30.0f, C_REP);
    DrawLine((int)rx, (int)(y + 94), (int)(rx + rw), (int)(y + 94), LINE);
    statRow(rx, y + 94, rw, "粉絲", std::to_string(c.getFollowers()), c.getFollowers() / 2000.0f, C_FOL);
    DrawLine((int)rx, (int)(y + 188), (int)(rx + rw), (int)(y + 188), LINE);
    statRow(rx, y + 188, rw, "士氣", std::to_string(c.getMorale()), c.getMorale() / (float)MAX_MORALE, C_MOR);
    DrawLine((int)rx, (int)(y + 282), (int)(rx + rw), (int)(y + 282), LINE);
    statRow(rx, y + 282, rw, "小編精神力", std::to_string(g.getStamina()),
            g.getStamina() / (float)START_HEALTH, C_STA);

    iconBolt(42, 628, MUTED);
    DrawBold("快捷鍵", 66, 624, 23, INK);
    float x = 40;
    x += keyPill(x, 662, "1-4", "回應") + 8;
    x += keyPill(x, 662, "5", "查字典") + 8;
    keyPill(x, 662, "6", "提示");
    x = 40;
    x += keyPill(x, 712, "Enter", "下一步") + 8;
    keyPill(x, 712, "L", "語言");
}

// ---------- 右邊：便利貼 ----------

static void stickyNote(Rectangle r, Color paper, Color bar, const std::string& title, const std::string& body,
                       float glow) {
    float rr = rnd(r, 18);
    DrawRectangleRounded(Rectangle{ r.x, r.y + 6, r.width, r.height }, rr, 16, Fade(PRIMARY, 0.07f));
    DrawRectangleRounded(r, rr, 16, paper);
    // 右下摺角
    float f = 34;
    tri(Vector2{ r.x + r.width - f, r.y + r.height + 7 }, Vector2{ r.x + r.width + 1, r.y + r.height + 7 },
        Vector2{ r.x + r.width + 1, r.y + r.height - f }, BG);
    tri(Vector2{ r.x + r.width - f, r.y + r.height }, Vector2{ r.x + r.width, r.y + r.height - f },
        Vector2{ r.x + r.width - f + 4, r.y + r.height - f + 4 }, Mix(paper, bar, 0.28f));
    if (glow > 0) {
        float a = Clamp01(glow) * (0.5f + 0.5f * sinf(glow * 18));
        DrawRectangleRoundedLinesEx(Rectangle{ r.x - 3, r.y - 3, r.width + 6, r.height + 6 }, rr, 16, 3, Fade(bar, a));
    }
    DrawRectangleRounded(Rectangle{ r.x + 22, r.y + 22, 5, 30 }, 1, 6, bar);
    DrawBold(title, r.x + 40, r.y + 21, 26, INK);
    iconDots(r.x + r.width - 46, r.y + 36, Fade(INK, 0.35f));
    BeginScissorMode((int)r.x, (int)r.y + 64, (int)r.width, (int)r.height - 80);
    DrawWrapped(body, Rectangle{ r.x + 24, r.y + 68, r.width - 52, r.height - 84 }, 22, 9, INK);
    EndScissorMode();
}

static void drawRightPanel(const GuiGame& g, float dt) {
    if (dictGlow > 0) dictGlow -= dt;
    if (hintGlow > 0) hintGlow -= dt;
    iconPin(888, 40, INK);
    DrawBold("便利貼", 922, 36, 28, INK);

    std::string dict = g.getLookupText() == "" ? "按手機上的「查字典」，花 1 點時間查留言裡的用語。" : g.getLookupText();
    stickyNote(Rectangle{ 886, 88, 360, 236 }, N_YELLOW, B_YELLOW,
               "字典（剩 " + std::to_string(g.getActionPoints()) + " 點）", dict, dictGlow);
    std::string hint = g.getHintText() == "" ? "卡住時按「提示」，用掉一張提示卡。" : g.getHintText();
    stickyNote(Rectangle{ 886, 342, 360, 196 }, N_GREEN, B_GREEN,
               "提示卡 ×" + std::to_string(g.getHintCards()), hint, hintGlow);
    const Notebook& nb = g.getNotebook();
    std::string notes = "";
    for (int i = 0; i < nb.getCount() && i < 4; i++) {
        const Question* q = g.findQuestion(nb.getId(i));
        if (q != nullptr) notes += "・" + q->getKeyword() + "\n";
    }
    if (notes == "") notes = "目前沒有錯題，繼續保持！";
    stickyNote(Rectangle{ 886, 556, 360, 214 }, N_PURPLE, B_PURPLE,
               "錯題本 " + std::to_string(nb.getCount()) + " 題", notes, 0);
}

// ---------- 手機外框 ----------

static void drawPhoneBody() {
    DrawRectangleRounded(Rectangle{ PHONE.x + 6, PHONE.y + 14, PHONE.width, PHONE.height }, rnd(PHONE, 64), 24,
                         Fade(PRIMARY, 0.14f));
    // 側邊按鍵
    Color rim = { 206, 200, 208, 255 };
    DrawRectangleRounded(Rectangle{ PHONE.x - 3, 150, 6, 30 }, 1, 6, rim);
    DrawRectangleRounded(Rectangle{ PHONE.x - 3, 200, 6, 58 }, 1, 6, rim);
    DrawRectangleRounded(Rectangle{ PHONE.x - 3, 270, 6, 58 }, 1, 6, rim);
    DrawRectangleRounded(Rectangle{ PHONE.x + PHONE.width - 3, 220, 6, 88 }, 1, 6, rim);
    DrawRectangleRounded(PHONE, rnd(PHONE, 64), 24, rim);
    DrawRectangleRounded(BODY, rnd(BODY, 60), 24, Color{ 20, 18, 26, 255 });
}

// 螢幕背景：淡紫漸層＋兩道柔和的光
static void drawScreenBackground() {
    DrawRectangleGradientV((int)SCREEN.x, (int)SCREEN.y, (int)SCREEN.width, (int)SCREEN.height, LAV_TOP, LAV_BOT);
    BeginScissorMode((int)SCREEN.x, (int)SCREEN.y, (int)SCREEN.width, (int)SCREEN.height);
    DrawCircle((int)(SCREEN.x - 120), (int)(SCREEN.y + 120), 300, Fade(Color{ 214, 206, 244, 255 }, 0.35f));
    DrawCircle((int)(SCREEN.x + SCREEN.width + 80), (int)(SCREEN.y + 380), 260, Fade(WHITE, 0.35f));
    EndScissorMode();
}

// 把螢幕四個角外面塗回機身色，做出圓角螢幕
static void maskScreenCorners() {
    Color c = { 20, 18, 26, 255 };
    Rectangle r = SCREEN;
    float rad = SCREEN_R;
    Vector2 corner[4] = { { r.x, r.y }, { r.x + r.width, r.y }, { r.x + r.width, r.y + r.height }, { r.x, r.y + r.height } };
    Vector2 center[4] = { { r.x + rad, r.y + rad }, { r.x + r.width - rad, r.y + rad },
                          { r.x + r.width - rad, r.y + r.height - rad }, { r.x + rad, r.y + r.height - rad } };
    float start[4] = { 180, 270, 0, 90 };
    for (int k = 0; k < 4; k++) {
        for (int i = 0; i < 14; i++) {
            float a0 = (start[k] + 90.0f * i / 14) * DEG2RAD;
            float a1 = (start[k] + 90.0f * (i + 1) / 14) * DEG2RAD;
            tri(corner[k], Vector2{ center[k].x + rad * cosf(a0), center[k].y + rad * sinf(a0) },
                Vector2{ center[k].x + rad * cosf(a1), center[k].y + rad * sinf(a1) }, c);
        }
    }
}

static void drawStatusBar() {
    DrawBold("9:41", SCREEN.x + 38, SCREEN.y + 16, 19, INK);
    DrawRectangleRounded(Rectangle{ SCREEN.x + SCREEN.width / 2 - 62, SCREEN.y + 11, 124, 34 }, 1, 16,
                         Color{ 20, 18, 26, 255 });
    DrawBold("5G", SCREEN.x + SCREEN.width - 86, SCREEN.y + 16, 18, INK);
    iconBattery(SCREEN.x + SCREEN.width - 58, SCREEN.y + 20, INK);
    DrawRectangleRounded(Rectangle{ SCREEN.x + SCREEN.width / 2 - 70, SCREEN.y + SCREEN.height - 13, 140, 5 }, 1, 6,
                         Fade(INK, 0.85f));
}

// ---------- 手機內共用元件 ----------

static void drawAvatar(float x, float y, float r, Color c, const std::string& letter) {
    DrawCircle((int)x, (int)y, r, c);
    DrawTCenter(letter, x, y - r * 0.58f, r * 1.1f, WHITE);
}

// 官方貼文卡片，回傳高度（draw=false 只量高度）
static float postCard(const Question& q, float x, float y, float w, bool draw) {
    float th = DrawWrapped(q.getPostText(), Rectangle{ 0, 0, w - 32, 400 }, 25, 10, INK, false);
    float h = 84 + th + 56;
    if (!draw) return h;
    whiteCard(Rectangle{ x, y, w, h }, 18);
    drawAvatar(x + 38, y + 40, 22, Color{ 232, 132, 92, 255 }, "P");
    // 帳號名稱用題庫的 account_name / account_handle；舊格式沒有就用預設值
    std::string account = q.getAccountName() != "" ? q.getAccountName() : "PutOutTheFire 官方";
    std::string handle = q.getAccountHandle() != "" ? q.getAccountHandle() : "official";
    DrawBold(account, x + 70, y + 14, 21, INK);
    DrawT("@" + handle + " · 2 小時", x + 70, y + 44, 18, MUTED);
    DrawWrapped(q.getPostText(), Rectangle{ x + 16, y + 84, w - 32, 400 }, 25, 10, INK);
    float by = y + 84 + th + 20;
    drawHeart(x + 26, by + 8, 7, C_REP);
    DrawT("1,204", x + 42, by - 2, 19, MUTED);
    DrawT("留言 " + std::to_string(COMMENTS_PER_DAY), x + 120, by - 2, 19, MUTED);
    return h;
}

// 網友留言泡泡，回傳高度
static float commentBubble(const Question& q, float x, float y, float w, float alpha, bool draw) {
    float bw = w - 44;
    float th = DrawWrapped(q.getCommentText(), Rectangle{ 0, 0, bw - 32, 400 }, 25, 10, INK, false);
    float h = 30 + th + 34;
    if (!draw) return h;
    drawAvatar(x + 18, y + 22, 18, Fade(Color{ 168, 160, 196, 255 }, alpha), "?");
    std::string name = "網友_" + std::to_string(1000 + q.getId() * 37);
    DrawT(name, x + 46, y, 19, Fade(MUTED, alpha));
    Rectangle bub = { x + 44, y + 30, bw, th + 34 };
    cardShadow(bub, 18);
    DrawRectangleRounded(bub, rnd(bub, 18), 16, Fade(WHITE, alpha));
    DrawWrapped(q.getCommentText(), Rectangle{ bub.x + 16, bub.y + 17, bub.width - 32, 400 }, 25, 10, Fade(INK, alpha));
    return h;
}

// 有標題和色條的白色內容卡，回傳高度（色條跟右邊便利貼一樣）
static float textCard(float x, float y, float w, const std::string& label, Color bar, const std::string& body) {
    float bh = DrawWrapped(body, Rectangle{ 0, 0, w - 36, 600 }, 23, 9, INK, false);
    Rectangle r = { x, y, w, bh + 70 };
    whiteCard(r, 16);
    DrawRectangleRounded(Rectangle{ r.x + 14, r.y + 16, 5, 24 }, 1, 6, bar);
    DrawBold(label, r.x + 28, r.y + 14, 21, INK);
    DrawWrapped(body, Rectangle{ r.x + 18, r.y + 52, r.width - 36, 600 }, 23, 9, INK);
    return r.height;
}

// ---------- 各畫面 ----------

static void switchLanguage(GuiGame& g) {
    g.switchLanguage();
    showToast(g.isGerman() ? "留言語言：Deutsch" : "留言語言：日本語");
}

// 鎖定畫面通知卡；訊息太長會換行（不縮小字），回傳卡片高度
static float notification(float x, float y, float w, int kind, const std::string& app, const std::string& msg,
                          float k) {
    float tx = 60;
    float maxW = w - tx - 30;
    float th = DrawWrapped(msg, Rectangle{ 0, 0, maxW, 200 }, 21, 6, INK, false);
    float h = 40 + th + 12;
    Rectangle rr = { x, y + (1 - k) * 30, w, h };
    DrawRectangleRounded(Rectangle{ rr.x, rr.y + 4, rr.width, rr.height }, rnd(rr, 20), 16, Fade(PRIMARY, 0.06f * k));
    DrawRectangleRounded(rr, rnd(rr, 20), 16, Fade(WHITE, 0.9f * k));
    float cx = rr.x + 31;
    float cy = rr.y + rr.height / 2;
    if (kind == 0) iconAlert(cx, cy, 18);
    else if (kind == 1) iconChat(cx, cy - 2, 17);
    else iconPeople(cx, cy, 18);
    DrawT(app, rr.x + tx, rr.y + 10, 18, Fade(MUTED, k));
    DrawWrapped(msg, Rectangle{ rr.x + tx, rr.y + 37, maxW, 200 }, 21, 6, Fade(INK, k));
    DrawWrapped(msg, Rectangle{ rr.x + tx + 1, rr.y + 37, maxW, 200 }, 21, 6, Fade(INK, k));   // 假粗體
    iconChevron(rr.x + rr.width - 20, cy, Fade(INK, 0.6f * k));
    return h;
}

static void drawTitle(GuiGame& g, float t) {
    float cx = SCREEN.x + SCREEN.width / 2;
    DrawBoldCenter("9:41", cx, SCREEN.y + 52, 92, INK);
    DrawBoldCenter("12 月 9 日 星期三", cx, SCREEN.y + 156, 24, INK);

    const char* apps[3] = { "PutOutTheFire", "通知", "通知" };
    const char* msgs[3] = { "炎上警報：官方貼文下有 4 則新留言", "主管：今天也拜託你了", "社群數據：粉絲數有變化" };
    float ny = SCREEN.y + 196;
    for (int i = 0; i < 3; i++) {
        float k = EaseOut(t * 2 - i * 0.25f);
        ny += notification(SCREEN.x + PAD, ny, SCREEN.width - PAD * 2, i, apps[i], msgs[i], k) + 10;
    }

    // 留言語言：分段切換
    float sy = SCREEN.y + 484;
    DrawBold("留言語言", SCREEN.x + PAD + 6, sy + 12, 21, INK);
    Rectangle seg = { SCREEN.x + 116, sy, SCREEN.width - 116 - PAD, 50 };
    DrawRectangleRounded(seg, 1, 16, Fade(WHITE, 0.85f));
    const char* langs[2] = { "日本語", "Deutsch" };
    for (int i = 0; i < 2; i++) {
        Rectangle half = { seg.x + 4 + i * (seg.width / 2), seg.y + 4, seg.width / 2 - 8, seg.height - 8 };
        bool active = (i == 1) == g.isGerman();
        bool hover = !active && IsHover(half);
        if (hover) wantHand = true;
        if (active) DrawRectangleRounded(half, 1, 16, PRIMARY);
        else if (hover) DrawRectangleRounded(half, 1, 16, Fade(PRIMARY, 0.08f));
        DrawTCenter(langs[i], half.x + half.width / 2, half.y + 8, 22, active ? WHITE : INK);
        if (!active && released(half)) switchLanguage(g);
    }
    if (IsKeyPressed(KEY_L)) switchLanguage(g);

    float bx = SCREEN.x + PAD + 6;
    float bw = SCREEN.width - (PAD + 6) * 2;
    if (button(Rectangle{ bx, SCREEN.y + 554, bw, 64 }, "開始新的一天", PRIMARY, false, ICON_PLAY, WHITE, "", true, 25)
        || IsKeyPressed(KEY_ENTER)) {
        g.newGame();
    }
    bool save = g.hasSave();
    if (button(Rectangle{ bx, SCREEN.y + 634, bw, 58 }, save ? "讀取存檔繼續" : "還沒有存檔", WHITE, true,
               ICON_REFRESH, INK, "C", save, 23)
        || (save && IsKeyPressed(KEY_C))) {
        if (!g.continueGame()) showToast("存檔讀取失敗");
    }
}

static void doLookUp(GuiGame& g) {
    if (g.lookUp()) { dictGlow = 1.2f; scrollToEnd = true; }
    else showToast("今天的時間點數用完了");
}

static void doHint(GuiGame& g) {
    if (g.useHint()) { hintGlow = 1.2f; scrollToEnd = true; }
    else showToast("沒有提示卡了");
}

// 底部四個回應按鈕
static void actionBar(GuiGame& g) {
    const char* icons[4] = { "讚", "回", "略", "歉" };
    const char* labels[4] = { "按讚", "回覆答題", "忽略", "道歉" };
    Color cols[4] = { C_REP, Color{ 104, 128, 214, 255 }, Color{ 140, 132, 162, 255 }, Color{ 214, 156, 82, 255 } };
    Rectangle panel = { SCREEN.x + 10, SCREEN.y + SCREEN.height - 142, SCREEN.width - 20, 118 };
    DrawRectangleRounded(Rectangle{ panel.x, panel.y + 4, panel.width, panel.height }, rnd(panel, 26), 16, Fade(PRIMARY, 0.06f));
    DrawRectangleRounded(panel, rnd(panel, 26), 16, Fade(WHITE, 0.95f));
    float slot = panel.width / 4;
    for (int i = 0; i < 4; i++) {
        float cx = panel.x + slot * i + slot / 2;
        Rectangle hit = { panel.x + slot * i + 4, panel.y + 4, slot - 8, panel.height - 8 };
        bool hover = IsHover(hit);
        bool down = hover && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
        if (hover) wantHand = true;
        if (hover) DrawRectangleRounded(hit, rnd(hit, 20), 12, Fade(cols[i], 0.1f));
        float r = 28;
        float cy = panel.y + 42 + (down ? 2 : (hover ? -2 : 0));
        DrawCircle((int)cx, (int)(cy + 4), r, Fade(cols[i], 0.3f));
        DrawCircle((int)cx, (int)cy, r, hover && !down ? Mix(cols[i], WHITE, 0.12f) : cols[i]);
        DrawBoldCenter(icons[i], cx, cy - 15, 28, WHITE);
        DrawCircle((int)(cx + 24), (int)(cy - 24), 13, WHITE);
        DrawCircleLines((int)(cx + 24), (int)(cy - 24), 13, cols[i]);
        DrawBoldCenter(std::to_string(i + 1), cx + 24, cy - 34, 18, cols[i]);
        DrawBoldCenter(labels[i], cx, panel.y + 80, fitSize(labels[i], slot - 6, 21), INK);
        if (released(hit) || IsKeyPressed(KEY_ONE + i)) {
            g.chooseAction(i + 1);
        }
    }
}

// 貼文＋留言＋字典／提示結果
static void drawFeed(GuiGame& g, Rectangle area, float t, bool interactive) {
    const Question& q = *g.getQuestion();
    float x = area.x + PAD;
    float w = area.width - PAD * 2;
    float y0 = interactive ? beginScroll(area) : area.y;
    if (!interactive) BeginScissorMode((int)area.x, (int)area.y, (int)area.width, (int)area.height);
    float y = y0 + 4;
    y += postCard(q, x, y, w, true) + 16;
    float k = interactive ? EaseOut(t * 2.5f) : 1;
    y += commentBubble(q, x, y + (1 - k) * 50, w, k, true) + 14;
    if (g.getLookupText() != "") {
        y += textCard(x + 46, y, w - 46, "字典", B_YELLOW, g.getLookupText()) + 10;
    }
    if (g.getHintText() != "") {
        y += textCard(x + 46, y, w - 46, "提示", B_GREEN, g.getHintText()) + 10;
    }
    if (interactive) endScroll(area, y - y0 + 10);
    else EndScissorMode();
}

static void drawComment(GuiGame& g, float t) {
    float top = SCREEN.y + 56;
    DrawBold("貼文", SCREEN.x + PAD + 6, top, 28, INK);
    int total = g.getCommentTotal();
    std::string prog = std::to_string(g.getCommentIndex() + 1) + " / " + std::to_string(total);
    float px = SCREEN.x + SCREEN.width - PAD - 6 - MeasureT(prog, 22);
    DrawBold(prog, px, top + 4, 22, PRIMARY);
    for (int i = 0; i < total; i++) {
        Color c = i < g.getCommentIndex() ? C_REP : (i == g.getCommentIndex() ? PRIMARY : Fade(MUTED, 0.3f));
        DrawCircle((int)(px - 20 - (total - 1 - i) * 20), (int)(top + 17), 6, c);
    }

    float toolsY = SCREEN.y + SCREEN.height - 208;
    drawFeed(g, Rectangle{ SCREEN.x, top + 44, SCREEN.width, toolsY - (top + 44) - 10 }, t, true);

    // 查字典、提示：白底外框按鈕，色點對應右邊便利貼；用過或沒點數就變灰（剩幾點寫在便利貼上）
    float bw = (SCREEN.width - PAD * 2 - 10) / 2;
    bool canLook = g.getLookupText() == "" && g.getActionPoints() > 0;
    bool canHint = g.getHintText() == "" && g.getHintCards() > 0;
    std::string lookLabel = g.getLookupText() != "" ? "已查過" : "查字典";
    std::string hintLabel = g.getHintText() != "" ? "已提示" : "提示";
    if (button(Rectangle{ SCREEN.x + PAD, toolsY, bw, 56 }, lookLabel, WHITE, true, ICON_DOT, B_YELLOW, "5", canLook, 22)) {
        doLookUp(g);
    }
    if (button(Rectangle{ SCREEN.x + PAD + bw + 10, toolsY, bw, 56 }, hintLabel, WHITE, true, ICON_DOT, B_GREEN, "6",
               canHint, 22)) {
        doHint(g);
    }
    if (IsKeyPressed(KEY_FIVE)) {
        if (g.getLookupText() != "") showToast("這則已經查過了");
        else doLookUp(g);
    }
    if (IsKeyPressed(KEY_SIX)) {
        if (g.getHintText() != "") showToast("這則已經用過提示了");
        else doHint(g);
    }
    actionBar(g);
}

static float optionHeight(const Question& q, int i, float w) {
    float th = DrawWrapped(q.getOption(i), Rectangle{ 0, 0, w - 78, 200 }, 24, 7, INK, false);
    return th + 32 < 64 ? 64 : th + 32;
}

static void drawQuestion(GuiGame& g, float t, float dt) {
    const Question& q = *g.getQuestion();
    drawFeed(g, Rectangle{ SCREEN.x, SCREEN.y + 100, SCREEN.width, SCREEN.height - 120 }, t, false);
    DrawRectangleRec(SCREEN, Fade(PRIMARY, 0.4f * EaseOut(t * 3)));

    float w = SCREEN.width - PAD * 2 - 4;
    float qh = DrawWrapped(q.getQuestion(), Rectangle{ 0, 0, w, 200 }, 26, 9, INK, false);
    float sheetH = 70 + qh + 18;
    for (int i = 1; i <= 4; i++) sheetH += optionHeight(q, i, w) + 10;
    sheetH += 30;
    if (sheetH > SCREEN.height - 60) sheetH = SCREEN.height - 60;
    float k = EaseOut(t * 3);
    Rectangle sheet = { SCREEN.x, SCREEN.y + SCREEN.height - sheetH * k, SCREEN.width, sheetH + 40 };
    BeginScissorMode((int)SCREEN.x, (int)SCREEN.y, (int)SCREEN.width, (int)SCREEN.height);
    DrawRectangleRounded(sheet, rnd(sheet, 30), 16, WHITE);
    DrawRectangleRounded(Rectangle{ sheet.x + sheet.width / 2 - 26, sheet.y + 10, 52, 6 }, 1, 6, Fade(MUTED, 0.4f));
    float sx = sheet.x + PAD + 2;
    DrawT("回覆前先確認", sx, sheet.y + 26, 20, MUTED);
    DrawWrapped(q.getQuestion(), Rectangle{ sx, sheet.y + 58, w, 200 }, 26, 9, INK);
    DrawWrapped(q.getQuestion(), Rectangle{ sx + 1, sheet.y + 58, w, 200 }, 26, 9, INK);   // 假粗體

    if (pendingChoice != 0) pendingTime += dt;
    float oy = sheet.y + 70 + qh + 18;
    for (int i = 1; i <= 4; i++) {
        float oh = optionHeight(q, i, w);
        Rectangle r = { sx, oy, w, oh };
        oy += oh + 10;
        bool hover = pendingChoice == 0 && IsHover(r);
        bool down = hover && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
        if (hover) wantHand = true;

        Color fill = SOFT;
        Color edge = LINE;
        Color ring = Fade(PRIMARY, 0.4f);
        Color numFill = WHITE;
        Color numText = PRIMARY;
        if (pendingChoice != 0) {
            // 公布答案：正確的變綠，選錯的變紅
            if (i == q.getAnswer()) { fill = Fade(GOOD, 0.14f); edge = GOOD; ring = GOOD; numFill = GOOD; numText = WHITE; }
            else if (i == pendingChoice) { fill = Fade(BAD, 0.12f); edge = BAD; ring = BAD; numFill = BAD; numText = WHITE; }
        } else if (hover) {
            fill = down ? Fade(PRIMARY, 0.14f) : Fade(PRIMARY, 0.07f);
            edge = PRIMARY;
            ring = PRIMARY;
            numFill = PRIMARY;
            numText = WHITE;
        }
        DrawRectangleRounded(r, rnd(r, 16), 16, fill);
        DrawRectangleRoundedLinesEx(r, rnd(r, 16), 16, 1.5f, edge);
        DrawCircle((int)(r.x + 30), (int)(r.y + oh / 2), 18, numFill);
        DrawCircleLines((int)(r.x + 30), (int)(r.y + oh / 2), 18, ring);
        DrawBoldCenter(std::to_string(i), r.x + 30, r.y + oh / 2 - 12, 21, numText);
        DrawWrapped(q.getOption(i), Rectangle{ r.x + 62, r.y + 16, r.width - 78, 200 }, 24, 7, INK);
        if (pendingChoice != 0 && i == q.getAnswer()) {
            DrawBold("正解", r.x + r.width - 60, r.y + oh / 2 - 12, 21, GOOD);
        }
        if (pendingChoice == 0 && (released(r) || IsKeyPressed(KEY_ONE + i - 1))) {
            pendingChoice = i;
            pendingTime = 0;
        }
    }
    EndScissorMode();
    // 停一下讓玩家看到答案，再進結果
    if (pendingChoice != 0 && pendingTime > 0.9f) {
        g.answer(pendingChoice);
        spawnParticles(g.wasCorrect());
        pendingChoice = 0;
    }
}

static float deltaChip(float x, float y, const std::string& label, int v) {
    std::string s = label + " " + Signed(v);
    float w = MeasureT(s, 21) + 24;
    Color c = v > 0 ? GOOD : (v < 0 ? BAD : MUTED);
    Rectangle r = { x, y, w, 42 };
    DrawRectangleRounded(r, 1, 12, WHITE);
    DrawRectangleRoundedLinesEx(r, 1, 12, 1.5f, Fade(c, 0.6f));
    DrawBold(s, x + 12, y + 9, 21, c);
    return w;
}

static void resultIcon(float cx, float cy, float pop, int kind, Color main) {
    DrawCircle((int)cx, (int)cy, 42 * pop, Fade(main, 0.18f));
    DrawCircle((int)cx, (int)cy, 30 * pop, main);
    if (kind > 0) {
        DrawLineEx(Vector2{ cx - 12, cy }, Vector2{ cx - 3, cy + 10 }, 5, WHITE);
        DrawLineEx(Vector2{ cx - 3, cy + 10 }, Vector2{ cx + 14, cy - 11 }, 5, WHITE);
    } else if (kind < 0) {
        DrawLineEx(Vector2{ cx - 11, cy - 11 }, Vector2{ cx + 11, cy + 11 }, 5, WHITE);
        DrawLineEx(Vector2{ cx + 11, cy - 11 }, Vector2{ cx - 11, cy + 11 }, 5, WHITE);
    } else {
        DrawLineEx(Vector2{ cx - 12, cy }, Vector2{ cx + 12, cy }, 5, WHITE);
    }
}

static void drawResult(GuiGame& g, float t) {
    const Question& q = *g.getQuestion();
    StatDelta d = g.getLastDelta();
    int kind = d.reputation > 0 ? 1 : (d.reputation < 0 ? -1 : 0);
    Color main = kind > 0 ? GOOD : (kind < 0 ? BAD : MUTED);
    float cx = SCREEN.x + SCREEN.width / 2;
    float x = SCREEN.x + PAD;
    float w = SCREEN.width - PAD * 2;

    resultIcon(cx, SCREEN.y + 100, EaseOut(t * 3), kind, main);
    std::string title = kind > 0 ? "回應得當！" : (kind < 0 ? "留言串延燒中…" : "沒什麼影響");
    DrawBoldCenter(title, cx, SCREEN.y + 150, 32, INK);
    // 分兩行寫，字才不用縮小
    DrawTCenter("你選了「" + actionName(g.getLastAction()) + "」", cx, SCREEN.y + 194, 21, MUTED);
    DrawTCenter("這位是" + GuiGame::typeLabel(q.getType()), cx, SCREEN.y + 222, 21, MUTED);

    float btnY = SCREEN.y + SCREEN.height - 96;
    Rectangle area = { SCREEN.x, SCREEN.y + 260, SCREEN.width, btnY - (SCREEN.y + 260) - 12 };
    float y0 = beginScroll(area);
    float y = y0 + 4;
    float chipX = x;
    chipX += deltaChip(chipX, y, "形象", d.reputation) + 6;
    chipX += deltaChip(chipX, y, "粉絲", d.followers) + 6;
    deltaChip(chipX, y, "士氣", d.morale);
    y += 56;

    if (g.getLastAction() == ACTION_REPLY) {
        bool ok = g.wasCorrect();
        Color c = ok ? GOOD : BAD;
        std::string reply = ok ? q.getCorrectReply() : q.getWrongReply();
        std::string replyZh = ok ? q.getCorrectReplyZh() : q.getWrongReplyZh();
        std::string netizen = ok ? q.getCorrectNetizen() : q.getWrongNetizen();
        std::string netizenZh = ok ? q.getCorrectNetizenZh() : q.getWrongNetizenZh();
        y += textCard(x, y, w, "你的回覆", c, reply + "（" + replyZh + "）") + 12;
        y += textCard(x, y, w, "網友的反應", c, netizen + "（" + netizenZh + "）") + 12;
    }
    y += textCard(x, y, w, "留言翻譯", B_PURPLE, q.getCommentZh()) + 12;
    y += textCard(x, y, w, "用語：" + q.getKeyword(), B_YELLOW, q.getExplain());
    endScroll(area, y - y0 + 10);

    bool last = g.getCommentIndex() + 1 >= g.getCommentTotal();
    if (button(Rectangle{ x + 4, btnY, w - 8, 64 }, last ? "看今日洞察" : "下一則留言", PRIMARY, false, ICON_PLAY, WHITE,
               "Enter", true, 25)
        || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
        g.next();
    }
}

static void barRow(float x, float y, float w, const std::string& label, int v, int scale, Color c) {
    DrawBold(label, x, y, 22, INK);
    float bx = x + 62;
    float bw = w - 62 - 74;
    float mid = bx + bw / 2;
    float len = (bw / 2) * Clamp01(fabsf((float)v) / scale);
    Color col = v >= 0 ? c : BAD;
    DrawRectangleRounded(Rectangle{ bx, y + 5, bw, 18 }, 1, 8, TRACK);
    DrawRectangle((int)mid, (int)y + 1, 2, 26, Fade(MUTED, 0.5f));
    if (v >= 0) DrawRectangleRounded(Rectangle{ mid, y + 5, len, 18 }, 1, 8, col);
    else DrawRectangleRounded(Rectangle{ mid - len, y + 5, len, 18 }, 1, 8, col);
    DrawBold(Signed(v), x + w - MeasureT(Signed(v), 22), y, 22, v >= 0 ? GOOD : BAD);
}

static void drawReport(GuiGame& g, float t) {
    float x = SCREEN.x + PAD;
    float w = SCREEN.width - PAD * 2;
    float y = SCREEN.y + 58;
    DrawBold("今日洞察", x + 6, y, 34, INK);
    DrawT("第 " + std::to_string(g.getDay()) + " 天結束", x + 6, y + 48, 21, MUTED);
    y += 86;
    StatDelta d = g.getDayTotal();
    float k = EaseOut(t * 1.5f);
    Rectangle hero = { x, y, w, 140 };
    whiteCard(hero, 20);
    DrawRectangleRounded(Rectangle{ hero.x + 16, hero.y + 18, 5, 26 }, 1, 6, d.reputation >= 0 ? GOOD : BAD);
    DrawBold("形象變化", hero.x + 30, hero.y + 16, 22, INK);
    DrawBold(Signed((int)roundf(d.reputation * k)), hero.x + 24, hero.y + 52, 64, d.reputation >= 0 ? GOOD : BAD);
    DrawT("目前形象 " + std::to_string(g.getCompany().getReputation()), hero.x + 160, hero.y + 82, 22, INK);
    y += 156;
    Rectangle bars = { x, y, w, 176 };
    whiteCard(bars, 20);
    barRow(x + 18, y + 22, w - 36, "形象", (int)(d.reputation * k), 8, C_REP);
    barRow(x + 18, y + 72, w - 36, "粉絲", (int)(d.followers * k), 400, C_FOL);
    barRow(x + 18, y + 122, w - 36, "士氣", (int)(d.morale * k), 16, C_MOR);
    y += 192;
    Rectangle st = { x, y, w, 92 };
    whiteCard(st, 20);
    DrawBold("小編精神力 " + std::to_string(g.getStamina()) + " / " + std::to_string(START_HEALTH), x + 18, y + 16, 22, INK);
    DrawRectangleRounded(Rectangle{ x + 18, y + 56, w - 36, 14 }, 1, 8, TRACK);
    DrawRectangleRounded(Rectangle{ x + 18, y + 56, (w - 36) * Clamp01(g.getStamina() / (float)START_HEALTH), 14 }, 1, 8, C_STA);
    std::string label = g.getDay() >= TOTAL_DAYS ? "看結局" : "開始第 " + std::to_string(g.getDay() + 1) + " 天";
    if (button(Rectangle{ x + 4, SCREEN.y + SCREEN.height - 96, w - 8, 64 }, label, PRIMARY, false, ICON_PLAY, WHITE,
               "Enter", true, 25)
        || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
        g.next();
    }
}

static void drawEnding(GuiGame& g, float t) {
    float x = SCREEN.x + PAD;
    float w = SCREEN.width - PAD * 2;
    float cx = SCREEN.x + SCREEN.width / 2;
    int e = g.getEnding();
    const char* titles[4] = { "炎上倒閉", "小編崩潰", "神小編誕生", "撐過來了" };
    const char* subs[4] = { "形象歸零，帳號被迫關閉……", "精神力耗盡，你遞出了辭呈……",
                            "網友都說這個小編太有能了！", "雖然驚險，公司還在。" };
    Color c = e >= ENDING_GREAT ? C_REP : BAD;
    float k = EaseOut(t * 2);
    float iy = SCREEN.y + 110;
    DrawCircle((int)cx, (int)iy, 50 * k, Fade(c, 0.18f));
    if (e >= ENDING_GREAT) drawHeart(cx, iy - 8, 20 * k, c);
    else drawFlame(cx, iy + 4, 20 * k, c);
    DrawBoldCenter(titles[e], cx, SCREEN.y + 170, 38, INK);
    DrawTCenter(subs[e], cx, SCREEN.y + 222, fitSize(subs[e], w, 22), MUTED);
    const Company& co = g.getCompany();
    std::string sum = "形象 " + std::to_string(co.getReputation()) + "　粉絲 " + std::to_string(co.getFollowers())
                    + "　士氣 " + std::to_string(co.getMorale());
    DrawBoldCenter(sum, cx, SCREEN.y + 258, fitSize(sum, w, 22), INK);

    float btnY = SCREEN.y + SCREEN.height - 96;
    DrawRectangleRounded(Rectangle{ x + 6, SCREEN.y + 310, 5, 26 }, 1, 6, B_PURPLE);
    DrawBold("錯題複習", x + 20, SCREEN.y + 306, 25, INK);
    Rectangle area = { SCREEN.x, SCREEN.y + 348, SCREEN.width, btnY - (SCREEN.y + 348) - 12 };
    float y0 = beginScroll(area);
    float y = y0 + 2;
    const Notebook& nb = g.getNotebook();
    for (int i = 0; i < nb.getCount(); i++) {
        const Question* q = g.findQuestion(nb.getId(i));
        if (q == nullptr) continue;
        // 格式和終端機版 Game::reviewNotebook() 一樣
        std::string body = "留言原文：" + q->getCommentText() + "\n"
                         + "留言翻譯：" + q->getCommentZh() + "\n"
                         + "說明：" + q->getExplain();
        y += textCard(x, y, w, "關鍵字：" + q->getKeyword(), B_PURPLE, body) + 10;
    }
    if (nb.getCount() == 0) {
        DrawT("沒有錯題，太強了！", x + 6, y, 22, MUTED);
        y += 34;
    }
    endScroll(area, y - y0);
    if (button(Rectangle{ x + 4, btnY, w - 8, 64 }, "回到主畫面", PRIMARY, false, ICON_NONE, WHITE, "Enter", true, 25)
        || IsKeyPressed(KEY_ENTER)) {
        g.backToTitle();
    }
}

int main(int argc, char** argv) {
    ShotMode shot = ParseShot(argc, argv);
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    if (!shot.on) SetConfigFlags(FLAG_WINDOW_HIGHDPI);   // Retina 螢幕用實際解析度畫，字才不會糊（截圖模式不開，截圖才會是 1280x800）
    SetTraceLogLevel(LOG_WARNING);   // 只印警告和錯誤，不印啟動訊息
    InitWindow(W, H, "社群小編炎上危機｜手機 App 版");
    SetExitKey(KEY_NULL);            // Esc 不會關掉遊戲
    SetTargetFPS(60);

    GuiGame game;
    // 字型要同時有日文和德文題庫用到的字，才能在標題畫面切換語言
    std::string allText = game.collectAllLanguages(DataDirFromArgs(argc, argv));
    std::string ui =
        "社群小編炎上危機數值狀態形象粉絲士氣小編精神力第天快捷鍵回應查字典提示下一步語言便利貼"
        "字典剩點按手機上的「」花時間查留言裡的用語。提示卡卡住時用掉一張錯題本題目前沒有錯，繼續保持！・"
        "官方小時貼文留言月日星期三炎上警報：下有則新主管今天也拜託你了社群數據粉絲數有變化通知開始新的一天讀取存檔繼續失敗還沒"
        "讚回略歉按讚回覆答題忽略道歉前先確認正解回應得當！延燒中…留言串沒什麼影響你選了這位是翻譯你的網友反應下一則看今日洞察"
        "已查過已提示張這則已經用過結束目前看結局開始炎上倒閉小編崩潰神小編誕生撐過來了形象歸零，帳號被迫關閉……精神力耗盡，遞出辭呈"
        "都說這個太有能雖然驚險公司還在。複習沒有太強回到主畫面用完了沒有提示卡網友_@official·變化"
        "關鍵字留言原文翻譯說明"
        + game.getLoadError();
    LoadGameFont(ui + allText + "留言語言日本語Deutsch", 48);
    if (shot.on) DriveToScene(game, shot.scene);

    int prevScreen = -1;
    int prevIndex = -1;
    float t = 0;
    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        if (game.getScreen() != prevScreen || game.getCommentIndex() != prevIndex) {
            if (game.getScreen() == SCREEN_RESULT && prevScreen == SCREEN_COMMENT) {
                spawnParticles(game.getLastDelta().reputation > 0);
            }
            prevScreen = game.getScreen();
            prevIndex = game.getCommentIndex();
            t = 0;
            scrollOffset = 0;
            scrollContent = 0;
            pendingChoice = 0;
        }
        t += dt;
        if (shot.on) t = 5;   // 截圖時跳過動畫
        wantHand = false;

        BeginDrawing();
        ClearBackground(BG);
        drawLeftPanel(game);
        drawRightPanel(game, dt);
        drawPhoneBody();
        drawScreenBackground();

        if (game.getLoadError() != "") {
            DrawWrapped(game.getLoadError(), Rectangle{ SCREEN.x + PAD, SCREEN.y + 200, SCREEN.width - PAD * 2, 200 }, 20, 6, BAD);
        } else if (game.getScreen() == SCREEN_TITLE) {
            drawTitle(game, t);
        } else if (game.getScreen() == SCREEN_COMMENT) {
            drawComment(game, t);
        } else if (game.getScreen() == SCREEN_QUESTION) {
            drawQuestion(game, t, dt);
        } else if (game.getScreen() == SCREEN_RESULT) {
            drawResult(game, t);
        } else if (game.getScreen() == SCREEN_REPORT) {
            drawReport(game, t);
        } else {
            drawEnding(game, t);
        }
        updateDrawParticles(shot.on ? 0.4f : dt);
        maskScreenCorners();
        drawStatusBar();

        if (toastTime > 0) {
            toastTime -= dt;
            float a = Clamp01(toastTime * 2);
            float tw = MeasureT(toast, 22) + 48;
            Rectangle r = { SCREEN.x + (SCREEN.width - tw) / 2, SCREEN.y + 60, tw, 52 };
            DrawRectangleRounded(r, 1, 16, Fade(PRIMARY, 0.94f * a));
            DrawBold(toast, r.x + 24, r.y + 13, 22, Fade(WHITE, a));
        }
        EndDrawing();
        SetMouseCursor(wantHand ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);

        if (shot.on && ++shot.frame == 3) {
            TakeScreenshot(shot.file.c_str());
            break;
        }
    }
    UnloadGameFont();
    CloseWindow();
    return 0;
}
