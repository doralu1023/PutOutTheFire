#include "Notebook.h"

Notebook::Notebook()
  : count(0) {}

bool Notebook::add(int questionId) {
    if (contains(questionId)) {
        return true;
    }
    if (count >= MAX_NOTES) {
        return false;
    }
    questionIds[count] = questionId;
    count++;
    return true;
}

bool Notebook::contains(int questionId) const {
    for (int i = 0; i < count; i++) {
        if (questionIds[i] == questionId) {
            return true;
        }
    }
    return false;
}

int Notebook::getId(int index) const {
    if (index < 0 || index >= count) {
        return -1;
    }
    return questionIds[index];
}
