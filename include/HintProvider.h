#ifndef HINT_PROVIDER_H
#define HINT_PROVIDER_H

#include "Question.h"

#include <string>

// 提示策略（抽象）。之後若要加 ClaudeHint（串 API），只要再繼承一個子類別。
class HintProvider {
public:
    virtual ~HintProvider() {}
    virtual std::string getHint(const Question& q) const = 0;
};

// 使用 comments.json 裡預先寫好的 hint 欄位
class LocalHint : public HintProvider {
public:
    std::string getHint(const Question& q) const;
};

#endif
