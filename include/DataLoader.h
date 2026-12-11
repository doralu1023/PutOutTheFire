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
    // 讀 comments.json，把題目依序填進 questions[0..]。
    // 回傳讀到幾題；開檔失敗回傳 -1；最多讀 maxCount 題。
    int loadQuestions(const std::string& path, Question questions[], int maxCount);

    // 讀 vocab.txt（每行：用語|意思），用 new 建立 VocabCard 放進 cards[0..]。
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
    // 依 key 把 value 填進題目對應的欄位
    void setField(Question& q, const std::string& key, const std::string& value) const;
};

#endif
