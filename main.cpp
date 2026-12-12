#include "Game.h"
#include "GameException.h"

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
        return 1;   // 錯誤原因 loadData() 已經印出來了
    }
    // askNumber() 讀不到輸入時會丟出 InputEnded，一路傳回這裡。
    // game 宣告在 try 外面，接住後離開 main 時它的解構子才會 delete 網友和道具。
    try {
        game.run();
    }
    catch (InputEnded& e) {
        std::cout << "\n" << e.what() << "，離開遊戲。\n";
    }
    return 0;
}
