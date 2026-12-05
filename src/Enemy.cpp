#include "Enemy.h"

// ---------- Enemy ----------

void Enemy::attack(Character& target) {
    (void)target;   // 題目原本的空實作；實際邏輯在 Commenter::attack()
}

// ---------- Commenter ----------

Commenter::Commenter(const Question& q, int flame)
  : Enemy(q.getType(), flame), question(q) {}

void Commenter::attack(Character& target) {
    // TODO（朵拉）：顯示貼文與留言，依難度降低小編精神力，例如 target.changeHealth(-5 * difficulty)
    (void)target;
}

// ---------- 四種網友 ----------
// 分數表（莉莉，架構文件）：
// | 網友   | 按讚 | 道歉 | 忽略 | 答題正確 | 答題錯誤 |
// | Fan    |  +1  |  -1  |   0  |    +2    |    -1    |
// | Troll  |  -2  |   0  |  +2  |    +2    |    -1    |
// | Memer  |  +2  |  -2  |  -1  |    +2    |    -1    |
// | Flamer |  -1  |  +3  |  -1  |    +2    |    -1    |
// 答題的分數在 Question::CORRECT / WRONG，evaluate() 只處理按讚／道歉／忽略。
// 表上的數字是形象分；粉絲、士氣要不要跟著變，由朵拉決定。

Fan::Fan(const Question& q) : Commenter(q, 20) {}

StatDelta Fan::evaluate(int action) const {
    // TODO（朵拉）：按讚 +1、道歉 -1、忽略 0
    (void)action;
    return StatDelta();
}

Troll::Troll(const Question& q) : Commenter(q, 50) {}

StatDelta Troll::evaluate(int action) const {
    // TODO（朵拉）：按讚 -2、道歉 0、忽略 +2
    (void)action;
    return StatDelta();
}

Memer::Memer(const Question& q) : Commenter(q, 30) {}

StatDelta Memer::evaluate(int action) const {
    // TODO（朵拉）：按讚 +2、道歉 -2、忽略 -1
    (void)action;
    return StatDelta();
}

Flamer::Flamer(const Question& q) : Commenter(q, 80) {}

StatDelta Flamer::evaluate(int action) const {
    // TODO（朵拉）：按讚 -1、道歉 +3、忽略 -1
    (void)action;
    return StatDelta();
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
