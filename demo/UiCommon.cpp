#include "UiCommon.h"

#include <cstdlib>
#include <cstring>

Font gFont;
static bool gFontLoaded = false;
static bool seen[0x30000];

bool LoadGameFont(const std::string& text, int pixelSize) {
    // Retina 螢幕（縮放 2 倍）要用 2 倍大的字型貼圖，放大後才會清楚
    float dpi = GetWindowScaleDPI().x;
    if (dpi > 1) pixelSize = (int)(pixelSize * dpi);
    std::string home = "";
    if (getenv("HOME") != nullptr) home = getenv("HOME");
    std::string paths[] = {
        "assets/font.ttf", "assets/font.otf", "../assets/font.ttf", "../assets/font.otf",
        home + "/Library/Fonts/NotoSansCJKtc-Medium.otf",
        home + "/Library/Fonts/NotoSansCJKtc-Regular.otf",
        "/System/Library/Fonts/Supplemental/Arial Unicode.ttf",
        "/System/Library/Fonts/Hiragino Sans GB.ttc",
        "C:/Windows/Fonts/msjh.ttc", "C:/Windows/Fonts/msjh.ttf",
        "C:/Windows/Fonts/YuGothM.ttc", "C:/Windows/Fonts/msgothic.ttc"
    };
    int pathCount = sizeof(paths) / sizeof(paths[0]);

    // 收集要用到的字：英數符號＋傳進來的文字，去掉重複
    std::string all = text + "×–—　…·・「」『』，。！？：；（）／★☆●○■□▲▼▶◀←→↑↓♥✓";
    for (int c = 32; c < 127; c++) all += (char)c;
    int count = 0;
    int* raw = LoadCodepoints(all.c_str(), &count);
    int* unique = new int[count];
    int n = 0;
    memset(seen, 0, sizeof(seen));
    for (int i = 0; i < count; i++) {
        int cp = raw[i];
        if (cp < 0 || cp >= 0x30000 || seen[cp]) continue;
        seen[cp] = true;
        unique[n++] = cp;
    }
    UnloadCodepoints(raw);

    for (int i = 0; i < pathCount; i++) {
        if (!FileExists(paths[i].c_str())) continue;
        Font f = LoadFontEx(paths[i].c_str(), pixelSize, unique, n);
        if (f.glyphCount > 0 && f.texture.id != 0) {
            gFont = f;
            gFontLoaded = true;
            GenTextureMipmaps(&gFont.texture);
            SetTextureFilter(gFont.texture, TEXTURE_FILTER_TRILINEAR);
            break;
        }
    }
    delete[] unique;
    if (!gFontLoaded) {
        gFont = GetFontDefault();
    }
    return gFontLoaded;
}

void UnloadGameFont() {
    if (gFontLoaded) UnloadFont(gFont);
    gFontLoaded = false;
}

void DrawT(const std::string& s, float x, float y, float size, Color c) {
    DrawTextEx(gFont, s.c_str(), Vector2{ x, y }, size, 0, c);
}

float MeasureT(const std::string& s, float size) {
    return MeasureTextEx(gFont, s.c_str(), size, 0).x;
}

void DrawTCenter(const std::string& s, float cx, float y, float size, Color c) {
    DrawT(s, cx - MeasureT(s, size) / 2, y, size, c);
}

static float glyphWidth(int cp, float size) {
    int idx = GetGlyphIndex(gFont, cp);
    float adv = (float)gFont.glyphs[idx].advanceX;
    if (adv == 0) adv = gFont.recs[idx].width;
    return adv * size / gFont.baseSize;
}

int CountChars(const std::string& s) {
    int n = 0;
    const char* p = s.c_str();
    while (*p) {
        int len = 0;
        GetCodepointNext(p, &len);
        p += len;
        n++;
    }
    return n;
}

// 行首不能出現的標點（中文避頭點），遇到就擠在上一行最後
static bool isClosingPunct(int cp) {
    const int list[] = { 0xFF0C, 0x3002, 0x3001, 0xFF01, 0xFF1F, 0xFF1A, 0xFF1B, 0x300D, 0x300F,
                         0xFF09, 0x2026, ',', '.', '!', '?', ':', ';', ')' };
    int n = sizeof(list) / sizeof(list[0]);
    for (int i = 0; i < n; i++) {
        if (cp == list[i]) return true;
    }
    return false;
}

// 拉丁字母（德文、英文）要整個單字一起換行；中日文可以在任何字之間換行
static bool isLatin(int cp) {
    return cp < 0x2E80 && cp != ' ';
}

