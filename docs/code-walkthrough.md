# PutOutTheFire 程式碼導讀（上台與問答用）

這份文件的目標：讀完後，你能在不看程式的情況下講清楚
1. 整個系統怎麼運作（30 秒版、3 分鐘版）
2. 四個指定技能各用在哪、為什麼一定要用
3. 任意一個函式在做什麼、被誰呼叫
4. 助教可能問的設計理由與延伸功能做法

建議讀法：邊讀邊打開對應的檔案。每一節最後有「自己講一次」的練習，講得出來才算會。

---

## 1. 30 秒版本（背起來）

> 玩家扮演日本（或德國）公司的社群小編，每天要處理 4 則網友留言。每則留言背後是四種網友之一：真心稱讚的 Fan、反諷的 Troll、玩梗的 Memer、炎上引爆者 Flamer。玩家可以按讚、回覆（答一題用語題）、忽略或道歉，判斷對了公司形象上升，錯了就下降。形象歸零就倒閉，小編精神力歸零就崩潰，撐過 5 天過關。
>
> 程式上，四種網友都繼承 `Commenter`，各自覆寫 `evaluate()`，`Game` 只拿 `Commenter*` 呼叫，不用判斷是哪種網友，這是**多型**；數值變化用 `StatDelta` 和 `Company +=` 的**運算子多載**合併；題庫和存檔用 **File I/O** 讀寫。

---

## 2. 檔案地圖

| 檔案 | 一句話 | 負責 |
|---|---|---|
| `main.cpp` | 只放 `main()`：問名字、選語言、建立 `Game`、呼叫 `run()` | 朵拉 |
| `Constants.h/.cpp` | 所有數值規則與上限（整數常數），`actionName()` 把回應編號轉成中文 | 朵拉 |
| `Character.h/.cpp` | 題目給的抽象基礎類別：`name`、`health`、純虛擬 `attack()` | 題目＋朵拉 |
| `Player.h/.cpp` | `Player` → `SocialEditor`（小編）：精神力、時間點數、錯題本、道具陣列 | 朵拉 |
| `Enemy.h/.cpp` | `Enemy` → `Commenter`（抽象）→ `Fan` / `Troll` / `Memer` / `Flamer`；`createCommenter()` | 朵拉 |
| `Company.h/.cpp` | `StatDelta`（一次變化）與 `Company`（公司狀態），運算子多載都在這 | 朵拉 |
| `Question.h/.cpp` | 一題留言題的所有資料、`checkAnswer()` | 莉莉 |
| `DataLoader.h/.cpp` | 讀 `comments.json`、`vocab.json`，存讀檔 | 莉莉 |
| `Item.h/.cpp` | `Item`（抽象）→ `VocabCard`（用語卡）、`HintCard`（提示卡） | 莉莉 |
| `Notebook.h/.cpp` | 錯題本，只存答錯題目的 id | 莉莉 |
| `HintProvider.h/.cpp` | 提示策略（抽象）→ `LocalHint`（用題庫的 hint 欄位） | 莉莉 |
| `Game.h/.cpp` | 遊戲主流程：每天抽題、處理留言、日報、結局 | 朵拉 |

**自己講一次**：不看表，說出 `Enemy.h` 裡有哪些類別、誰繼承誰。

---

## 3. 類別繼承圖

```
Character（抽象）           name, health, virtual attack() = 0
├── Player                   level, experience
│   └── SocialEditor         小編：action, actionPoints, Notebook, Item* items[]
└── Enemy
    └── Commenter（抽象）    Question question, virtual evaluate() = 0
        ├── Fan
        ├── Troll
        ├── Memer
        └── Flamer

Item（抽象）                 virtual use(Game&) = 0
├── VocabCard
└── HintCard

HintProvider（抽象）         virtual getHint(const Question&) = 0
└── LocalHint
```

`health` 這個欄位在不同角色有不同意思：小編是**精神力**，網友是**炎上值**。這是沿用題目 `Character` 的做法，不用另外加欄位。

---

## 4. 一則留言的完整流程（最常被問）

