#include "Item.h"
#include "Game.h"

#include <iostream>

// ---------- VocabCard ----------

VocabCard::VocabCard(const std::string& term, const std::string& meaning)
  : Item("用語卡：" + term), term(term), meaning(meaning) {}

void VocabCard::use(Game& game) {
    (void)game;   // 用語卡用不到 game，這行避免編譯器警告
    // TODO（莉莉）：決定顯示格式
    std::cout << "【" << term << "】" << meaning << '\n';
}

// ---------- HintCard ----------

HintCard::HintCard()
  : Item("提示卡") {}

void HintCard::use(Game& game) {
    const Question* q = game.getCurrentQuestion();
    if (q == nullptr) {
        std::cout << "現在沒有要回覆的留言，提示卡沒有作用。\n";
        return;
    }
    std::cout << "提示：" << game.getHintProvider().getHint(*q) << '\n';
}
