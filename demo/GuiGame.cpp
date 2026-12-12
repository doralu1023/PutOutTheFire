#include "GuiGame.h"
#include "GameException.h"

#include <cstdlib>
#include <ctime>
#include <fstream>

GuiGame::GuiGame()
  : player("小編"), company(START_REPUTATION, START_FOLLOWERS, START_MORALE),
    commenterCount(0), questionCount(0), vocabCount(0), saveName("save.txt"),
    screen(SCREEN_TITLE), day(1), current(0), hintCards(0),
    lastAction(0), lastChoice(0), lastCorrect(false), lastStress(0), historyCount(0) {
    for (int i = 0; i < MAX_COMMENTERS_PER_DAY; i++) commenters[i] = nullptr;
    for (int i = 0; i < MAX_VOCAB; i++) vocab[i] = nullptr;
    for (int i = 0; i < MAX_QUESTIONS; i++) asked[i] = false;
    srand(time(nullptr));
}

GuiGame::~GuiGame() {
    clearCommenters();
    for (int i = 0; i < vocabCount; i++) {
        delete vocab[i];
    }
}

bool GuiGame::loadData(const std::string& dir) {
    // 可以重複呼叫（切換語言）：先清掉上一個題庫
    clearCommenters();
    for (int i = 0; i < vocabCount; i++) {
        delete vocab[i];
        vocab[i] = nullptr;
    }
    vocabCount = 0;
    questionCount = 0;
    loadError = "";
    screen = SCREEN_TITLE;
    std::string tries[2] = { dir, "../" + dir };
    for (int t = 0; t < 2; t++) {
        std::ifstream probe(tries[t] + "/comments.json");
        if (!probe) continue;               // 這個位置沒有題庫，換下一個位置找
        try {
            questionCount = loader.loadQuestions(tries[t] + "/comments.json", questions, MAX_QUESTIONS);
            vocabCount = loader.loadVocab(tries[t] + "/vocab.json", vocab, MAX_VOCAB);
        }
        catch (DataError& e) {
            questionCount = 0;
            vocabCount = 0;
            loadError = e.what();           // 標題畫面會顯示錯誤原因
            return false;
        }
        dataDir = tries[t];
        return true;
    }
    loadError = "讀不到 " + dir + "/comments.json，請在專案根目錄執行";
    return false;
}

bool GuiGame::isGerman() const {
    return dataDir.size() >= 2 && dataDir.substr(dataDir.size() - 2) == "de";
}

std::string GuiGame::savePath() const {
    return dataDir + "/" + saveName;
}

bool GuiGame::hasSave() const {
    std::ifstream fin(savePath());
    return (bool)fin;
}

void GuiGame::newGame() {
    company = Company(START_REPUTATION, START_FOLLOWERS, START_MORALE);
    player.changeHealth(START_HEALTH - player.getHealth());
    player.getNotebook() = Notebook();
    for (int i = 0; i < MAX_QUESTIONS; i++) asked[i] = false;   // 新的一場，出題紀錄歸零
    day = 1;
    hintCards = START_HINT_CARDS;
    historyCount = 0;
    reputationHistory[historyCount++] = company.getReputation();
    startDay();
}

bool GuiGame::continueGame() {
    newGame();
    int savedDay = 1;
    if (!loader.loadGame(savePath(), savedDay, company, player.getNotebook())) {
        return false;
    }
    day = savedDay;
    historyCount = 0;
    reputationHistory[historyCount++] = company.getReputation();
    startDay();
    return true;
}

void GuiGame::clearCommenters() {
    for (int i = 0; i < commenterCount; i++) {
        delete commenters[i];
        commenters[i] = nullptr;
    }
    commenterCount = 0;
}

