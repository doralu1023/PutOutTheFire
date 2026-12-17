#include "Enemy.h"
#include "Constants.h"

#include <iostream>

// 試玩版：形象照分數表，粉絲和士氣依比例跟著變
StatDelta makeDelta(int reputation) {
    return StatDelta(reputation,
                     reputation * FOLLOWERS_PER_REPUTATION,
                     reputation * MORALE_PER_REPUTATION);
}

// ---------- Enemy ----------

void Enemy::attack(Character& target) {
    (void)target;   // 題目原本的空實作；實際邏輯在 Commenter::attack()
}

// ---------- Commenter ----------

Commenter::Commenter(const Question& q, int flame)
  : Enemy(q.getType(), flame), question(q) {}

void Commenter::attack(Character& target) {
    std::cout << "\n📢 " << question.getAccountName()
              << "（@" << question.getAccountHandle() << "）的貼文：\n"
              << question.getPostText() << '\n';
    std::cout << "💬 網友留言：" << question.getCommentText() << '\n';
    target.changeHealth(-getStress());   // 留言讓小編壓力變大
}

int Commenter::getStress() const {
    return getHealth() / FLAME_PER_STRESS + question.getDifficulty();
}

int Commenter::getWrongScore() const {
    return Question::WRONG - getHealth() / FLAME_PER_PENALTY;
}

// ---------- 四種網友 ----------
// 分數表（莉莉，架構文件）：
// | 網友   | 按讚 | 道歉 | 忽略 | 答題正確 | 答題錯誤 |
// | Fan    |  +1  |  -1  |   0  |    +2    |    -1    |
// | Troll  |  -2  |   0  |  +1  |    +2    |    -2    |
// | Memer  |  +2  |  -2  |   0  |    +2    |    -1    |
// | Flamer |  -1  |  +2  |  -1  |    +2    |    -3    |
// 答題的分數在 Question::CORRECT 和 getWrongScore()，evaluate() 只處理按讚／道歉／忽略。
// 表上的數字是形象分；粉絲、士氣要不要跟著變，由朵拉決定。

Fan::Fan(const Question& q) : Commenter(q, 20) {}

StatDelta Fan::evaluate(int action) const {
    if (action == ACTION_LIKE) return makeDelta(1);
    if (action == ACTION_APOLOGIZE) return makeDelta(-1);
    return makeDelta(0);   // 忽略
}

Troll::Troll(const Question& q) : Commenter(q, 50) {}

StatDelta Troll::evaluate(int action) const {
    if (action == ACTION_LIKE) return makeDelta(-2);
    if (action == ACTION_APOLOGIZE) return makeDelta(0);
    return makeDelta(1);   // 忽略
}

Memer::Memer(const Question& q) : Commenter(q, 30) {}

StatDelta Memer::evaluate(int action) const {
    if (action == ACTION_LIKE) return makeDelta(2);
    if (action == ACTION_APOLOGIZE) return makeDelta(-2);
    return makeDelta(0);   // 忽略
}

Flamer::Flamer(const Question& q) : Commenter(q, 80) {}

StatDelta Flamer::evaluate(int action) const {
    if (action == ACTION_LIKE) return makeDelta(-1);
    if (action == ACTION_APOLOGIZE) return makeDelta(2);
    return makeDelta(-1);
}

// ---------- 建立網友 ----------

Commenter* createCommenter(const Question& q) {
    std::string type = q.getType();
    if (type == "fan") {
        return new Fan(q);
    } else if (type == "troll") {
        return new Troll(q);
    } else if (type == "memer") {
        return new Memer(q);
    } else if (type == "flamer") {
        return new Flamer(q);
    }
    return nullptr;
}
