#ifndef DATA_LOADER_H
#define DATA_LOADER_H

#include "Company.h"
#include "Item.h"
#include "Notebook.h"
#include "Question.h"

#include <string>

// 所有檔案讀寫都在這裡（File I/O）。讀檔失敗用回傳值表示，不丟例外。
class DataLoader {
public:
    // 讀 comments.json（莉莉定的格式），把題目依序填進 questions[0..]。
    // 回傳讀到幾題；開檔失敗回傳 -1；最多讀 maxCount 題。
    int loadQuestions(const std::string& path, Question questions[], int maxCount);

    // 讀 vocab.json，每一筆 { ... } 用 new 建立一張 VocabCard 放進 cards[0..]。
    // 回傳讀到幾筆；開檔失敗回傳 -1。建立的物件由呼叫者負責 delete。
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
};

#endif
