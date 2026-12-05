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

#endif
