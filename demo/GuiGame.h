#ifndef GUI_GAME_H
#define GUI_GAME_H

#include "Company.h"
#include "Constants.h"
#include "DataLoader.h"
#include "Enemy.h"
#include "HintProvider.h"
#include "Item.h"
#include "Player.h"
#include "Question.h"

#include <string>

// 畫面狀態。終端機版是「一路往下跑、遇到 cin 就停」，
// 圖形介面每秒要畫 60 次，所以改成「現在在哪個畫面」＋「按了按鈕就換畫面」。
const int SCREEN_TITLE = 0;      // 標題
const int SCREEN_COMMENT = 1;    // 看留言、選回應
const int SCREEN_QUESTION = 2;   // 回覆：答題
const int SCREEN_RESULT = 3;     // 這則的結果
const int SCREEN_REPORT = 4;     // 當天日報
const int SCREEN_ENDING = 5;     // 結局

const int ENDING_BANKRUPT = 0;   // 炎上倒閉
const int ENDING_BURNOUT = 1;    // 小編崩潰
const int ENDING_GREAT = 2;      // 神小編
const int ENDING_SURVIVED = 3;   // 撐過來了

const int MAX_HISTORY = TOTAL_DAYS * COMMENTS_PER_DAY + 1;

// 三款 UI 共用的遊戲邏輯，不含任何畫面程式碼，也不用 cin / cout。
// 重用原本的類別：Question、Commenter（多型 evaluate）、Company（+=）、
// SocialEditor（精神力、時間點數、錯題本）、DataLoader、VocabCard、LocalHint。
class GuiGame {
public:
    GuiGame();
    ~GuiGame();

    // 依序試 dataDir、../dataDir；成功回傳 true
    bool loadData(const std::string& dataDir);
    std::string getLoadError() const { return loadError; }
    bool isGerman() const;            // 目前是不是德文題庫（data/de）

    void newGame();
    bool continueGame();          // 讀存檔；沒有存檔回傳 false
    bool hasSave() const;
    void setSaveName(const std::string& name) { saveName = name; }   // 截圖模式用另一個檔名，不蓋掉真的存檔

    // ---------- 玩家操作（UI 按鈕呼叫）----------
    void chooseAction(int action);   // 按讚／忽略／道歉 → 結果；回覆 → 答題
    void answer(int choice);         // 1–4
    bool lookUp();                   // 查字典，花時間點數；結果在 getLookupText()
    bool useHint();                  // 用提示卡；結果在 getHintText()
    void next();                     // 結果 → 下一則／日報；日報 → 下一天／結局
    void backToTitle();

    // ---------- 給 UI 讀的狀態 ----------
    int getScreen() const { return screen; }
    int getDay() const { return day > TOTAL_DAYS ? TOTAL_DAYS : day; }
    int getCommentIndex() const { return current; }      // 0 起算
    int getCommentTotal() const { return commenterCount; }
    const Commenter* getCommenter() const;
    const Question* getQuestion() const;
    const Company& getCompany() const { return company; }
    int getStamina() const { return player.getHealth(); }
    int getActionPoints() const { return player.getActionPoints(); }
    int getHintCards() const { return hintCards; }
    const Notebook& getNotebook() const { return player.getNotebook(); }
    const Question* findQuestion(int id) const;

    std::string getLookupText() const { return lookupText; }
    std::string getHintText() const { return hintText; }

    int getLastAction() const { return lastAction; }
    int getLastChoice() const { return lastChoice; }
    bool wasCorrect() const { return lastCorrect; }
    StatDelta getLastDelta() const { return lastDelta; }
    int getLastStress() const { return lastStress; }
    StatDelta getDayTotal() const { return dayTotal; }
    int getEnding() const;

    // 每處理完一則就記一筆形象，給報表畫折線圖
    int getHistoryCount() const { return historyCount; }
    int getHistory(int i) const { return reputationHistory[i]; }

    // 所有可能顯示的文字（題庫＋字典），UI 用來決定字型要載入哪些字
    std::string collectText() const;
    // 日文和德文題庫的文字都收集起來（字型要兩種都能顯示），最後載入 startDir
    std::string collectAllLanguages(const std::string& startDir);
    // 日文 ↔ 德文；回到標題畫面
    bool switchLanguage();

    // "fan" → "真心粉絲" 這類顯示名稱
    static std::string typeLabel(const std::string& type);

private:
    SocialEditor player;
    Company company;
    Commenter* commenters[MAX_COMMENTERS_PER_DAY];
    int commenterCount;
    Question questions[MAX_QUESTIONS];
    int questionCount;
    bool asked[MAX_QUESTIONS];   // asked[i]：第 i 題這場遊戲出過了沒（跨天不重複），newGame() 清空
    VocabCard* vocab[MAX_VOCAB];
    int vocabCount;
    DataLoader loader;
    LocalHint hintProvider;
    std::string dataDir;
    std::string loadError;
    std::string saveName;

    int screen;
    int day;
    int current;
    int hintCards;
    std::string lookupText;
    std::string hintText;
    int lastAction;
    int lastChoice;
    bool lastCorrect;
    StatDelta lastDelta;
    int lastStress;
    StatDelta dayTotal;
    int reputationHistory[MAX_HISTORY];
    int historyCount;

    void startDay();
    void showComment();          // 進入一則留言：扣精神力、清掉上一則的提示
    void finishComment(const StatDelta& d);
    void clearCommenters();
    bool isOver() const;
    std::string savePath() const;
};

#endif