```
Game::playDay()
 ├─ player.resetActionPoints(3)
 ├─ spawnCommenters()                  從題庫隨機抽 4 題
 │    └─ createCommenter(questions[k])   依 type 字串 new Fan/Troll/Memer/Flamer
 │         └─ addCommenter(c)              存進 Commenter* commenters[]
 ├─ for 每個網友：total += handleComment(*commenters[i])
 │    ├─ c.attack(player)              顯示貼文和留言，扣小編精神力（3 × 難度）
 │    ├─ 迴圈：askNumber(1, 6)
 │    │    ├─ 5 → lookUpVocab()        花 1 點，找到 VocabCard 呼叫 use()
 │    │    ├─ 6 → chooseItem()         player.useItem() → 道具的 use()（多型）
 │    │    └─ 1–4 → 決定回應，離開迴圈
 │    ├─ 回覆（2）→ replyQuestion()    顯示題目四選項 → q.checkAnswer(choice)
 │    │                                 答對 makeDelta(+2)，答錯 makeDelta(-1) 並記錯題本
 │    ├─ 其他 → c.evaluate(action)     ★多型：Game 不知道 c 是哪種網友
 │    ├─ 形象上升 → player.attack(c)   網友炎上值歸零
 │    └─ company += d                  ★運算子多載
 ├─ printDailyReport(total)            total 是用 += 累加出來的
 └─ clearCommenters()                  delete 當天所有網友
```

**自己講一次**：從玩家按下「1. 按讚」開始，講到公司形象改變為止，經過哪些函式。

---

## 5. 四個指定技能

### 5.1 Inheritance（繼承）

- **用在哪**：`Character → Player → SocialEditor`、`Character → Enemy → Commenter → 四種網友`、`Item → VocabCard / HintCard`、`HintProvider → LocalHint`。
- **為什麼必要**：四種網友有完全一樣的資料（一題 `Question`、炎上值、名字）和一樣的 `attack()`（顯示留言、扣精神力），只有「對回應的判定」不同。共用的部分寫在 `Commenter` 一次，子類別只寫不一樣的 `evaluate()`。
- **程式重點**：子類別建構子用初始化列表呼叫父類別建構子：
  ```cpp
  Fan::Fan(const Question& q) : Commenter(q, 20) {}
  Commenter::Commenter(const Question& q, int flame)
    : Enemy(q.getType(), flame), question(q) {}
  ```
  不同網友的初始炎上值不同：Fan 20、Memer 30、Troll 50、Flamer 80。
- **protected**：`Player` 的 `level`、`experience` 從題目的 private 改成 protected，子類別 `SocialEditor` 才能用。

### 5.2 Polymorphism（多型）

- **用在哪**：
  1. `Commenter* commenters[]` 呼叫 `evaluate()` 和 `attack()`
  2. `Item* items[]` 呼叫 `use()`
  3. `HintProvider` 的 `getHint()`
- **為什麼必要**：`handleComment()` 裡只有一行 `d = c.evaluate(action);`。如果不用多型，就要寫：
  ```cpp
  if (type == "fan") { ... } else if (type == "troll") { ... } ...
  ```
  每加一種網友就要改 `Game`。用多型之後，加新網友只要新增一個子類別和 `createCommenter()` 的一行。
- **必要修改：物件切割（slicing）**：題目給的 `Game` 用 `std::vector<Enemy>` 直接存物件。把 `Troll` 放進 `Enemy` 陣列時，只會複製 `Enemy` 那一部分，`Troll` 的 `evaluate()` 就不見了（PD_14 的 `Character c[3]; // error! Why?`）。所以改成 PD_14 Team 範例的寫法：**父類別指標陣列＋計數器**，用 `new` 建立子類別物件。
- **virtual 解構子**：`Character`、`Item`、`HintProvider` 都有 `virtual ~X() {}`。用 `delete commenters[i]` 刪除時，指標型別是 `Commenter*`，沒有 virtual 解構子就只會呼叫父類別的解構子。
- **純虛擬函式**：`Commenter::evaluate() = 0` 讓 `Commenter` 變成抽象類別，不能直接 `new Commenter(...)`，一定要選一種網友。

### 5.3 Operator Overloading（運算子多載）

- **用在哪**（`Company.h/.cpp`）：
  - `StatDelta operator+(const StatDelta&) const`：兩個變化相加，回傳新的 `StatDelta`
  - `StatDelta& operator+=(const StatDelta&)`：累加到自己身上，回傳自己的參考
  - `bool operator==(const StatDelta&) const`：三個數值都一樣才相等
  - `Company& operator+=(const StatDelta&)`：把一次變化套用到公司，順便限制士氣 0–100、粉絲不低於 0
  - `ostream& operator<<(ostream&, const StatDelta&)`、`operator<<(ostream&, const Company&)`：直接 `cout << d`
