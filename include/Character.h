#ifndef CHARACTER_H
#define CHARACTER_H

#include <string>

// 所有角色（小編與網友）的抽象基礎類別，沿用題目提供的 Character。
// 修改：加上 virtual 解構子，透過 Character* 刪除子類別物件時才會呼叫到子類別的解構子；
//       加上 changeHealth()。
class Character {
protected:
    std::string name;
    int health;

public:
    Character(const std::string& n, int hp)
      : name(n), health(hp) {}

    virtual ~Character() {}

    std::string getName() const { return name; }
    int getHealth() const { return health; }
    bool isAlive() const { return health > 0; }

    // 正數為增加、負數為減少；health 不會低於 0
    void changeHealth(int delta);

    virtual void attack(Character& target) = 0;
};

#endif
