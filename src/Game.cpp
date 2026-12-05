#include "Game.h"

#include <cstdlib>
#include <ctime>
#include <iostream>

Game::Game(const std::string& playerName)
  : player(playerName), commenterCount(0), company(), questionCount(0),
    vocabCount(0), day(1), currentQuestion(nullptr) {
    for (int i = 0; i < MAX_COMMENTERS_PER_DAY; i++) {
        commenters[i] = nullptr;
    }
    for (int i = 0; i < MAX_VOCAB; i++) {
        vocab[i] = nullptr;
    }
    srand(time(nullptr));
}

Game::~Game() {
    clearCommenters();
    for (int i = 0; i < vocabCount; i++) {
        delete vocab[i];
        vocab[i] = nullptr;
    }
}

bool Game::loadData(const std::string& dataDir) {
    std::string questionPath = dataDir + "/comments.json";
    std::string vocabPath = dataDir + "/vocab.txt";

    questionCount = loader.loadQuestions(questionPath, questions, MAX_QUESTIONS);
    if (questionCount < 0) {
        std::cout << "讀不到題庫：" << questionPath << '\n';
        questionCount = 0;
        return false;
    }
    vocabCount = loader.loadVocab(vocabPath, vocab, MAX_VOCAB);
    if (vocabCount < 0) {
        std::cout << "讀不到用語字典：" << vocabPath << '\n';
        vocabCount = 0;
        return false;
    }
    std::cout << "讀入 " << questionCount << " 題、" << vocabCount << " 個用語。\n";
    return true;
}

void Game::run() {
    // TODO（朵拉）：
    // 1. 主選單：新遊戲／讀檔（loadGame 回傳 false 就改開新遊戲）
    // 2. while (!isGameOver()) { playDay(); day++; }
    // 3. showEnding()
    std::cout << "PutOutTheFire 骨架已就緒，遊戲流程尚未實作。\n";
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

VocabCard* Game::findVocab(const std::string& term) const {
    for (int i = 0; i < vocabCount; i++) {
        if (vocab[i]->getTerm() == term) {
            return vocab[i];
        }
    }
    return nullptr;
}

void Game::playDay() {
    // TODO（朵拉）：
    // player.resetActionPoints(ACTION_POINTS_PER_DAY);
    // spawnCommenters();
    // StatDelta total;
    // for (int i = 0; i < commenterCount; i++) total += handleComment(*commenters[i]);
    // printDailyReport(total);
    // clearCommenters();
}

void Game::spawnCommenters() {
    clearCommenters();
    // TODO（朵拉）：從 questions[0..questionCount-1] 隨機抽 COMMENTS_PER_DAY 題（rand() % questionCount），
    //              每題 Commenter* c = createCommenter(questions[k]);
    //              c 不是 nullptr 就 addCommenter(c)
}

void Game::clearCommenters() {
    for (int i = 0; i < commenterCount; i++) {
        delete commenters[i];
        commenters[i] = nullptr;
    }
    commenterCount = 0;
}

StatDelta Game::handleComment(Commenter& c) {
    // TODO（朵拉）：
    // currentQuestion = &c.getQuestion();
    // c.attack(player);                       // 留言造成壓力
    // 顯示選單：查字典（花 1 點）／用道具／回應
    // int a = askAction();
    // player.setAction(a);
    // StatDelta d;
    // if (a == ACTION_REPLY) {
    //     顯示 question 與四個選項，讀 1–4
    //     答對 d = StatDelta(Question::CORRECT, 0, 0)，顯示 correctReact
    //     答錯 d = StatDelta(Question::WRONG, 0, 0)，顯示 wrongAttack，
    //          player.getNotebook().add(c.getQuestion().getId())
    //     顯示 explain
    // } else {
    //     d = c.evaluate(a);                  // 多型：不用判斷是哪種網友
    // }
    // company += d;
    // player.attack(c);
    // currentQuestion = nullptr;
    // return d;
    (void)c;
    return StatDelta();
}

int Game::askAction() const {
    // TODO（朵拉）：讀 1–4，其他輸入就提示並重問（cin 失敗要 cin.clear() 再清掉這行）
    return ACTION_IGNORE;
}

void Game::printDailyReport(const StatDelta& total) const {
    // TODO（蒂芬妮寫文案、朵拉接上）：用公關新聞稿口吻輸出當天日報
    std::cout << "第 " << day << " 天日報：" << total << '\n'
              << "公司現況：" << company << '\n';
}

bool Game::isGameOver() const {
    return company.isBankrupt() || day > TOTAL_DAYS;
}

void Game::showEnding() const {
    // TODO（朵拉）：形象 <= 0 → 炎上倒閉；撐過 5 天 → 依數值給不同結局
}
