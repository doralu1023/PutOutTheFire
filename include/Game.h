#ifndef GAME_H
#define GAME_H

#include "Company.h"
#include "Constants.h"
#include "DataLoader.h"
#include "Enemy.h"
#include "HintProvider.h"
#include "Item.h"
#include "Player.h"
#include "Question.h"

#include <string>

// 遊戲流程，沿用題目提供的 Game。
// 必要修改：題目用 std::vector<Enemy>，但課堂沒教 vector，而且直接存物件會讓
// Troll 被切成 Enemy，多型失效（PD_14 的 Character c[3]; // error! Why?）。
// 改用 PD_14 Team 範例的寫法：父類別指標陣列加計數器，用 new 建立子類別物件，
// 在解構子裡逐一 delete。
class Game {
private:
    SocialEditor player;

    Commenter* commenters[MAX_COMMENTERS_PER_DAY];   // 當天的網友
    int commenterCount;

    Company company;

    Question questions[MAX_QUESTIONS];               // 題庫
    int questionCount;
    bool asked[MAX_QUESTIONS];                       // asked[i]：第 i 題這場遊戲出過了沒（跨天不重複）

    VocabCard* vocab[MAX_VOCAB];                     // 用語字典
    int vocabCount;

    LocalHint hintProvider;
    DataLoader loader;
    int day;
    std::string country;        // 公司在哪個國家，依題庫語言決定（"日本" / "德國"）
    std::string praise;         // 神小編結局時網友的稱讚，用題庫的語言
    std::string savePath;       // 存檔位置，跟題庫放同一個資料夾
    const Question* currentQuestion;                 // 正在處理的題目，給道具使用

public:
    Game(const std::string& playerName);
    ~Game();   // delete 所有網友與用語卡

    // 讀取 dataDir/comments.json 與 dataDir/vocab.json；失敗時印出路徑並回傳 false
    bool loadData(const std::string& dataDir);

    // 主選單 → 新遊戲／讀檔 → 每日流程 → 結局
    void run();

    // 網友已滿時回傳 false，呼叫者要自己 delete
    bool addCommenter(Commenter* c);

    bool saveGame(const std::string& path) const;
    bool loadGame(const std::string& path);

    // 給 Item::use() 使用
    const Question* getCurrentQuestion() const { return currentQuestion; }
    const HintProvider& getHintProvider() const { return hintProvider; }
    VocabCard* findVocab(const std::string& term) const;   // 找不到回傳 nullptr
    SocialEditor& getPlayer() { return player; }
    Company& getCompany() { return company; }

private:
    void playDay();
    void spawnCommenters();                 // 從題庫隨機抽 COMMENTS_PER_DAY 題（盡量不重複、前幾天較簡單），呼叫 createCommenter()
    void clearCommenters();                 // delete 當天所有網友
    StatDelta handleComment(Commenter& c);  // 一則留言的完整互動，回傳這則造成的變化
    int askNumber(int min, int max) const;  // 讀 min–max 的整數，不合法就重問
    StatDelta replyQuestion(const Question& q);   // 回覆：答題
    // 印出小編的回覆和網友的反應（外語原文加中文翻譯）
    void printExchange(const std::string& reply, const std::string& replyZh,
                       const std::string& netizen, const std::string& netizenZh) const;
    void lookUpVocab(const Question& q);    // 查字典（花 1 點）
    void chooseItem();                      // 用道具
    const Question* findQuestion(int id) const;
    void printDailyReport(const StatDelta& total) const;
    bool isGameOver() const;
    void showEnding() const;
    void reviewNotebook() const;            // 結局後複習錯題
};

#endif