void GuiGame::startDay() {
    clearCommenters();
    player.resetActionPoints(ACTION_POINTS_PER_DAY);
    dayTotal = StatDelta();
    current = 0;
    // 出題規則和終端機版 Game::spawnCommenters() 一樣：
    // 前 EASY_DAYS 天只出難度 EASY_MAX_DIFFICULTY 以下的題目，整場盡量不重複
    int maxDifficulty = MAX_DIFFICULTY;
    if (day <= EASY_DAYS) maxDifficulty = EASY_MAX_DIFFICULTY;

    bool usedToday[MAX_QUESTIONS];   // 今天已經抽過的題目
    for (int i = 0; i < questionCount; i++) usedToday[i] = false;

    int skipped = 0;   // type 不認得而略過的次數，避免題庫壞掉時無限迴圈
    while (questionCount > 0 && commenterCount < COMMENTS_PER_DAY) {
        // 從最嚴格的條件開始找候選題目，找不到才放寬：
        // 第 0 層：整場沒出過、難度符合
        // 第 1 層：今天沒出過、難度符合（難度符合的題目整場都出過了）
        // 第 2 層：今天沒出過，不管難度（難度符合的題目今天都出過了）
        // 第 3 層：全部題目（題庫比一天的題數還少）
        int candidates[MAX_QUESTIONS];
        int candidateCount = 0;
        for (int level = 0; level <= 3 && candidateCount == 0; level++) {
            for (int i = 0; i < questionCount; i++) {
                bool ok = true;
                if (level <= 1 && questions[i].getDifficulty() > maxDifficulty) ok = false;
                if (level == 0 && asked[i]) ok = false;
                if (level <= 2 && usedToday[i]) ok = false;
                if (ok) {
                    candidates[candidateCount] = i;
                    candidateCount++;
                }
            }
        }

        int k = candidates[rand() % candidateCount];
        usedToday[k] = true;
        asked[k] = true;

        Commenter* c = createCommenter(questions[k]);   // 依 type 用 new 建立子類別
        if (c == nullptr) {
            skipped++;
            if (skipped > questionCount) break;
            continue;
        }
        commenters[commenterCount] = c;
        commenterCount++;
    }
    showComment();
}

void GuiGame::showComment() {
    lookupText = "";
    hintText = "";
    const Question* q = getQuestion();
    lastStress = 0;
    if (q != nullptr) {
        lastStress = STRESS_PER_DIFFICULTY * q->getDifficulty();
        player.changeHealth(-lastStress);
    }
    screen = SCREEN_COMMENT;
}

const Commenter* GuiGame::getCommenter() const {
    if (current < 0 || current >= commenterCount) return nullptr;
    return commenters[current];
}

const Question* GuiGame::getQuestion() const {
    const Commenter* c = getCommenter();
    if (c == nullptr) return nullptr;
    return &c->getQuestion();
}

void GuiGame::chooseAction(int action) {
    if (screen != SCREEN_COMMENT || getCommenter() == nullptr) return;
    lastAction = action;
    player.setAction(action);
    if (action == ACTION_REPLY) {
        screen = SCREEN_QUESTION;
        return;
    }
    lastChoice = 0;
    StatDelta d = commenters[current]->evaluate(action);   // 多型：不用判斷是哪種網友
    lastCorrect = d.reputation > 0;
    if (d.reputation < 0) {
        player.getNotebook().add(getQuestion()->getId());
    }
    finishComment(d);
}

void GuiGame::answer(int choice) {
    if (screen != SCREEN_QUESTION) return;
    const Question* q = getQuestion();
    lastChoice = choice;
    lastCorrect = q->checkAnswer(choice);
    StatDelta d;
    if (lastCorrect) {
        d = makeDelta(Question::CORRECT);
        int heal = CORRECT_HEAL;
        if (player.getHealth() + heal > START_HEALTH) heal = START_HEALTH - player.getHealth();
        player.changeHealth(heal);
    } else {
        d = makeDelta(Question::WRONG);
        player.getNotebook().add(q->getId());
    }
    finishComment(d);
}

void GuiGame::finishComment(const StatDelta& d) {
    lastDelta = d;
    dayTotal += d;
    company += d;
    if (d.reputation > 0) {
        player.attack(*commenters[current]);   // 回應得當，炎上值歸零
    }
    if (historyCount < MAX_HISTORY) {
        reputationHistory[historyCount++] = company.getReputation();
    }
    screen = SCREEN_RESULT;
}

