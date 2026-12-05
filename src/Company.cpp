#include "Company.h"

// ---------- StatDelta ----------

StatDelta::StatDelta(int r, int f, int m)
  : reputation(r), followers(f), morale(m) {}

StatDelta StatDelta::operator+(const StatDelta& other) const {
    return StatDelta(reputation + other.reputation,
                     followers + other.followers,
                     morale + other.morale);
}

StatDelta& StatDelta::operator+=(const StatDelta& other) {
    reputation += other.reputation;
    followers += other.followers;
    morale += other.morale;
    return *this;
}

bool StatDelta::operator==(const StatDelta& other) const {
    return reputation == other.reputation
        && followers == other.followers
        && morale == other.morale;
}

std::ostream& operator<<(std::ostream& os, const StatDelta& d) {
    os << "形象 " << d.reputation
       << "／粉絲 " << d.followers
       << "／士氣 " << d.morale;
    return os;
}

// ---------- Company ----------

Company::Company(int reputation, int followers, int morale)
  : reputation(reputation), followers(followers), morale(morale) {}

Company& Company::operator+=(const StatDelta& d) {
    reputation += d.reputation;
    followers += d.followers;
    morale += d.morale;
    // TODO（朵拉）：決定數值要不要設上下限，例如士氣最多 100、粉絲不低於 0
    return *this;
}

std::ostream& operator<<(std::ostream& os, const Company& c) {
    os << "形象 " << c.getReputation()
       << "／粉絲 " << c.getFollowers()
       << "／士氣 " << c.getMorale();
    return os;
}