- **為什麼必要**：一次回應會同時改形象、粉絲、士氣三個數值。沒有多載的話，每個地方都要寫三行：
  ```cpp
  company.rep += d.rep; company.fol += d.fol; company.mor += d.mor;
  ```
  多載後只要 `company += d;`，日報的累加也只要 `total += handleComment(...)`。
- **常被問**：
  - 為什麼 `+=` 回傳參考、`+` 回傳值？`+` 產生一個新的結果，不能回傳區域變數的參考；`+=` 改的是自己，回傳 `*this` 的參考，可以連鎖使用，也不會多複製一次。
  - 為什麼 `<<` 不是成員函式？左邊的運算元是 `ostream`，不是我們的類別。

### 5.4 File I/O

- **用在哪**（`DataLoader.cpp`）：
  - `loadQuestions()`：`ifstream` 讀 `comments.json`，用 `getline` 一行一行讀。
    - 讀到 `{` 開始一題，讀到 `}` 結束一題。
    - 其他行交給 `splitKeyValue()`：用 `find('"')`、`find(':')` 切出 key 和 value，去掉空白、引號和逗號，`unescape()` 把 `\n` 換成真的換行。
    - `setField()` 依 key 呼叫 `Question` 的 setter。外語欄位 `post_ja`／`post_de` 都接受，所以日文和德文共用同一份程式。
    - id 是 `"Q01"` 這種字串，用 `digitsOf()` 一個字一個字取出數字（`n = n*10 + (c-'0')`），錯題本和存檔仍然存整數。
    - type 是 `"Fan"`，用 `toLower()` 轉小寫後交給 `createCommenter()`。
  - `loadVocab()`：`vocab.json` 也是一筆 `{ ... }` 一個用語，讀到 `}` 就 `new VocabCard(用語, 讀音, 意思, 例句, 例句翻譯)`。
  - `saveGame()` / `loadGame()`：`ofstream` 寫三行（天數；形象 粉絲 士氣；錯題數和錯題 id），`ifstream >>` 讀回來。
- **為什麼必要**：題庫和程式分開，加題目或改用語不用重新編譯，每種語言一個資料夾（`data/jp/`、`data/de/`），題庫、字典、存檔放在一起，切換語言只是換資料夾。
- **讀檔失敗處理**：沒有用例外（講義沒教 try/catch），用回傳值表示：`loadQuestions()` 回傳 -1，`loadGame()` 回傳 false。`main()` 看到失敗就提示路徑並結束；讀檔失敗就改開新遊戲。
- **json 解析的限制**（被問到要誠實說）：這是自己寫的簡化版，假設每個 key 各佔一行、字串裡沒有 `\"` 跳脫字元。題庫照這個格式寫就沒問題。

---

## 6. 記憶體管理（new / delete 誰負責）

| 物件 | 誰 new | 誰 delete | 什麼時候 |
|---|---|---|---|
| 網友 `Commenter*` | `createCommenter()` | `Game::clearCommenters()` | 每天結束、`Game` 解構時 |
| 用語卡 `VocabCard*` | `DataLoader::loadVocab()` | `Game::~Game()` | 遊戲結束 |
| 提示卡 `HintCard*` | `Game::run()` | `SocialEditor::useItem()` 或 `~SocialEditor()` | 用掉時、遊戲結束 |

原則：**誰持有陣列，誰負責 delete**。`delete` 後把指標設成 `nullptr`，避免重複刪除。

---

## 7. 為什麼這樣設計（Q&A 演練）

