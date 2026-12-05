#include "Player.h"
#include "Game.h"
#include "Item.h"

// ---------- Player ----------

void Player::gainExperience(int amount) {
    // TODO（朵拉）：決定升級門檻，例如每 100 經驗升一級
    experience += amount;
}

void Player::attack(Character& target) {
    (void)target;   // 題目原本的空實作；實際邏輯在 SocialEditor::attack()
}

// ---------- SocialEditor ----------

SocialEditor::SocialEditor(const std::string& n)
  : Player(n), action(ACTION_IGNORE), actionPoints(0), itemCount(0) {
    for (int i = 0; i < MAX_ITEMS; i++) {
        items[i] = nullptr;
    }
}

SocialEditor::~SocialEditor() {
    for (int i = 0; i < itemCount; i++) {
        delete items[i];
        items[i] = nullptr;
    }
}

void SocialEditor::attack(Character& target) {
    // TODO（朵拉）：依 action 調整網友的炎上值，例如回應正確 target.changeHealth(-30)
    (void)target;
}

bool SocialEditor::spendActionPoints(int cost) {
    if (actionPoints < cost) {
        return false;
    }
    actionPoints -= cost;
    return true;
}

bool SocialEditor::addItem(Item* item) {
    if (item == nullptr || itemCount >= MAX_ITEMS) {
        return false;
    }
    items[itemCount] = item;
    itemCount++;
    return true;
}

Item* SocialEditor::getItem(int index) const {
    if (index < 0 || index >= itemCount) {
        return nullptr;
    }
    return items[index];
}

bool SocialEditor::useItem(int index, Game& game) {
    if (index < 0 || index >= itemCount) {
        return false;
    }
    items[index]->use(game);   // 多型：VocabCard / HintCard 各自的 use()
    delete items[index];
    // 後面的道具往前移一格
    for (int i = index; i < itemCount - 1; i++) {
        items[i] = items[i + 1];
    }
    itemCount--;
    items[itemCount] = nullptr;
    return true;
}
