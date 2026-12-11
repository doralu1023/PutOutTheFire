#ifndef PLAYER_H
#define PLAYER_H

#include "Character.h"
#include "Constants.h"
#include "Notebook.h"

#include <string>

#include "Item.h"

// Game.h 會 include Player.h，這裡不能反過來 include Game.h（會互相 include）。
// 只用到 Game& 參考，所以先宣告「有 Game 這個類別」就夠了。
class Game;

// 玩家，沿用題目提供的 Player。
// 修改：level / experience 從 private 改成 protected，讓 SocialEditor 可以使用。
class Player : public Character {
protected:
    int level;
    int experience;

public:
    Player(const std::string& n)
      : Character(n, START_HEALTH), level(0), experience(0) {}

    int getLevel() const { return level; }
    int getExperience() const { return experience; }

    // 增加經驗值，滿了就升級
    void gainExperience(int amount);

    void attack(Character& target);
};

// 社群小編。health = 精神力，被網友留言攻擊會下降。
// 道具用 Item* 陣列加計數器存放，道具物件由小編負責 delete。
// 注意：不要複製 SocialEditor 物件，否則兩份會 delete 同一批道具。
class SocialEditor : public Player {
private:
    int action;              // 這回合選擇的回應（ACTION_LIKE 等常數）
    int actionPoints;        // 每天固定的時間點數，查字典要花
    Notebook notebook;       // 錯題本
    Item* items[MAX_ITEMS];
    int itemCount;

public:
    SocialEditor(const std::string& n);
    ~SocialEditor();         // delete 身上所有道具

    void setAction(int a) { action = a; }
    int getAction() const { return action; }

    // 對網友做出 action：回應正確會降低對方的炎上值（health）
    void attack(Character& target);

    int getActionPoints() const { return actionPoints; }
    void resetActionPoints(int points) { actionPoints = points; }
    // 點數不夠回傳 false，不扣點
    bool spendActionPoints(int cost);

    Notebook& getNotebook() { return notebook; }
    const Notebook& getNotebook() const { return notebook; }

    // 道具欄滿了回傳 false，呼叫者要自己 delete 那個道具
    bool addItem(Item* item);
    int getItemCount() const { return itemCount; }
    Item* getItem(int index) const;   // index 不合法回傳 nullptr

    // 使用第 index 個道具後 delete 並移除；index 不合法回傳 false
    bool useItem(int index, Game& game);
};

#endif
