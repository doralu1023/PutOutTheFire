#include "Game.h"
#include "GameException.h"

#include <cstdlib>
#include <ctime>
#include <iostream>

Game::Game(const std::string& playerName)
  : player(playerName), commenterCount(0), company(), questionCount(0),
    vocabCount(0), day(1), country("日本"),
    praise("この中の人、有能すぎる"), savePath("data/jp/save.txt"), currentQuestion(nullptr) {
    for (int i = 0; i < MAX_COMMENTERS_PER_DAY; i++) {
        commenters[i] = nullptr;
    }
    for (int i = 0; i < MAX_QUESTIONS; i++) {
        asked[i] = false;
    }
    srand(time(nullptr));
}

Game::~Game() {
    clearCommenters();
}

bool Game::loadData(const std::string& dataDir) {
    // 德文題庫放在 data/de，公司就設定在德國
    if (dataDir.size() >= 2 && dataDir.substr(dataDir.size() - 2) == "de") {
        country = "德國";
        praise = "Der Admin ist ein Ehrenmann!";
    } else {
        country = "日本";
        praise = "この中の人、有能すぎる";
    }
    // 每種語言的題庫、字典、存檔都放在自己的資料夾（data/jp、data/de）
    std::string questionPath = dataDir + "/comments.json";
    std::string vocabPath = dataDir + "/vocab.json";
    savePath = dataDir + "/save.txt";

    // Exception Handling：DataLoader 發現題庫或字典有問題就丟出 DataError，
    // 這裡接住後印出原因（哪個檔、哪一行、哪裡錯），再回傳 false 讓 main 結束。
    try {
        questionCount = loader.loadQuestions(questionPath, questions, MAX_QUESTIONS);
        vocabCount = loader.loadVocab(vocabPath, vocab, MAX_VOCAB);
    }
    catch (DataError& e) {
        std::cout << "資料檔有問題：" << e.what() << '\n';
        questionCount = 0;
        vocabCount = 0;
        return false;
    }
    std::cout << "讀入 " << questionCount << " 題、" << vocabCount << " 個用語。\n";
    return true;
}

void Game::run() {
    std::cout << "\n🔥 社群小編炎上危機 🔥\n";
    std::cout << "你是" << country << "公司的社群小編，要撐過 " << TOTAL_DAYS << " 天的網友留言。\n";
    std::cout << "形象歸零公司就倒閉，精神力歸零你就會崩潰離職。\n\n";
    std::cout << "1. 新遊戲\n2. 讀取存檔\n";
    int choice = askNumber(1, 2);
    if (choice == 2) {
        if (loadGame(savePath)) {
            std::cout << "讀檔成功，從第 " << day << " 天繼續。\n";
        } else {
            std::cout << "找不到存檔，改開新遊戲。\n";
            day = 1;
            company = Company(START_REPUTATION, START_FOLLOWERS, START_MORALE);
        }
    } else {
        company = Company(START_REPUTATION, START_FOLLOWERS, START_MORALE);
    }

    // 開局送提示卡
    for (int i = 0; i < START_HINT_CARDS; i++) {
        player.addItem(new HintCard());
    }

    while (!isGameOver()) {
        playDay();
        day++;
        if (!isGameOver() && saveGame(savePath)) {
            std::cout << "（已自動存檔）\n";
        }
    }
    showEnding();
    reviewNotebook();
}

bool Game::addCommenter(Commenter* c) {
    if (c == nullptr || commenterCount >= MAX_COMMENTERS_PER_DAY) {
        return false;
    }
    commenters[commenterCount] = c;
    commenterCount++;
    return true;
}

bool Game::saveGame(const std::string& path) const {
    return loader.saveGame(path, day, company, player.getNotebook());
}

bool Game::loadGame(const std::string& path) {
    return loader.loadGame(path, day, company, player.getNotebook());
}

VocabCard* Game::findVocab(const std::string& term) {
    for (int i = 0; i < vocabCount; i++) {
        if (vocab[i].getTerm() == term) {
            return &vocab[i];
        }
    }
    return nullptr;
}

void Game::playDay() {
    std::cout << "\n==================== 第 " << day << " 天 ====================\n";
    player.resetActionPoints(ACTION_POINTS_PER_DAY);
    spawnCommenters();
    StatDelta total;
    for (int i = 0; i < commenterCount && !isGameOver(); i++) {
        std::cout << "\n---------- 第 " << (i + 1) << " / " << commenterCount << " 則留言 ----------";
        total += handleComment(*commenters[i]);
    }
    printDailyReport(total);
    clearCommenters();
}

