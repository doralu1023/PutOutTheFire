#ifndef ENEMY_H
#define ENEMY_H

#include "Character.h"
#include "Company.h"
#include "Question.h"

#include <string>

// 敵人，沿用題目提供的 Enemy。
class Enemy : public Character {
public:
    Enemy(const std::string& n, int hp)
      : Character(n, hp) {}

    void attack(Character& target);
};

// 網友（抽象）。health = 炎上值，小編回應正確會下降。
// 四種網友共用題目資料，只有 evaluate() 的判定邏輯不同。
class Commenter : public Enemy {
protected:
    Question question;

public:
    Commenter(const Question& q, int flame);

    const Question& getQuestion() const { return question; }

    // 這則留言會扣多少精神力：炎上值越高、題目越難，扣越多（終端機版和 GUI 版共用）
    int getStress() const;

    // 答錯時的形象分（負數）：對越火大的人講錯話，扣越多（終端機版和 GUI 版共用）
    int getWrongScore() const;

    // 發出留言，對小編造成壓力（降低精神力）
    void attack(Character& target);

    // 判定按讚／忽略／道歉，回傳公司數值的變化。
    // 「回覆」要答題，分數用 Question::CORRECT 和 getWrongScore()，不在這裡算。
    virtual StatDelta evaluate(int action) const = 0;
};

// 真心稱讚
class Fan : public Commenter {
public:
    Fan(const Question& q);
    StatDelta evaluate(int action) const;
};

// 反諷酸民
class Troll : public Commenter {
public:
    Troll(const Question& q);
    StatDelta evaluate(int action) const;
};

// 玩梗
class Memer : public Commenter {
public:
    Memer(const Question& q);
    StatDelta evaluate(int action) const;
};

// 炎上引爆者
class Flamer : public Commenter {
public:
    Flamer(const Question& q);
    StatDelta evaluate(int action) const;
};

// 依題目的 type 用 new 建立對應的網友物件；type 不認得時回傳 nullptr。
// 回傳的物件由呼叫者負責 delete。
Commenter* createCommenter(const Question& q);

// 形象分換算成三個數值的變化（試玩版的規則）
StatDelta makeDelta(int reputation);

#endif
