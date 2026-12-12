#ifndef GAME_EXCEPTION_H
#define GAME_EXCEPTION_H

#include <stdexcept>
#include <string>

// 自訂例外類別（Exception Handling，PD_15）。
// 繼承標準的 runtime_error，所以 catch 到之後可以用 what() 取出錯誤訊息。
// （講義 p.52 用 exception(msg.c_str())，那個建構子只有 Visual Studio 有，
//   runtime_error 則每個編譯器都能直接傳字串。）

// 題庫或字典檔有問題：開不了檔、欄位不合法、題數超過上限等。
// 由 DataLoader 丟出，Game::loadData() 接住並印出原因。
class DataError : public std::runtime_error {
public:
    DataError(const std::string& msg)
      : std::runtime_error(msg) {}
};

// 玩家的輸入結束了（例如按 Ctrl+D，或用檔案餵輸入讀到結尾）。
// 由 Game::askNumber() 丟出，main() 接住後正常結束，Game 的解構子會照常執行。
class InputEnded : public std::runtime_error {
public:
    InputEnded()
      : std::runtime_error("輸入結束") {}
};

#endif