// 算出每一行的起訖位置（byte），回傳行數
static int breakLines(const std::string& s, float maxW, float size, int starts[], int ends[], int maxLines) {
    const char* text = s.c_str();
    int total = (int)s.size();
    int lines = 0;
    int lineStart = 0;
    int lastSpace = -1;   // 這一行裡最後一個空白的位置
    float width = 0;
    int pos = 0;
    while (pos < total && lines < maxLines - 1) {
        int len = 1;
        int cp = GetCodepointNext(text + pos, &len);
        if (cp == '\n') {
            starts[lines] = lineStart;
            ends[lines] = pos;
            lines++;
            pos += len;
            lineStart = pos;
            width = 0;
            lastSpace = -1;
            continue;
        }
        float w = glyphWidth(cp, size);
        if (width + w > maxW && pos > lineStart) {
            if (cp == ' ') {
                // 剛好在空白處換行，空白丟掉
                starts[lines] = lineStart;
                ends[lines] = pos;
                lines++;
                pos += len;
                lineStart = pos;
                width = 0;
                lastSpace = -1;
                continue;
            }
            if (isClosingPunct(cp)) {
                width += w;   // 標點擠在行尾
                pos += len;
                continue;
            }
            if (isLatin(cp) && lastSpace > lineStart) {
                // 退回上一個空白，整個單字移到下一行
                starts[lines] = lineStart;
                ends[lines] = lastSpace;
                lines++;
                lineStart = lastSpace + 1;
                width = 0;
                int p = lineStart;
                while (p < pos) {
                    int l = 1;
                    int c = GetCodepointNext(text + p, &l);
                    width += glyphWidth(c, size);
                    p += l;
                }
                lastSpace = -1;
                continue;   // 目前這個字重新判斷
            }
            starts[lines] = lineStart;
            ends[lines] = pos;
            lines++;
            lineStart = pos;
            width = 0;
            lastSpace = -1;
            continue;
        }
        if (cp == ' ') lastSpace = pos;
        width += w;
        pos += len;
    }
    starts[lines] = lineStart;
    ends[lines] = total;
    lines++;
    return lines;
}

float DrawWrappedPartial(const std::string& s, Rectangle box, float size, float lineGap,
                         Color c, int limit) {
    const int MAX_LINES = 64;
    int starts[MAX_LINES];
    int ends[MAX_LINES];
    int lines = breakLines(s, box.width, size, starts, ends, MAX_LINES);
    if (limit != 0) {
        int drawn = 0;
        for (int i = 0; i < lines; i++) {
            std::string line = s.substr(starts[i], ends[i] - starts[i]);
            if (limit > 0) {
                int chars = CountChars(line);
                if (drawn + chars > limit) {
                    // 打字機效果：這一行只畫一部分
                    int keep = limit - drawn;
                    int bytes = 0;
                    for (int k = 0; k < keep; k++) {
                        int l = 0;
                        GetCodepointNext(line.c_str() + bytes, &l);
                        bytes += l;
                    }
                    DrawT(line.substr(0, bytes), box.x, box.y + i * (size + lineGap), size, c);
                    break;
                }
                drawn += chars;
            }
            DrawT(line, box.x, box.y + i * (size + lineGap), size, c);
        }
    }
    return lines * size + (lines - 1) * lineGap;
}

float DrawWrapped(const std::string& s, Rectangle box, float size, float lineGap, Color c, bool draw) {
    return DrawWrappedPartial(s, box, size, lineGap, c, draw ? -1 : 0);
}

bool IsHover(Rectangle r) {
    return CheckCollisionPointRec(GetMousePosition(), r);
}

bool IsClicked(Rectangle r) {
    return IsHover(r) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

float Clamp01(float t) {
    if (t < 0) return 0;
    if (t > 1) return 1;
    return t;
}

float EaseOut(float t) {
    t = Clamp01(t);
    return 1 - (1 - t) * (1 - t) * (1 - t);
}

Color Mix(Color a, Color b, float t) {
    t = Clamp01(t);
    Color r;
    r.r = (unsigned char)(a.r + (b.r - a.r) * t);
    r.g = (unsigned char)(a.g + (b.g - a.g) * t);
    r.b = (unsigned char)(a.b + (b.b - a.b) * t);
    r.a = (unsigned char)(a.a + (b.a - a.a) * t);
    return r;
}

std::string Signed(int v) {
    if (v > 0) return "+" + std::to_string(v);
    return std::to_string(v);
}

ShotMode ParseShot(int argc, char** argv) {
    ShotMode m;
    m.on = false;
    m.frame = 0;
    if (argc >= 4 && std::string(argv[1]) == "--shot") {
        m.on = true;
        m.scene = argv[2];
        m.file = argv[3];
    }
    return m;
}

std::string DataDirFromArgs(int argc, char** argv) {
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        if (a == "de" || a == "--de") {
            return "data/de";
        }
    }
    return "data/jp";
}