bool GuiGame::lookUp() {
    const Question* q = getQuestion();
    if (q == nullptr) return false;
    if (lookupText != "") return true;   // 這則已經查過，不重複扣點
    if (!player.spendActionPoints(VOCAB_COST)) {
        lookupText = "";
        return false;
    }
    for (int i = 0; i < vocabCount; i++) {
        if (vocab[i]->getTerm() == q->getKeyword()) {
            lookupText = vocab[i]->getTerm();
            if (vocab[i]->getReading() != "") lookupText += "（" + vocab[i]->getReading() + "）";
            lookupText += "：" + vocab[i]->getMeaning();
            return true;
        }
    }
    lookupText = "字典裡查不到「" + q->getKeyword() + "」";
    return true;
}

bool GuiGame::useHint() {
    const Question* q = getQuestion();
    if (q == nullptr) return false;
    if (hintText != "") return true;
    if (hintCards <= 0) return false;
    hintCards--;
    hintText = hintProvider.getHint(*q);
    return true;
}

bool GuiGame::isOver() const {
    return company.isBankrupt() || !player.isAlive();
}

void GuiGame::next() {
    if (screen == SCREEN_RESULT) {
        if (isOver()) {
            screen = SCREEN_ENDING;
            return;
        }
        current++;
        if (current < commenterCount) {
            showComment();
            if (isOver()) screen = SCREEN_ENDING;   // 被留言壓垮
        } else {
            screen = SCREEN_REPORT;
        }
    } else if (screen == SCREEN_REPORT) {
        day++;
        if (day > TOTAL_DAYS) {
            screen = SCREEN_ENDING;
            return;
        }
        loader.saveGame(savePath(), day, company, player.getNotebook());
        startDay();
        if (isOver()) screen = SCREEN_ENDING;
    }
}

void GuiGame::backToTitle() {
    screen = SCREEN_TITLE;
}

int GuiGame::getEnding() const {
    if (company.isBankrupt()) return ENDING_BANKRUPT;
    if (!player.isAlive()) return ENDING_BURNOUT;
    if (company.getReputation() >= GOOD_ENDING_REPUTATION) return ENDING_GREAT;
    return ENDING_SURVIVED;
}

const Question* GuiGame::findQuestion(int id) const {
    for (int i = 0; i < questionCount; i++) {
        if (questions[i].getId() == id) return &questions[i];
    }
    return nullptr;
}

std::string GuiGame::typeLabel(const std::string& type) {
    if (type == "fan") return "真心粉絲";
    if (type == "troll") return "反諷酸民";
    if (type == "memer") return "玩梗網友";
    if (type == "flamer") return "炎上引爆者";
    return "神秘網友";
}

std::string GuiGame::collectText() const {
    std::string all;
    for (int i = 0; i < questionCount; i++) {
        const Question& q = questions[i];
        all += q.getPostText() + q.getPostZh() + q.getCommentText() + q.getCommentZh()
             + q.getKeyword() + q.getQuestion() + q.getHint() + q.getExplain()
             + q.getAccountName() + q.getAccountHandle()
             + q.getCorrectReply() + q.getCorrectReplyZh() + q.getCorrectNetizen() + q.getCorrectNetizenZh()
             + q.getWrongReply() + q.getWrongReplyZh() + q.getWrongNetizen() + q.getWrongNetizenZh();
        for (int k = 1; k <= 4; k++) all += q.getOption(k);
    }
    for (int i = 0; i < vocabCount; i++) {
        all += vocab[i]->getTerm() + vocab[i]->getReading() + vocab[i]->getMeaning()
             + vocab[i]->getExample() + vocab[i]->getExampleZh();
    }
    all += typeLabel("fan") + typeLabel("troll") + typeLabel("memer") + typeLabel("flamer") + typeLabel("");
    all += "按讚回覆忽略道歉：「」（）字典裡查不到讀存檔日本語Deutsch留言語言切換你的回覆網友的反應";
    return all;
}

std::string GuiGame::collectAllLanguages(const std::string& startDir) {
    std::string all;
    if (loadData("data/jp")) all += collectText();
    if (loadData("data/de")) all += collectText();
    loadData(startDir);
    return all;
}

bool GuiGame::switchLanguage() {
    return loadData(isGerman() ? "data/jp" : "data/de");
}
