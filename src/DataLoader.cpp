#include "DataLoader.h"
#include "Company.h"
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

void DataLoader::setField(Question& q, const std::string& key, const std::string& value) const {
    if (key == "id") q.setId(stoi(value));
    else if (key == "difficulty") q.setDifficulty(stoi(value));
    else if (key == "answer") q.setAnswer(stoi(value));
    else if (key == "type") q.setType(value);
    else if (key == "keyword") q.setKeyword(value);
    else if (key == "question") q.setQuestion(value);
    else if (key == "option1") q.setOption(1, value);
    else if (key == "option2") q.setOption(2, value);
    else if (key == "option3") q.setOption(3, value);
    else if (key == "option4") q.setOption(4, value);
    else if (key == "post_text") q.setPostText(value);
    else if (key == "post_zh") q.setPostZh(value);
    else if (key == "comment_text") q.setCommentText(value);
    else if (key == "comment_zh") q.setCommentZh(value);
    else if (key == "hint") q.setHint(value);
    else if (key == "explain") q.setExplain(value);
    else if (key == "correctReact") q.setCorrectReact(value);
    else if (key == "wrongAttack") q.setWrongAttack(value);
    // 其他 key（post_id、note）目前用不到，直接略過
}

int DataLoader::loadQuestions(const std::string& path, Question questions[], int maxCount) {
    std::ifstream fin(path);
    if (!fin) {
        return -1;
    }
    // 簡單的 json 解析，假設：每個 "key": value 各佔一行、字串裡沒有 \" 跳脫字元
    int count = 0;
    bool inObject = false;
    std::string line;
    while (count < maxCount && std::getline(fin, line)) {
        line = trim(line);
        if (line == "{") {
            questions[count] = Question();
            inObject = true;
            continue;
        }
        if (line == "}" || line == "},") {
            if (inObject) {
                count++;
            }
            inObject = false;
            continue;
        }
        if (!inObject || line == "" || line[0] != '"') {
            continue;
        }
        // key 在第一對引號裡
        size_t keyEnd = line.find('"', 1);
        if (keyEnd == std::string::npos) {
            continue;
        }
        std::string key = line.substr(1, keyEnd - 1);
        size_t colon = line.find(':', keyEnd);
        if (colon == std::string::npos) {
            continue;
        }
        std::string value = trim(line.substr(colon + 1));
        // 去掉行尾逗號與前後引號
        if (value != "" && value[value.size() - 1] == ',') {
            value = trim(value.substr(0, value.size() - 1));
        }
        if (value.size() >= 2 && value[0] == '"' && value[value.size() - 1] == '"') {
            value = value.substr(1, value.size() - 2);
        }
        setField(questions[count], key, value);
    }
    return count;
}

int DataLoader::loadVocab(const std::string& path, VocabCard* cards[], int maxCount) {
    std::ifstream fin(path);
    if (!fin) {
        return -1;
    }
    int count = 0;
    std::string line;
    while (count < maxCount && std::getline(fin, line)) {
        // Windows 存的檔案行尾會多一個 \r，先去掉
        if (line != "" && line[line.size() - 1] == '\r') {
            line = line.substr(0, line.size() - 1);
        }
        // 跳過空行與 # 開頭的註解
        if (line == "" || line[0] == '#') {
            continue;
        }
        size_t bar = line.find('|');
        if (bar == std::string::npos) {
            continue;
        }
        cards[count] = new VocabCard(line.substr(0, bar), line.substr(bar + 1));
        count++;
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
