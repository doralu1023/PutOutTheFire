#ifndef NOTEBOOK_H
#define NOTEBOOK_H

#include "Constants.h"

// 錯題本：只記答錯題目的 id，複習時再用 id 回題庫找。
class Notebook {
private:
    int questionIds[MAX_NOTES];
    int count;

public:
    Notebook();

    // 已經記過的不重複加入；滿了回傳 false
    bool add(int questionId);
    bool contains(int questionId) const;

    int getCount() const { return count; }
    // index 是 0 到 getCount()-1
    int getId(int index) const;
};

#endif
