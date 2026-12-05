#include "DataLoader.h"
#include "Company.h"
#include "Item.h"
#include "Notebook.h"
#include "Question.h"

#include <fstream>
#include <iostream>

int DataLoader::loadQuestions(const std::string& path, Question questions[], int maxCount) {
    std::ifstream fin(path);
    if (!fin) {
        return -1;
    }
    // TODO（莉莉）：手寫簡單的 json 解析，不用外部函式庫。建議做法：
    // 1. 用 getline 一行一行讀，假設每個 "key": value 各佔一行
    // 2. 讀到 "{" 開始一筆新題目，讀到 "}" 這筆結束、count++
    // 3. 用 find(':') 切出 key 和 value，去掉前後的空白、引號和行尾逗號
    // 4. 依 key 呼叫對應的 setter，數字用 stoi 轉換
    //    （例如 "option1" → questions[count].setOption(1, value)）
    // 5. count 到 maxCount 就停止
    (void)questions;
    (void)maxCount;
    int count = 0;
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
        std::size_t bar = line.find('|');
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
