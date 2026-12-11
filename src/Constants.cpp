#include "Constants.h"

std::string actionName(int action) {
    if (action == ACTION_LIKE) {
        return "按讚";
    } else if (action == ACTION_REPLY) {
        return "回覆";
    } else if (action == ACTION_IGNORE) {
        return "忽略";
    } else if (action == ACTION_APOLOGIZE) {
        return "道歉";
    }
    return "未知";
}
