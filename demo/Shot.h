#ifndef SHOT_H
#define SHOT_H

#include "GuiGame.h"
#include "UiCommon.h"

#include <cstdlib>

// 截圖模式用：把遊戲直接推進到指定畫面（檢查 UI 用，正常遊玩不會用到）
inline void DriveToScene(GuiGame& g, const std::string& scene) {
    srand(7);
    g.setSaveName("save_shot.txt");
    if (scene == "title") return;
    g.newGame();
    if (scene == "comment") return;
    if (scene == "lookup") { g.lookUp(); g.useHint(); return; }
    g.chooseAction(ACTION_REPLY);
    if (scene == "question") return;
    if (scene == "result") { g.answer(g.getQuestion()->getAnswer()); return; }
    if (scene == "wrong") { g.answer(g.getQuestion()->getAnswer() % 4 + 1); return; }
    g.answer(g.getQuestion()->getAnswer());
    int guard = 0;
    while (guard < 200) {
        guard++;
        int s = g.getScreen();
        if (scene == "report" && s == SCREEN_REPORT) return;
        if (s == SCREEN_ENDING) return;
        if (s == SCREEN_COMMENT) {
            // 結局畫面要有錯題，所以偶爾故意答錯
            g.chooseAction(guard % 3 == 0 ? ACTION_LIKE : ACTION_REPLY);
        } else if (s == SCREEN_QUESTION) {
            g.answer(g.getQuestion()->getAnswer());
        } else {
            g.next();
        }
    }
}

#endif
