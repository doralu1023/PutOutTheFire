#ifndef CONSTANTS_H
#define CONSTANTS_H

#include <string>

// 小編的四種回應。講義沒有教 enum，所以用整數常數。
const int ACTION_LIKE = 1;        // 按讚
const int ACTION_REPLY = 2;       // 回覆（要答題）
const int ACTION_IGNORE = 3;      // 忽略
const int ACTION_APOLOGIZE = 4;   // 道歉

// 回傳回應的中文名稱，例如 actionName(ACTION_LIKE) 回傳 "按讚"
std::string actionName(int action);

// 固定陣列的容量上限
const int MAX_QUESTIONS = 50;          // 題庫最多幾題
const int MAX_VOCAB = 100;             // 用語字典最多幾筆
const int MAX_ITEMS = 10;              // 小編最多帶幾個道具
const int MAX_NOTES = 50;              // 錯題本最多記幾題
const int MAX_COMMENTERS_PER_DAY = 5;  // 一天最多幾個網友

// 遊戲設定
const int TOTAL_DAYS = 5;
const int COMMENTS_PER_DAY = 4;
const int ACTION_POINTS_PER_DAY = 3;
const int EASY_DAYS = 2;               // 前幾天只出比較簡單的題目
const int EASY_MAX_DIFFICULTY = 2;     // 那幾天題目難度的上限
const int MAX_DIFFICULTY = 3;          // 題目難度最高是 3

// 數值規則（試玩版）。說明文字（StatInfo.cpp）也引用這些常數，改這裡說明會跟著變。
const int START_HEALTH = 100;          // 小編開局精神力
const int START_REPUTATION = 10;       // 公司開局形象
const int START_FOLLOWERS = 1000;      // 公司開局粉絲
const int START_MORALE = 50;           // 公司開局士氣
const int MAX_MORALE = 100;            // 士氣上限
const int FLAME_PER_STRESS = 12;       // 每則留言扣精神力 = 炎上值 ÷ 這個數 + 難度
const int HEAL_BASE = 1;               // 答對回復的精神力 = HEAL_BASE + HEAL_PER_DIFFICULTY × 難度
const int HEAL_PER_DIFFICULTY = 2;
const int FLAME_PER_PENALTY = 40;      // 答錯時，炎上值每滿這個數就多扣 1 點形象
const int FOLLOWERS_PER_REPUTATION = 50;  // 形象每 ±1，粉絲 ±50
const int MORALE_PER_REPUTATION = 2;      // 形象每 ±1，士氣 ±2
const int VOCAB_COST = 1;              // 查一次字典花的時間點數
const int START_HINT_CARDS = 2;        // 開局送的提示卡
const int GOOD_ENDING_REPUTATION = 20; // 撐過 5 天且形象達到這個數 → 神小編結局

#endif
