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

// 用語卡：查字典時翻開，顯示用語意思。vocab.txt 一行格式：用語|意思
class VocabCard : public Item {
private:
    std::string term;
    std::string meaning;

public:
    VocabCard(const std::string& term, const std::string& meaning);

    std::string getTerm() const { return term; }
    std::string getMeaning() const { return meaning; }

    // 印出用語與意思
    void use(Game& game);
};

// 提示卡：消耗品，對目前的題目呼叫 HintProvider 取得提示
class HintCard : public Item {
public:
    HintCard();

    void use(Game& game);
};

#endif
