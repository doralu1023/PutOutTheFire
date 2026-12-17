#ifndef QUESTION_H
#define QUESTION_H

#include <string>

// 一題「留言題」的全部資料（依莉莉在架構文件中的設計）。
// DataLoader 讀 data/comments.json，每一筆 { ... } 建立一個 Question，
// 欄位名稱和 json 的 key 一一對應。Question 只負責資料，不用繼承；
// 網友類型造成的分數差異寫在 Commenter 子類別的 evaluate()。
class Question {
public:
    // 「回覆」答題的基本分數，四類網友共用，所以設成 static
    static const int CORRECT = 2;   // 答對加的形象分
    static const int WRONG = -1;    // 答錯的基本形象分，再依炎上值加重，見 Commenter::getWrongScore()

    Question();   // 數字設 0、字串設空字串

    // choice 是玩家輸入的 1–4，回傳 true 表示答對
    bool checkAnswer(int choice) const;

    // 答對時回復多少精神力，題目越難回復越多（終端機版和 GUI 版共用）
    int getHeal() const;

    // 取得第 i 個選項（i 是 1–4，內部轉成陣列的 0–3）；i 超出範圍回傳空字串
    std::string getOption(int i) const;

    // ---------- getter ----------
    int getId() const { return id; }
    int getDifficulty() const { return difficulty; }
    int getAnswer() const { return answer; }
    std::string getType() const { return type; }
    std::string getKeyword() const { return keyword; }
    std::string getQuestion() const { return question; }
    std::string getPostText() const { return postText; }
    std::string getPostZh() const { return postZh; }
    std::string getCommentText() const { return commentText; }
    std::string getCommentZh() const { return commentZh; }
    std::string getHint() const { return hint; }
    std::string getExplain() const { return explain; }
    std::string getAccountName() const { return accountName; }
    std::string getAccountHandle() const { return accountHandle; }
    std::string getCorrectReply() const { return correctReply; }
    std::string getCorrectReplyZh() const { return correctReplyZh; }
    std::string getCorrectNetizen() const { return correctNetizen; }
    std::string getCorrectNetizenZh() const { return correctNetizenZh; }
    std::string getWrongReply() const { return wrongReply; }
    std::string getWrongReplyZh() const { return wrongReplyZh; }
    std::string getWrongNetizen() const { return wrongNetizen; }
    std::string getWrongNetizenZh() const { return wrongNetizenZh; }

    // ---------- setter（給 DataLoader 填資料）----------
    void setId(int v) { id = v; }
    void setDifficulty(int v) { difficulty = v; }
    void setAnswer(int v) { answer = v; }
    void setType(const std::string& v) { type = v; }
    void setKeyword(const std::string& v) { keyword = v; }
    void setQuestion(const std::string& v) { question = v; }
    void setOption(int i, const std::string& v);   // i 是 1–4
    void setPostText(const std::string& v) { postText = v; }
    void setPostZh(const std::string& v) { postZh = v; }
    void setCommentText(const std::string& v) { commentText = v; }
    void setCommentZh(const std::string& v) { commentZh = v; }
    void setHint(const std::string& v) { hint = v; }
    void setExplain(const std::string& v) { explain = v; }
    void setAccountName(const std::string& v) { accountName = v; }
    void setAccountHandle(const std::string& v) { accountHandle = v; }
    void setCorrectReply(const std::string& v) { correctReply = v; }
    void setCorrectReplyZh(const std::string& v) { correctReplyZh = v; }
    void setCorrectNetizen(const std::string& v) { correctNetizen = v; }
    void setCorrectNetizenZh(const std::string& v) { correctNetizenZh = v; }
    void setWrongReply(const std::string& v) { wrongReply = v; }
    void setWrongReplyZh(const std::string& v) { wrongReplyZh = v; }
    void setWrongNetizen(const std::string& v) { wrongNetizen = v; }
    void setWrongNetizenZh(const std::string& v) { wrongNetizenZh = v; }

private:
    int id;              // 題目編號，存檔和錯題本用
    int difficulty;      // 難度 1–3
    int answer;          // 正確選項 1–4

    std::string type;         // "fan" / "troll" / "memer" / "flamer"
    std::string keyword;      // 這題考的網路用語
    std::string question;     // 回覆時顯示的題目
    std::string options[4];   // 四個選項，對應 json 的 option1–option4

    std::string postText;     // 原貼文（日文）
    std::string postZh;       // 貼文中文翻譯
    std::string commentText;  // 網友留言（日文）
    std::string commentZh;    // 留言中文翻譯

    std::string hint;         // 提示卡顯示的內容
    std::string explain;      // 答題後與錯題本複習時的解說
    std::string accountName;      // 官方帳號名稱，例如「月見坂事務所小編」
    std::string accountHandle;    // 帳號 ID，例如 tsukimizaka_staff

    // 答對／答錯時小編的回覆與網友的反應，各有外語原文和中文翻譯
    std::string correctReply, correctReplyZh;
    std::string correctNetizen, correctNetizenZh;
    std::string wrongReply, wrongReplyZh;
    std::string wrongNetizen, wrongNetizenZh;
};

#endif
