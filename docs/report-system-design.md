# 書面報告：系統設計章節（初稿，朵拉）

> 報告總長 ≤ 8 頁，這一章建議控制在 3 頁內。首頁記得寫組別編號。
> 標「（待補）」的地方要等組員或實際截圖。

## 1. 遊戲簡介

玩家扮演日本（或德國）公司的社群小編，連續 5 天處理網友留言。每則留言來自四種網友之一：真心稱讚的 Fan、反諷的 Troll、玩梗的 Memer、炎上引爆者 Flamer。玩家要讀懂留言裡的網路用語，選擇按讚、回覆、忽略或道歉。

- 判斷正確，公司形象上升；判斷錯誤，形象下降，題目記進錯題本。
- 形象歸零，公司炎上倒閉；小編精神力歸零，小編崩潰離職；撐過 5 天就過關。
- 遊戲結束後，可以複習錯題本裡答錯的題目。

（待補：遊戲畫面截圖 1–2 張）

## 2. 系統架構

程式分成三層：

| 層 | 類別 | 職責 |
|---|---|---|
| 流程 | `Game` | 每日流程、讀玩家輸入、日報與結局 |
| 角色與道具 | `SocialEditor`、`Commenter` 與四種網友、`Item`、`HintProvider` | 遊戲規則：誰對誰做了什麼、造成什麼變化 |
| 資料 | `Question`、`Company`、`StatDelta`、`Notebook`、`DataLoader` | 題目資料、公司數值、錯題、檔案讀寫 |

`main()` 單獨放在 `main.cpp`，每個類別各有 `.h` 和 `.cpp`，用 Makefile 一起編譯。

（待補：放 `docs/architecture.html` 的類別圖截圖）

### 2.1 類別繼承

沿用題目提供的 `Character`、`Player`、`Enemy`、`Item`、`Game`，在下面延伸：

- `Character` → `Player` → `SocialEditor`：小編。`health` 代表精神力。
- `Character` → `Enemy` → `Commenter`（抽象）→ `Fan` / `Troll` / `Memer` / `Flamer`：網友。`health` 代表炎上值。
- `Item`（抽象）→ `VocabCard`、`HintCard`
- `HintProvider`（抽象）→ `LocalHint`

### 2.2 對題目程式碼的修改

1. `Character`、`Item` 加上 virtual 解構子；`Item` 加上純虛擬函式 `use(Game&)`，改成抽象類別。
2. `Player` 的 `level`、`experience` 從 private 改成 protected，讓子類別可以使用。
3. `Game` 原本用 `std::vector<Enemy>` 直接存物件，會發生物件切割，`Troll` 被切成 `Enemy` 後，多型就失效了。改成父類別指標陣列 `Commenter* commenters[]` 加計數器，用 `new` 建立子類別物件，在每天結束時 `delete`。

### 2.3 語法範圍

只使用講義 PD_01–PD_14 教過的語法：

- 用固定大小陣列加計數器取代 `vector`。
- 用整數常數取代 `enum`（PD_10 說明不教）。
- 讀檔失敗用回傳值表示，取代例外處理。

## 3. 指定技能

| 技能 | 用在哪裡 | 為什麼必要 |
|---|---|---|
| Inheritance | 四種網友繼承 `Commenter`；道具、提示策略的子類別 | 四種網友共用題目資料與留言攻擊，只有判定邏輯不同 |
| Polymorphism | `Commenter*` 陣列呼叫 `evaluate()`；`Item*` 陣列呼叫 `use()` | `Game` 不用判斷網友類型；新增網友不用改 `Game` |
| Operator Overloading | `StatDelta` 的 `+`、`+=`、`==`、`<<`；`Company += StatDelta` | 一次回應同時改三個數值，一行就能套用與累加 |
| File I/O | `ifstream` 讀 `comments.json`、`vocab.json`；`ofstream` 存檔 | 題庫與程式分離；可切換日文／德文題庫；可存讀檔 |

## 4. Pseudocode

### 4.1 主流程

```
main:
    讀玩家名字、選擇語言
    game.loadData(資料夾)；失敗就提示路徑並結束
    game.run()

Game::run:
    選擇新遊戲或讀檔（讀檔失敗改開新遊戲）
    送 2 張提示卡
    while 沒有遊戲結束:
        playDay()
        day ← day + 1
        自動存檔
    顯示結局，複習錯題本
```

### 4.2 一天

```
Game::playDay:
    時間點數重設為 3
    從題庫隨機抽 4 題（不重複），每題用 createCommenter 建立對應的網友
    total ← StatDelta(0, 0, 0)
    for 每個網友 c:
        total += handleComment(c)
    印出日報（total、公司現況、精神力）
    delete 當天所有網友
```

### 4.3 一則留言

```
Game::handleComment(c):
    c.attack(小編)                         // 顯示留言，精神力 − 3 × 難度
    重複直到玩家選了 1–4:
        5 → 花 1 點查字典
        6 → 使用道具（提示卡）
    if 回覆:
        顯示題目與四個選項
        if 答對: d ← 形象 +2，精神力 +5
        else:    d ← 形象 −1，記入錯題本
    else:
        d ← c.evaluate(行動)               // 多型，依網友類型判定
        if d.形象 < 0: 記入錯題本
    if d.形象 > 0: 網友炎上值歸零
    company += d
    return d
```

### 4.4 讀題庫

```
DataLoader::loadQuestions(path):
    開檔失敗 → return −1
    count ← 0
    for 每一行（去掉前後空白）:
        "{"        → 開始新的一題
        "}" 或 "}," → count ← count + 1
        "key": value → 去掉引號與逗號，依 key 呼叫對應的 setter
    return count
```

## 5. 數值設計

- 按讚、道歉、忽略的形象分照下表；回覆答對 +2、答錯 −1，四種網友都一樣。
- 粉絲變化 = 形象 × 50，士氣變化 = 形象 × 2。
- 每則留言扣精神力 3 × 難度，答對回 5。

| 網友 | 按讚 | 道歉 | 忽略 |
|---|---|---|---|
| Fan | +1 | −1 | 0 |
| Troll | −2 | 0 | +2 |
| Memer | +2 | −2 | −1 |
| Flamer | −1 | +3 | −1 |

所有數值都集中在 `Constants.h`，調整平衡只要改這個檔案。

## 6. 延伸功能

- **新增網友類型**：新增一個 `Commenter` 子類別，再在 `createCommenter()` 加一行，`Game` 不用改。
- **AI 提示**：新增 `HintProvider` 的子類別，例如串接 API 的 `ClaudeHint`。
- **圖形介面**：已完成 raylib 手機風原型。遊戲邏輯類別全部沿用，流程改成狀態機。

## 7. 分工（待組員確認）

| 成員 | 程式 | 非程式 |
|---|---|---|
| 朵拉 | 類別架構、Character 繼承體系、四種網友 `evaluate()`、Game 流程、運算子多載、整合 | 本章 |
| 莉莉 | 題庫與用語字典、DataLoader、Question、VocabCard、Notebook、LocalHint | （待補） |
| 蒂芬妮 | 遊玩測試與數值平衡 | 簡報、影片、報告彙整、家長展示 |

## 8. 心得（每人各寫一段，待補）