void Game::spawnCommenters() {
    clearCommenters();
    if (questionCount == 0) {
        return;
    }
    // 前 EASY_DAYS 天只出難度 EASY_MAX_DIFFICULTY 以下的題目，之後全部都可以出
    int maxDifficulty = MAX_DIFFICULTY;
    if (day <= EASY_DAYS) {
        maxDifficulty = EASY_MAX_DIFFICULTY;
    }

    bool usedToday[MAX_QUESTIONS];   // 今天已經抽過的題目
    for (int i = 0; i < questionCount; i++) {
        usedToday[i] = false;
    }

    int skipped = 0;   // type 不認得而略過的次數，避免題庫壞掉時無限迴圈
    while (commenterCount < COMMENTS_PER_DAY) {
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
                if (level <= 1 && questions[i].getDifficulty() > maxDifficulty) {
                    ok = false;
                }
                if (level == 0 && asked[i]) {
                    ok = false;
                }
                if (level <= 2 && usedToday[i]) {
                    ok = false;
                }
                if (ok) {
                    candidates[candidateCount] = i;
                    candidateCount++;
                }
            }
        }

        int k = candidates[rand() % candidateCount];
        usedToday[k] = true;
        asked[k] = true;

        Commenter* c = createCommenter(questions[k]);
        if (c == nullptr) {
            std::cout << "（第 " << questions[k].getId() << " 題的 type 不認得，略過）\n";
            skipped++;
            if (skipped > questionCount) {
                return;
            }
            continue;
        }
        addCommenter(c);
    }
}

void Game::clearCommenters() {
    for (int i = 0; i < commenterCount; i++) {
        delete commenters[i];
        commenters[i] = nullptr;
    }
    commenterCount = 0;
}

StatDelta Game::handleComment(Commenter& c) {
    const Question& q = c.getQuestion();
    currentQuestion = &q;
    c.attack(player);   // 多型：呼叫 Commenter::attack，顯示留言、降低精神力

    int action = 0;
    while (action == 0) {
        std::cout << "\n精神力 " << player.getHealth()
                  << "｜時間點數 " << player.getActionPoints()
                  << "｜道具 " << player.getItemCount() << " 個\n";
        std::cout << "1. 按讚  2. 回覆（答題）  3. 忽略  4. 道歉  5. 查字典（1 點）  6. 用道具\n";
        int choice = askNumber(1, 6);
        if (choice == 5) {
            lookUpVocab(q);
        } else if (choice == 6) {
            chooseItem();
        } else {
            action = choice;
        }
    }
    player.setAction(action);
    std::cout << "\n你選擇：" << actionName(action) << '\n';

    StatDelta d;
    if (action == ACTION_REPLY) {
        d = replyQuestion(c);
    } else {
        d = c.evaluate(action);   // 多型：不用判斷是哪種網友
        std::cout << "留言翻譯：" << q.getCommentZh() << '\n';
        std::cout << "這位網友是：" << c.getName() << '\n';
        if (d.reputation < 0) {
            player.getNotebook().add(q.getId());
        }
    }

    if (d.reputation > 0) {
        player.attack(c);
        std::cout << "✅ 處理得當，留言串平息了。\n";
    } else if (d.reputation < 0) {
        std::cout << "❌ 留言串開始延燒……\n";
    } else {
        std::cout << "😶 沒什麼影響。\n";
    }
    std::cout << "變化：" << d << '\n';
    company += d;
    currentQuestion = nullptr;
    return d;
}

StatDelta Game::replyQuestion(const Commenter& c) {
    const Question& q = c.getQuestion();
    std::cout << "\n❓ " << q.getQuestion() << '\n';
    for (int i = 1; i <= 4; i++) {
        std::cout << i << ". " << q.getOption(i) << '\n';
    }
    int choice = askNumber(1, 4);
    StatDelta d;
    if (q.checkAnswer(choice)) {
        std::cout << "答對了！\n";
        printExchange(q.getCorrectReply(), q.getCorrectReplyZh(),
                      q.getCorrectNetizen(), q.getCorrectNetizenZh());
        d = makeDelta(Question::CORRECT);
        // 答對比較有成就感，回一點精神力，但不超過開局的 START_HEALTH（和 GUI 版一樣）
        int heal = q.getHeal();
        if (player.getHealth() + heal > START_HEALTH) {
            heal = START_HEALTH - player.getHealth();
        }
        player.changeHealth(heal);
    } else {
        std::cout << "答錯了，正確答案是 " << q.getAnswer() << ". " << q.getOption(q.getAnswer()) << '\n';
        printExchange(q.getWrongReply(), q.getWrongReplyZh(),
                      q.getWrongNetizen(), q.getWrongNetizenZh());
        d = makeDelta(c.getWrongScore());
        player.getNotebook().add(q.getId());
    }
    std::cout << "📖 " << q.getExplain() << '\n';
    return d;
}

