#include "Game.h"

#include <iostream>
#include <string>

int main() {
    std::cout << "請輸入小編的名字：";
    std::string name;
    std::getline(std::cin, name);
    if (name == "") {
        name = "小編";
    }

    // 選題庫語言：日文在 data/jp/，德文在 data/de/
    std::cout << "選擇留言語言：1. 日文  2. 德文\n> ";
    std::string lang;
    std::getline(std::cin, lang);
    std::string dataDir = "data/jp";
    if (lang == "2") {
        dataDir = "data/de";
    }

    Game game(name);
    if (!game.loadData(dataDir)) {
        std::cout << "請確認是在專案根目錄執行（data/ 資料夾要在旁邊）。\n";
        return 1;
    }
    game.run();
    return 0;
}