1. **為什麼不用 vector？** 講義 PD_01–PD_14 沒教。改用固定大小陣列＋計數器，上限放在 `Constants.h`（例如 `MAX_QUESTIONS = 50`），滿了函式回傳 false。
2. **為什麼不用 enum 表示四種回應？** PD_10 明確說 enum 這門課不教，所以用 `const int ACTION_LIKE = 1` 這類整數常數。
3. **Question 為什麼不用繼承分四種？** 四種題目的資料欄位完全一樣，不同的只有「網友怎麼判定回應」，這部分已經在 `Commenter` 子類別裡了。Question 只負責資料。
4. **為什麼 `evaluate()` 不處理「回覆」？** 回覆要答題，答對 +2、答錯 -1，四種網友都一樣，所以分數放在 `Question::CORRECT` / `WRONG`（static const），在 `Game::replyQuestion()` 算。
5. **為什麼 Notebook 只存 id？** 題目資料已經在題庫陣列裡，存 id 不會重複複製；存檔也只要寫數字。
6. **HintProvider 為什麼要抽象？** 現在用 `LocalHint`（題庫寫好的提示），之後要串 AI 提示只要新增 `ClaudeHint` 子類別，`HintCard` 不用改。這是策略模式。
7. **數值規則為什麼全部放在 `Constants.h`？** 調整平衡只要改一個檔案，不會漏改。
8. **輸入不是數字會怎樣？** `askNumber()` 用 `getline` 一次讀一整行，自己逐字檢查是不是 '0'–'9'，同時算出數字（`n = n * 10 + (line[i] - '0')`）。不是數字或超出範圍就重問。這樣不用 `cin.clear()`／`cin.ignore()`（講義沒教），打錯字也不會讓 `cin` 卡住。
9. **同一天會不會抽到重複的題目？** 題目數量夠的時候，用 `used[]` 陣列記錄已經抽過的編號，抽到重複就重抽。

---

10. **哪些寫法超出講義、為什麼還保留？**（被問到要能回答）
    - **virtual 解構子**：用 `Commenter*` 去 `delete` 一個 `Troll` 時，沒有 virtual 解構子就只會執行父類別的解構子，這是真正的 bug，所以保留。
    - **header guard**（`#ifndef GAME_H`）：講義的例子只有一個 header；我們有十幾個 header 互相 include，同一個類別被定義兩次就會編譯失敗，所以每個 .h 都要有。
    - **前置宣告**（`class Game;`）：`Game.h` include `Item.h`，`Item::use(Game&)` 又要用到 `Game`，兩邊不能互相 include，所以先宣告「有 Game 這個類別」。只有 `Item.h` 和 `Player.h` 用到。
    - **非成員 `operator<<`**：對應 PD_12 課堂練習的寫法。

## 8. 延伸功能怎麼做（被問「如果要加 X」）

- **新增第五種網友（例如「業配帳號」）**：
  1. `Enemy.h` 新增 `class Spammer : public Commenter`，覆寫 `evaluate()`
  2. `createCommenter()` 加一個 `else if (type == "spammer")`
  3. 題庫加 `"type": "spammer"` 的題目
  `Game` 完全不用改，這就是多型的好處。
- **難度隨天數增加**：`spawnCommenters()` 抽題時，只抽 `difficulty <= day` 的題目。
- **AI 提示**：新增 `ClaudeHint : public HintProvider`，`getHint()` 改成呼叫 API，`Game` 裡的 `LocalHint hintProvider` 換掉即可。
- **圖形介面**：已經有 raylib 原型（`demo/playable` 分支的 `ui/`）。做法是把流程改成狀態機（標題 → 留言 → 答題 → 結果 → 日報 → 結局），遊戲邏輯類別全部沿用，只換掉顯示和輸入。
- **存精神力**：`saveGame()` 多寫一個數字，`loadGame()` 多讀一個，再呼叫 `player.changeHealth()` 調整。

---

## 9. 自我測驗（不看程式回答）

1. `Commenter` 為什麼不能直接 new？
2. `company += d;` 實際呼叫的是哪個函式？回傳什麼？
3. 如果把 `Character` 的 `virtual ~Character()` 拿掉，會出什麼問題？
4. 玩家選「回覆」答錯時，哪三件事會發生？
5. `SocialEditor::useItem()` 用完道具後，陣列怎麼保持連續？
6. `loadQuestions()` 怎麼知道一題結束了？
7. 提示卡和用語卡都繼承 `Item`，它們的 `use()` 做的事有什麼不同？
8. `Game` 的解構子 delete 了哪些東西？為什麼不 delete 提示卡？
9. 為什麼 `operator<<` 要回傳 `ostream&`？
10. 現場助教說「把 Troll 忽略的分數改成 +3」，你要改哪一行？

## 10. 現場改程式練習（上台前至少做一次）

1. 把 `TOTAL_DAYS` 改成 3，重新 `make`，確認玩三天就結束。
2. 照第 8 節新增一種網友，題庫加一題，玩到它出現。
3. 在 `replyQuestion()` 答對時呼叫 `player.gainExperience(10)`，日報印出等級。
