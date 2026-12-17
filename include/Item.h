#ifndef ITEM_H
#define ITEM_H

#include <string>

// Game.h 會 include Item.h，這裡不能反過來 include Game.h（會互相 include）。
// use() 只用到 Game& 參考，所以先宣告「有 Game 這個類別」就夠了。
class Game;

// 所有可以取得、使用的物品。沿用題目提供的 Item。
// 修改：改成抽象類別，加上 virtual use(Game&)，讓不同物品各自決定效果。
class Item {
private:
    std::string name;

public:
    Item(const std::string& n) : name(n) {}
    virtual ~Item() {}

    std::string getName() const { return name; }

    virtual void use(Game& game) = 0;
};

// 用語卡：查字典時翻開，顯示用語意思。資料來自 vocab.json，一筆一張卡。
class VocabCard : public Item {
private:
    std::string term;       // 用語，對應題目的 keyword
    std::string reading;    // 讀音（日文平假名；德文留空）
    std::string meaning;    // 中文意思
    std::string example;    // 外語例句
    std::string exampleZh;  // 例句翻譯

public:
    VocabCard() : Item("用語卡") {}   // 空白卡，建立 VocabCard 陣列時需要
    VocabCard(const std::string& term, const std::string& reading,
              const std::string& meaning, const std::string& example,
              const std::string& exampleZh);

    std::string getTerm() const { return term; }
    std::string getReading() const { return reading; }
    std::string getMeaning() const { return meaning; }
    std::string getExample() const { return example; }
    std::string getExampleZh() const { return exampleZh; }

    // 印出用語、讀音、意思和例句
    void use(Game& game);
};

// 提示卡：消耗品，對目前的題目呼叫 HintProvider 取得提示
class HintCard : public Item {
public:
    HintCard();

    void use(Game& game);
};

#endif
