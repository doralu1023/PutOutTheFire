#ifndef DATA_LOADER_H
#define DATA_LOADER_H

#include "Company.h"
#include "Item.h"
#include "Notebook.h"
#include "Question.h"

#include <string>

// 所有檔案讀寫都在這裡（File I/O）。
// 題庫、字典讀不進來時丟出 DataError（見 GameException.h），訊息寫清楚哪個檔、哪一題出錯；
// 存檔不存在是正常情況（第一次玩），所以 loadGame / saveGame 仍用 bool 回傳。
class DataLoader {
public:
    // 讀 comments.json（莉莉定的格式），把題目依序填進 questions[0..]。
    // 回傳讀到幾題。
    // 會丟出 DataError：開不了檔、id 重複、type 不是四種網友、answer 不在 1–4、
    //                    題目超過 maxCount 題、一題都沒有。
    int loadQuestions(const std::string& path, Question questions[], int maxCount);

    // 讀 vocab.json，每一筆 { ... } 用 new 建立一張 VocabCard 放進 cards[0..]。
    // 回傳讀到幾筆。建立的物件由呼叫者負責 delete。
    // 會丟出 DataError：開不了檔、用語超過 maxCount 筆。丟出前會先 delete 已經建立的卡片。
    int loadVocab(const std::string& path, VocabCard* cards[], int maxCount);

    // 存檔：天數、公司三個數值、錯題本。開檔失敗回傳 false。
    bool saveGame(const std::string& path, int day,
                  const Company& company, const Notebook& notebook) const;

    // 讀回 saveGame() 寫的格式。開檔失敗或格式錯誤回傳 false。
    bool loadGame(const std::string& path, int& day,
                  Company& company, Notebook& notebook);

private:
    // 去掉字串前後的空白、tab、\r
    std::string trim(const std::string& s) const;
    // 從一行 "key": value 切出 key 和 value（去掉引號、逗號，\n 換成真的換行）。
    // 這行不是 key/value 格式就回傳 false。
    bool splitKeyValue(const std::string& line, std::string& key, std::string& value) const;
    // 把 \n、\"、\\ 這些跳脫字元換回原本的字元
    std::string unescape(const std::string& s) const;
    // 從 "Q01" 這種 id 取出數字部分（1）
    int digitsOf(const std::string& s) const;
    // 轉成小寫，讓 "Fan" 和 "fan" 都認得
    std::string toLower(const std::string& s) const;
    // 依 key 把 value 填進題目對應的欄位
    void setField(Question& q, const std::string& key, const std::string& value) const;
    // 組出「檔名 第 n 行」
    std::string lineInfo(const std::string& path, int lineNo) const;
    // 檢查一題讀完的題目是否合法，不合法就丟出 DataError。
    // where 是「檔名 第幾行」，放進錯誤訊息方便找到是哪一題。
    void checkQuestion(const Question& q, const std::string& where) const;
};

#endif
