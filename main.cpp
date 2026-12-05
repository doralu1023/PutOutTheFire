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

    Game game(name);
    if (!game.loadData("data")) {
        std::cout << "請確認是在專案根目錄執行（data/ 資料夾要在旁邊）。\n";
        return 1;
    }
    game.run();
    return 0;
}
