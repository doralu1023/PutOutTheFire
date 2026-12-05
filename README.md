# PutOutTheFire｜社群小編炎上危機

程式設計（115-1）期末專案。玩家扮演日本公司的社群小編，讀懂網友留言裡的網路用語，判斷是稱讚、反諷、玩梗還是炎上前兆，再選擇回應。撐過 5 天就過關。

## 編譯與執行

需要 g++（C++11 以上）。

macOS / Linux（或 Windows 有裝 make）：

```bash
make
./putoutthefire
```

沒有 make 時：

```bash
g++ -std=c++11 -Wall -Iinclude main.cpp src/*.cpp -o putoutthefire
```

Windows 終端機要先執行 `chcp 65001` 切成 UTF-8，日文才不會變亂碼。

## 檔案結構

```
include/   各類別的 header
src/       各類別的實作
main.cpp   只放 main()
data/      comments.json（留言題庫）、vocab.txt（用語字典）
docs/      architecture.html（分層架構圖）
```

程式裡的 `TODO（名字）` 標出每個人負責的部分。

## 語法範圍

只用課堂（PD_01–PD_14）教過的語法：

- 用固定大小的陣列加計數器，不用 `vector`
- 子類別物件用 `new` 建立、在解構子 `delete`，不用 `unique_ptr`
- 讀檔失敗用回傳值（`bool` / `-1`）表示，不用 `try` / `catch`
- 不用 `template`、`enum`（回應種類用 `Constants.h` 的整數常數）

## 分工流程

1. 從 `main` 開新分支：`git switch -c feature/xxx`
2. 寫程式、編譯通過後 commit
3. `git push -u origin feature/xxx`，到 GitHub 開 Pull Request
4. 至少一位組員看過再 merge 進 `main`
