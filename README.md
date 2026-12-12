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

## 圖形介面（手機 App 風，選用）

圖形介面用 C++ 圖形函式庫 raylib，超出講義範圍，所以獨立放在 `demo/` 資料夾。它直接沿用 `include/`、`src/` 的遊戲類別和 `data/` 的題庫，只多了畫面和輸入；不裝 raylib 也不影響終端機版的 `make`。

1. 安裝 raylib（只要做一次）：
   - macOS：`brew install raylib`
   - Windows：裝 raylib 官方安裝包（w64devkit），預設路徑是 `C:/raylib/raylib/src`。**目前還沒在 Windows 上測過。**
2. 在專案根目錄編譯並執行：

```bash
make -C demo
./demo/ui_phone
```

   想直接從德文開始：`./demo/ui_phone de`。

操作方式：
- 滑鼠點按鈕，或用鍵盤：1–4 回應，5 查字典，6 提示，Enter 下一步
- 標題畫面按 L 切換日本語／Deutsch，按 C 讀取存檔
- 內容太長時，用滑鼠滾輪捲動
- Esc 不會關掉遊戲，要離開請按視窗的關閉鈕

啟動時出現 `WARNING: FONT: ... [726/728]` 是正常的，字型少了兩個罕用符號，不影響顯示。

## 檔案結構

```
include/   各類別的 header
src/       各類別的實作
main.cpp   只放 main()
data/jp/   日文題庫：comments.json（留言題目）、vocab.json（用語字典）、save.txt（存檔，自動產生）
data/de/   德文題庫，檔案結構和欄位跟 data/jp/ 一樣（外語欄位結尾 _ja 換成 _de）
docs/      architecture.html（分層架構圖）
demo/      圖形介面（raylib）：GuiGame（共用遊戲邏輯層）、UiCommon、phone_main.cpp、screenshots/
```

程式裡的 `TODO（名字）` 標出每個人負責的部分。

## 語法範圍

只用課堂（PD_01–PD_14）教過的語法：

- 用固定大小的陣列加計數器，不用 `vector`
- 子類別物件用 `new` 建立、在解構子 `delete`，不用 `unique_ptr`
- 讀檔失敗用回傳值（`bool` / `-1`）表示，不用 `try` / `catch`
- 不用 `template`、`enum`（回應種類用 `Constants.h` 的整數常數）
- 讀玩家輸入用 `getline` 讀整行再自己檢查，不用 `cin.clear()`／`cin.ignore()`

講義沒教、但技術上必須保留的三樣（理由見 `docs/code-walkthrough.md` 第 7 節）：virtual 解構子、header guard、前置宣告 `class Game;`。

## 文件

- `docs/code-walkthrough.md`：程式碼導讀與問答演練
- `docs/report-system-design.md`：書面報告系統設計章節初稿
- `docs/presentation-outline.md`：影片與簡報大綱

## 分工流程

1. 從 `main` 開新分支：`git switch -c feature/xxx`
2. 寫程式、編譯通過後 commit
3. `git push -u origin feature/xxx`，到 GitHub 開 Pull Request
4. 至少一位組員看過再 merge 進 `main`
