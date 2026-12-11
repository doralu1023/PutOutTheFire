#ifndef COMPANY_H
#define COMPANY_H

#include <iostream>

// 一次回應造成的數值變化。多個數值同時變動，所以用運算子多載合併。
// 三個數值直接設成 public，讓 Company 和 Game 方便讀取。
class StatDelta {
public:
    int reputation;   // 形象
    int followers;    // 粉絲
    int morale;       // 士氣

    StatDelta(int r = 0, int f = 0, int m = 0);

    StatDelta operator+(const StatDelta& other) const;
    StatDelta& operator+=(const StatDelta& other);
    bool operator==(const StatDelta& other) const;
};

std::ostream& operator<<(std::ostream& os, const StatDelta& d);

// 公司狀態；形象 <= 0 就炎上倒閉
class Company {
private:
    int reputation;
    int followers;
    int morale;

public:
    Company(int reputation = 100, int followers = 1000, int morale = 100);

    Company& operator+=(const StatDelta& d);

    int getReputation() const { return reputation; }
    int getFollowers() const { return followers; }
    int getMorale() const { return morale; }
    bool isBankrupt() const { return reputation <= 0; }
};

std::ostream& operator<<(std::ostream& os, const Company& c);

#endif
