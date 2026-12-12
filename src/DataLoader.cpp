#include "DataLoader.h"
#include "Company.h"
#include "GameException.h"
#include "Item.h"
#include "Notebook.h"
#include "Question.h"

#include <fstream>
#include <iostream>

std::string DataLoader::trim(const std::string& s) const {
    int begin = 0;
    int end = s.size() - 1;
    while (begin <= end && (s[begin] == ' ' || s[begin] == '\t' || s[begin] == '\r')) {
        begin++;
    }
    while (end >= begin && (s[end] == ' ' || s[end] == '\t' || s[end] == '\r')) {
        end--;
    }
    return s.substr(begin, end - begin + 1);
}

bool DataLoader::splitKeyValue(const std::string& line, std::string& key,
                               std::string& value) const {
    // 一行長這樣："key": "value",   或   "key": 123,
    if (line == "" || line[0] != '"') {
        return false;
    }
    size_t keyEnd = line.find('"', 1);          // key 在第一對引號裡
    if (keyEnd == std::string::npos) {
        return false;
    }
    size_t colon = line.find(':', keyEnd);
    if (colon == std::string::npos) {
        return false;
    }
    key = line.substr(1, keyEnd - 1);
    value = trim(line.substr(colon + 1));
    // 去掉行尾逗號與前後引號
    if (value != "" && value[value.size() - 1] == ',') {
        value = trim(value.substr(0, value.size() - 1));
    }
    if (value.size() >= 2 && value[0] == '"' && value[value.size() - 1] == '"') {
        value = value.substr(1, value.size() - 2);
    }
    value = unescape(value);
    return true;
}

std::string DataLoader::unescape(const std::string& s) const {
    std::string result = "";
    for (int i = 0; i < (int)s.size(); i++) {
        if (s[i] == '\\' && i + 1 < (int)s.size()) {
            char next = s[i + 1];
            if (next == 'n') {
                result += '\n';
            } else {
                result += next;   // 例如 \" 變成 " 、兩個反斜線變成一個
            }
            i++;                  // 跳過反斜線後面那個字元
        } else {
            result += s[i];
        }
    }
    return result;
}

int DataLoader::digitsOf(const std::string& s) const {
    int n = 0;
    for (int i = 0; i < (int)s.size(); i++) {
        if (s[i] >= '0' && s[i] <= '9') {
            n = n * 10 + (s[i] - '0');
        }
    }
    return n;
}

std::string DataLoader::toLower(const std::string& s) const {
    std::string result = s;
    for (int i = 0; i < (int)result.size(); i++) {
        if (result[i] >= 'A' && result[i] <= 'Z') {
            result[i] = result[i] - 'A' + 'a';
        }
    }
    return result;
}

void DataLoader::setField(Question& q, const std::string& key, const std::string& value) const {
    // 外語欄位的 key 以 _ja（日文題庫）或 _de（德文題庫）結尾，兩種都接受
    if (key == "id") q.setId(digitsOf(value));                  // "Q01" → 1
    else if (key == "type") q.setType(toLower(value));          // "Fan" → "fan"
    else if (key == "difficulty") q.setDifficulty(digitsOf(value));
    else if (key == "answer") q.setAnswer(digitsOf(value));
    else if (key == "account_name") q.setAccountName(value);
    else if (key == "account_handle") q.setAccountHandle(value);
    else if (key == "post_ja" || key == "post_de") q.setPostText(value);
    else if (key == "post_zh") q.setPostZh(value);
    else if (key == "comment_ja" || key == "comment_de") q.setCommentText(value);
    else if (key == "comment_zh") q.setCommentZh(value);
    else if (key == "keyword") q.setKeyword(value);
    else if (key == "question") q.setQuestion(value);
    else if (key == "option1") q.setOption(1, value);
    else if (key == "option2") q.setOption(2, value);
    else if (key == "option3") q.setOption(3, value);
    else if (key == "option4") q.setOption(4, value);
    else if (key == "hint") q.setHint(value);
    else if (key == "explain") q.setExplain(value);
    else if (key == "correctReply_ja" || key == "correctReply_de") q.setCorrectReply(value);
    else if (key == "correctReply_zh") q.setCorrectReplyZh(value);
    else if (key == "correctNetizen_ja" || key == "correctNetizen_de") q.setCorrectNetizen(value);
    else if (key == "correctNetizen_zh") q.setCorrectNetizenZh(value);
    else if (key == "wrongReply_ja" || key == "wrongReply_de") q.setWrongReply(value);
    else if (key == "wrongReply_zh") q.setWrongReplyZh(value);
    else if (key == "wrongNetizen_ja" || key == "wrongNetizen_de") q.setWrongNetizen(value);
    else if (key == "wrongNetizen_zh") q.setWrongNetizenZh(value);
    // 其他 key（post_id、source、mode、account_followers、account_bio、
    // source_url、note）目前遊戲用不到，直接略過
}

std::string DataLoader::lineInfo(const std::string& path, int lineNo) const {
    return path + " 第 " + std::to_string(lineNo) + " 行";
}

