#include "HintProvider.h"
#include "Question.h"

std::string LocalHint::getHint(const Question& q) const {
    return q.getHint();
}
