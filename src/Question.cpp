#include "Question.h"

Question::Question()
  : id(0), difficulty(0), answer(0) {}

bool Question::checkAnswer(int choice) const {
    return choice == answer;
}

std::string Question::getOption(int i) const {
    if (i < 1 || i > 4) {
        return "";
    }
    return options[i - 1];
}

void Question::setOption(int i, const std::string& v) {
    if (i >= 1 && i <= 4) {
        options[i - 1] = v;
    }
}
