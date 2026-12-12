#include "Item.h"
#include "Game.h"

#include <iostream>

// ---------- VocabCard ----------

VocabCard::VocabCard(const std::string& term, const std::string& reading,
                     const std::string& meaning, const std::string& example,
                     const std::string& exampleZh)
  : Item("用語卡：" + term), term(term), reading(reading), meaning(meaning),
    example(example), exampleZh(exampleZh) {}

void VocabCard::use(Game& game) {
    (void)game;   // 用語卡用不到 game，這行避免編譯器警告
    std::cout << "【" << term << "】";
    if (reading != "") {
        std::cout << "（" << reading << "）";
    }
    std::cout << meaning << '\n';
    if (example != "") {
        std::cout << "  例：" << example << '\n'
                  << "      " << exampleZh << '\n';
    }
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