void DataLoader::checkQuestion(const Question& q, const std::string& where) const {
    if (q.getId() <= 0) {
        throw DataError(where + "：這題沒有 id");
    }
    std::string type = q.getType();
    if (type != "fan" && type != "troll" && type != "memer" && type != "flamer") {
        throw DataError(where + "：type \"" + type + "\" 不是 Fan / Troll / Memer / Flamer");
    }
    if (q.getAnswer() < 1 || q.getAnswer() > 4) {
        throw DataError(where + "：answer 要是 1–4，現在是 " + std::to_string(q.getAnswer()));
    }
}

int DataLoader::loadQuestions(const std::string& path, Question questions[], int maxCount) {
    std::ifstream fin(path);
    if (!fin) {
        throw DataError("讀不到題庫 " + path + "，請確認是在專案根目錄執行");
    }
    // 簡單的 json 解析，假設：每個 "key": value 各佔一行
    int count = 0;
    int lineNo = 0;
    int startLine = 0;          // 這一題從第幾行開始，錯誤訊息用
    bool inObject = false;
    std::string line, key, value;
    while (std::getline(fin, line)) {
        lineNo++;
        line = trim(line);
        if (line == "{") {                       // 一題開始
            if (count >= maxCount) {
                throw DataError(path + "：題目超過上限 " + std::to_string(maxCount)
                                + " 題，請調大 Constants.h 的 MAX_QUESTIONS");
            }
            questions[count] = Question();
            inObject = true;
            startLine = lineNo;
        } else if (line == "}" || line == "},") { // 一題結束
            if (inObject) {
                checkQuestion(questions[count], lineInfo(path, startLine));
                for (int i = 0; i < count; i++) {   // 錯題本和存檔用 id 找題目，不能重複
                    if (questions[i].getId() == questions[count].getId()) {
                        throw DataError(lineInfo(path, startLine) + "：id "
                                        + std::to_string(questions[count].getId()) + " 重複");
                    }
                }
                count++;
            }
            inObject = false;
        } else if (inObject && splitKeyValue(line, key, value)) {
            setField(questions[count], key, value);
        }
    }
    if (count == 0) {
        throw DataError(path + "：一題都沒有讀到");
    }
    return count;
}

int DataLoader::loadVocab(const std::string& path, VocabCard* cards[], int maxCount) {
    std::ifstream fin(path);
    if (!fin) {
        throw DataError("讀不到用語字典 " + path + "，請確認是在專案根目錄執行");
    }
    // 格式和 comments.json 一樣，一筆 { ... } 是一個用語
    int count = 0;
    bool inObject = false;
    std::string line, key, value;
    std::string term, reading, meaning, example, exampleZh;
    while (std::getline(fin, line)) {
        line = trim(line);
        if (line == "{") {
            if (count >= maxCount) {
                // 丟出例外前先把已經 new 的卡片 delete 掉，不然呼叫者不知道有幾張，會 memory leak
                for (int i = 0; i < count; i++) {
                    delete cards[i];
                    cards[i] = nullptr;
                }
                throw DataError(path + "：用語超過上限 " + std::to_string(maxCount)
                                + " 筆，請調大 Constants.h 的 MAX_VOCAB");
            }
            term = reading = meaning = example = exampleZh = "";
            inObject = true;
        } else if (line == "}" || line == "},") {
            if (inObject && term != "") {
                cards[count] = new VocabCard(term, reading, meaning, example, exampleZh);
                count++;
            }
            inObject = false;
        } else if (inObject && splitKeyValue(line, key, value)) {
            if (key == "keyword") term = value;
            else if (key == "reading") reading = value;
            else if (key == "meaning_zh") meaning = value;
            else if (key == "example") example = value;
            else if (key == "example_zh") exampleZh = value;
            // id、word、qids 目前用不到
        }
    }
    return count;
}

bool DataLoader::saveGame(const std::string& path, int day,
                          const Company& company, const Notebook& notebook) const {
    std::ofstream fout(path);
    if (!fout) {
        return false;
    }
    // TODO（莉莉）：確認格式。目前：
    // 第 1 行：天數
    // 第 2 行：形象 粉絲 士氣
    // 第 3 行：錯題數 n，接著 n 個題目 id
    fout << day << '\n';
    fout << company.getReputation() << ' ' << company.getFollowers() << ' '
         << company.getMorale() << '\n';
    fout << notebook.getCount();
    for (int i = 0; i < notebook.getCount(); i++) {
        fout << ' ' << notebook.getId(i);
    }
    fout << '\n';
    return true;
}

bool DataLoader::loadGame(const std::string& path, int& day,
                          Company& company, Notebook& notebook) {
    std::ifstream fin(path);
    if (!fin) {
        return false;
    }
    int r = 0, f = 0, m = 0, n = 0;
    if (!(fin >> day >> r >> f >> m >> n)) {
        return false;
    }
    company = Company(r, f, m);
    notebook = Notebook();
    for (int i = 0; i < n; i++) {
        int id = 0;
        if (!(fin >> id)) {
            return false;
        }
        notebook.add(id);
    }
    return true;
}