void Game::lookUpVocab(const Question& q) {
    if (!player.spendActionPoints(VOCAB_COST)) {
        std::cout << "今天的時間點數用完了。\n";
        return;
    }
    VocabCard* card = findVocab(q.getKeyword());
    if (card == nullptr) {
        std::cout << "字典裡查不到這則留言的關鍵字。\n";
        return;
    }
    card->use(*this);   // 用語卡只是翻開看，不會用掉
}

void Game::chooseItem() {
    if (player.getItemCount() == 0) {
        std::cout << "身上沒有道具。\n";
        return;
    }
    for (int i = 0; i < player.getItemCount(); i++) {
        std::cout << (i + 1) << ". " << player.getItem(i)->getName() << '\n';
    }
    std::cout << "0. 取消\n";
    int choice = askNumber(0, player.getItemCount());
    if (choice > 0) {
        player.useItem(choice - 1, *this);   // 多型：呼叫各道具自己的 use()
    }
}

int Game::askNumber(int min, int max) const {
    std::string line;
    while (true) {
        std::cout << "> ";
        // 一次讀一整行，再自己檢查是不是數字，打錯字也不會讓 cin 壞掉
        if (!getline(std::cin, line)) {
            // 不用 exit()：exit 會跳過 Game 的解構子，new 出來的網友和道具就沒有 delete。
            // 改成丟出例外，一路傳回 main() 再接住，離開 main 時解構子會照常執行。
            throw InputEnded();
        }
        bool isNumber = line.size() > 0 && line.size() <= 3;
        int n = 0;
        for (int i = 0; i < (int)line.size(); i++) {
            if (line[i] < '0' || line[i] > '9') {
                isNumber = false;
            } else {
                n = n * 10 + (line[i] - '0');
            }
        }
        if (isNumber && n >= min && n <= max) {
            return n;
        }
        std::cout << "請輸入 " << min << " 到 " << max << " 的數字。\n";
    }
}

void Game::printExchange(const std::string& reply, const std::string& replyZh,
                         const std::string& netizen, const std::string& netizenZh) const {
    std::cout << "小編：" << reply << '\n'
              << "      （" << replyZh << "）\n"
              << "網友：" << netizen << '\n'
              << "      （" << netizenZh << "）\n";
}

const Question* Game::findQuestion(int id) const {
    for (int i = 0; i < questionCount; i++) {
        if (questions[i].getId() == id) {
            return &questions[i];
        }
    }
    return nullptr;
}

void Game::printDailyReport(const StatDelta& total) const {
    std::cout << "\n📰 第 " << day << " 天營運日報\n";
    std::cout << "本日變化：" << total << '\n';
    std::cout << "公司現況：" << company << '\n';
    std::cout << "小編精神力：" << player.getHealth() << '\n';
}

bool Game::isGameOver() const {
    return company.isBankrupt() || !player.isAlive() || day > TOTAL_DAYS;
}

void Game::showEnding() const {
    std::cout << "\n==================== 結局 ====================\n";
    if (company.isBankrupt()) {
        std::cout << "💥 炎上倒閉。公司形象歸零，社群帳號被迫關閉……\n";
    } else if (!player.isAlive()) {
        std::cout << "😵 小編崩潰。你的精神力耗盡，遞出了辭呈……\n";
    } else if (company.getReputation() >= GOOD_ENDING_REPUTATION) {
        std::cout << "🌟 神小編！網友都說「" << praise << "」。\n";
    } else {
        std::cout << "😮‍💨 撐過來了。雖然有點驚險，公司還在。\n";
    }
    std::cout << "最終數值：" << company << '\n';
}

void Game::reviewNotebook() const {
    const Notebook& nb = player.getNotebook();
    if (nb.getCount() == 0) {
        std::cout << "\n錯題本是空的，太強了！\n";
        return;
    }
    std::cout << "\n📒 錯題本複習（" << nb.getCount() << " 題）\n";
    for (int i = 0; i < nb.getCount(); i++) {
        const Question* q = findQuestion(nb.getId(i));
        if (q == nullptr) {
            continue;
        }
        std::cout << "\n關鍵字：" << q->getKeyword() << '\n'
                  << "留言原文：" << q->getCommentText() << '\n'
                  << "留言翻譯：" << q->getCommentZh() << '\n'
                  << "說明：" << q->getExplain() << '\n';
    }
}
