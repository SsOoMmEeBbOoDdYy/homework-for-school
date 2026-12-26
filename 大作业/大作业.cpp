// 井字棋人机对战系统
// 编译环境：Dev-C++ 5.11 / TDM-GCC 4.9.2，兼容 C++98，默认设置直接编译即可
// 编译命令：g++ -O2 -Wall -Wextra 大作业.cpp -o 大作业.exe
// 也兼容 C++11：g++ -std=c++11 -O2 -Wall -Wextra 大作业.cpp -o 大作业.exe
// 运行参数：--self-test 执行内置自动化测试；--compare 执行算法对比实验；--help 查看参数说明

#define NOMINMAX
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

static const int EMPTY = 0;
static const int X_MARK = 1;
static const int O_MARK = 2;
static const int WIN_SCORE = 10;
static const int SEARCH_INF = 1000000;
static const char *HISTORY_FILE = "tictactoe_history.txt";
static const char *HISTORY_TMP_FILE = "tictactoe_selftest_history.tmp";

// 8 条获胜连线；每一项是 3 个格子的 (行, 列) 坐标（下标从 0 开始）。
static const int WIN_LINES[8][3][2] = {
    {{0, 0}, {0, 1}, {0, 2}}, {{1, 0}, {1, 1}, {1, 2}},
    {{2, 0}, {2, 1}, {2, 2}}, {{0, 0}, {1, 0}, {2, 0}},
    {{0, 1}, {1, 1}, {2, 1}}, {{0, 2}, {1, 2}, {2, 2}},
    {{0, 0}, {1, 1}, {2, 2}}, {{0, 2}, {1, 1}, {2, 0}}
};

enum Strategy {
    RANDOM_STRATEGY = 0,
    MINIMAX_STRATEGY = 1,
    ALPHABETA_STRATEGY = 2
};

enum InputStatus {
    INPUT_OK = 0,
    INPUT_CANCEL = 1,
    INPUT_EOF = 2
};

// ---------------------------------------------------------------------------
// 通用小工具
// ---------------------------------------------------------------------------

static string trimText(const string &text) {
    size_t begin = 0;
    while (begin < text.size() && isspace(static_cast<unsigned char>(text[begin]))) {
        ++begin;
    }
    size_t end = text.size();
    while (end > begin && isspace(static_cast<unsigned char>(text[end - 1]))) {
        --end;
    }
    return text.substr(begin, end - begin);
}

static void replaceAllText(string &text, const string &from, const string &to) {
    if (from.empty()) {
        return;
    }
    size_t pos = 0;
    while ((pos = text.find(from, pos)) != string::npos) {
        text.replace(pos, from.size(), to);
        pos += to.size();
    }
}

static int otherMark(int mark) {
    return mark == X_MARK ? O_MARK : X_MARK;
}

static char markCharacter(int mark) {
    if (mark == X_MARK) {
        return 'X';
    }
    if (mark == O_MARK) {
        return 'O';
    }
    return '.';
}

static string positionText(int move) {
    ostringstream out;
    out << "第 " << (move / 3 + 1) << " 行第 " << (move % 3 + 1) << " 列";
    return out.str();
}

static string strategyToken(Strategy strategy) {
    if (strategy == RANDOM_STRATEGY) {
        return "RANDOM";
    }
    if (strategy == MINIMAX_STRATEGY) {
        return "MINIMAX";
    }
    return "ALPHABETA";
}

static bool strategyFromToken(const string &token, Strategy &strategy) {
    if (token == "RANDOM") {
        strategy = RANDOM_STRATEGY;
        return true;
    }
    if (token == "MINIMAX") {
        strategy = MINIMAX_STRATEGY;
        return true;
    }
    if (token == "ALPHABETA") {
        strategy = ALPHABETA_STRATEGY;
        return true;
    }
    return false;
}

static string strategyDisplay(Strategy strategy) {
    if (strategy == RANDOM_STRATEGY) {
        return "随机落子";
    }
    if (strategy == MINIMAX_STRATEGY) {
        return "极小极大搜索";
    }
    return "Alpha-Beta 搜索";
}

static string resultDisplay(const string &result) {
    if (result == "HUMAN_WIN") {
        return "玩家胜";
    }
    if (result == "COMPUTER_WIN") {
        return "电脑胜";
    }
    return "平局";
}

static string formatRecordId(int id) {
    ostringstream out;
    out << setw(4) << setfill('0') << id;
    return out.str();
}

static string formatSignedScore(int score) {
    ostringstream out;
    if (score > 0) {
        out << "+";
    }
    out << score;
    return out.str();
}

static string formatCount(long long value) {
    bool negative = value < 0;
    if (negative) {
        value = -value;
    }
    string digits;
    do {
        digits.push_back(static_cast<char>('0' + value % 10));
        value /= 10;
    } while (value > 0);
    string result;
    size_t firstGroup = digits.size() % 3;
    if (firstGroup == 0) {
        firstGroup = 3;
    }
    for (size_t i = 0; i < digits.size(); ++i) {
        if (i >= firstGroup && (i - firstGroup) % 3 == 0) {
            result.push_back(',');
        }
        result.push_back(digits[digits.size() - 1 - i]);
    }
    if (negative) {
        result.insert(result.begin(), '-');
    }
    return result;
}

static string currentTimeText() {
    time_t now = time(NULL);
    tm *local = localtime(&now);
    char buffer[32];
    if (local == NULL || strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", local) == 0) {
        return "未知时间";
    }
    return string(buffer);
}

// ---------------------------------------------------------------------------
// 棋盘判断的公共函数（供游戏类、搜索类和测试共用）
// ---------------------------------------------------------------------------

static int boardWinner(const int board[3][3]) {
    for (int line = 0; line < 8; ++line) {
        int mark = board[WIN_LINES[line][0][0]][WIN_LINES[line][0][1]];
        if (mark == EMPTY) {
            continue;
        }
        if (board[WIN_LINES[line][1][0]][WIN_LINES[line][1][1]] == mark &&
            board[WIN_LINES[line][2][0]][WIN_LINES[line][2][1]] == mark) {
            return mark;
        }
    }
    return EMPTY;
}

static bool boardIsFull(const int board[3][3]) {
    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 3; ++col) {
            if (board[row][col] == EMPTY) {
                return false;
            }
        }
    }
    return true;
}

static void boardFromRows(const char * const rows[3], int board[3][3]) {
    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 3; ++col) {
            char ch = rows[row][col];
            if (ch == 'X') {
                board[row][col] = X_MARK;
            } else if (ch == 'O') {
                board[row][col] = O_MARK;
            } else {
                board[row][col] = EMPTY;
            }
        }
    }
}

static bool sameBoard(const int first[3][3], const int second[3][3]) {
    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 3; ++col) {
            if (first[row][col] != second[row][col]) {
                return false;
            }
        }
    }
    return true;
}

// ---------------------------------------------------------------------------
// 游戏状态类：二维数组保存棋盘，humanMark_ 与 computerMark_ 记录先后手
// ---------------------------------------------------------------------------

class TicTacToeGame {
private:
    int board_[3][3];
    int humanMark_;
    int computerMark_;
    int turn_;
    Strategy computerStrategy_;

public:
    TicTacToeGame() {
        startNewGame(true, MINIMAX_STRATEGY);
    }

    void startNewGame(bool humanFirst, Strategy strategy) {
        for (int row = 0; row < 3; ++row) {
            for (int col = 0; col < 3; ++col) {
                board_[row][col] = EMPTY;
            }
        }
        if (humanFirst) {
            humanMark_ = X_MARK;
            computerMark_ = O_MARK;
        } else {
            humanMark_ = O_MARK;
            computerMark_ = X_MARK;
        }
        // 无论谁先手，X 总是本局先行动的一方。
        turn_ = X_MARK;
        computerStrategy_ = strategy;
    }

    int getCell(int row, int col) const {
        return board_[row][col];
    }

    void copyBoard(int out[3][3]) const {
        for (int row = 0; row < 3; ++row) {
            for (int col = 0; col < 3; ++col) {
                out[row][col] = board_[row][col];
            }
        }
    }

    bool inBounds(int row, int col) const {
        return row >= 0 && row < 3 && col >= 0 && col < 3;
    }

    bool isBoardFull() const {
        return boardIsFull(board_);
    }

    int winnerMark() const {
        return boardWinner(board_);
    }

    bool isGameOver() const {
        return winnerMark() != EMPTY || isBoardFull();
    }

    bool isDraw() const {
        return winnerMark() == EMPTY && isBoardFull();
    }

    bool isLegalMove(int row, int col) const {
        return !isGameOver() && inBounds(row, col) && board_[row][col] == EMPTY;
    }

    // 只接受合法落子。落子后把 turn_ 交给对方；终局后的调用会在上面被拒绝。
    bool playMove(int row, int col) {
        if (!isLegalMove(row, col)) {
            return false;
        }
        board_[row][col] = turn_;
        turn_ = otherMark(turn_);
        return true;
    }

    bool isHumanTurn() const {
        return !isGameOver() && turn_ == humanMark_;
    }

    bool isComputerTurn() const {
        return !isGameOver() && turn_ == computerMark_;
    }

    int getTurn() const {
        return turn_;
    }

    int getHumanMark() const {
        return humanMark_;
    }

    int getComputerMark() const {
        return computerMark_;
    }

    Strategy getComputerStrategy() const {
        return computerStrategy_;
    }
};

// ---------------------------------------------------------------------------
// 搜索类：静态评分从电脑视角定义（电脑胜 +10，电脑负 -10，和棋 0）
// ---------------------------------------------------------------------------

struct SearchResult {
    int move;
    int score;
    long long nodes;
    bool alphaBeta;

    SearchResult() : move(-1), score(0), nodes(0), alphaBeta(false) {}
};

class SearchEngine {
private:
    unsigned int rngState_;

    // xorshift32 伪随机数生成器，不依赖 C++11 的 <random>。
    unsigned int nextRandom() {
        unsigned int x = rngState_;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        rngState_ = x;
        return x;
    }

    // 返回当前局面在“电脑视角”下的最终评分。
    // player 是当前轮到落子的一方。countNode 在进入函数时加 1（根节点的计数由 chooseBest 完成）。
    static int search(int board[3][3], int player, int computerMark,
                      bool useAlphaBeta, int alpha, int beta, long long &countNode) {
        ++countNode;

        const int winner = boardWinner(board);
        if (winner != EMPTY) {
            return winner == computerMark ? WIN_SCORE : -WIN_SCORE;
        }
        if (boardIsFull(board)) {
            return 0;
        }

        const bool maximizing = (player == computerMark);
        int best = maximizing ? -SEARCH_INF : SEARCH_INF;

        // 固定按行优先顺序枚举：(0,0) -> (0,1) -> ... -> (2,2)。
        for (int row = 0; row < 3; ++row) {
            for (int col = 0; col < 3; ++col) {
                if (board[row][col] != EMPTY) {
                    continue;
                }

                board[row][col] = player;  // 试探性落子
                const int value = search(board, otherMark(player), computerMark,
                                         useAlphaBeta, alpha, beta, countNode);
                board[row][col] = EMPTY;   // 撤销试探落子，恢复原棋盘

                if (maximizing) {
                    if (value > best) {
                        best = value;
                    }
                    if (useAlphaBeta && best > alpha) {
                        alpha = best;
                    }
                } else {
                    if (value < best) {
                        best = value;
                    }
                    if (useAlphaBeta && best < beta) {
                        beta = best;
                    }
                }

                if (useAlphaBeta && beta <= alpha) {
                    break;  // Alpha-Beta 剪枝
                }
            }
            if (useAlphaBeta && beta <= alpha) {
                break;
            }
        }
        return best;
    }

public:
    SearchEngine() : rngState_(0x9E3779B9u) {
        unsigned int seedValue = static_cast<unsigned int>(time(NULL));
#ifdef _WIN32
        seedValue ^= static_cast<unsigned int>(GetTickCount());
        seedValue ^= static_cast<unsigned int>(GetCurrentProcessId()) * 2654435761u;
#else
        seedValue ^= static_cast<unsigned int>(clock());
#endif
        seed(seedValue);
    }

    void seed(unsigned int value) {
        rngState_ = (value == 0u) ? 0x9E3779B9u : value;
    }

    // 随机策略：在全部空位中等概率选择一个。
    int chooseRandom(const int board[3][3]) {
        vector<int> moves;
        for (int row = 0; row < 3; ++row) {
            for (int col = 0; col < 3; ++col) {
                if (board[row][col] == EMPTY) {
                    moves.push_back(row * 3 + col);
                }
            }
        }
        if (moves.empty()) {
            return -1;
        }
        if (moves.size() == 1) {
            return moves[0];
        }

        // 拒绝采样：只接受 32 位随机数范围中能被空位数整除的部分，避免取模偏差。
        const unsigned int count = static_cast<unsigned int>(moves.size());
        const unsigned int limit = (0xFFFFFFFFu / count) * count;
        unsigned int value = 0;
        do {
            value = nextRandom();
        } while (value >= limit);
        return moves[static_cast<size_t>(value % count)];
    }

    // 搜索策略。评分始终从 computerMark 的视角定义：
    //   computerMark 胜利 = +10；computerMark 失败 = -10；和棋 = 0。
    // 电脑回合取子节点最大值，玩家回合取子节点最小值。
    // 原始 board 不会被修改：所有递归都在局部副本上落子和恢复。
    static SearchResult chooseBest(const int board[3][3], int player,
                                   int computerMark, bool useAlphaBeta) {
        SearchResult result;
        result.alphaBeta = useAlphaBeta;

        const bool maximizing = (player == computerMark);
        int alpha = -SEARCH_INF;
        int beta = SEARCH_INF;
        int bestScore = maximizing ? -SEARCH_INF : SEARCH_INF;

        int work[3][3];
        for (int row = 0; row < 3; ++row) {
            for (int col = 0; col < 3; ++col) {
                work[row][col] = board[row][col];
            }
        }

        result.nodes = 1;  // 搜索根节点也计入节点数

        for (int row = 0; row < 3; ++row) {
            for (int col = 0; col < 3; ++col) {
                if (work[row][col] != EMPTY) {
                    continue;
                }

                const int move = row * 3 + col;
                work[row][col] = player;
                const int value = search(work, otherMark(player), computerMark,
                                         useAlphaBeta, alpha, beta, result.nodes);
                work[row][col] = EMPTY;

                if (maximizing) {
                    if (value > bestScore) {
                        bestScore = value;
                        result.move = move;
                    }
                    if (useAlphaBeta && bestScore > alpha) {
                        alpha = bestScore;
                    }
                } else {
                    if (value < bestScore) {
                        bestScore = value;
                        result.move = move;
                    }
                    if (useAlphaBeta && bestScore < beta) {
                        beta = bestScore;
                    }
                }

                // 根节点在标准窗口下也可能提前结束搜索；平局时不会替换先前动作。
                if (useAlphaBeta && beta <= alpha) {
                    break;
                }
            }
            if (useAlphaBeta && beta <= alpha) {
                break;
            }
        }

        if (result.move != -1) {
            result.score = bestScore;
        }
        return result;
    }
};

// ---------------------------------------------------------------------------
// 对局记录与持久化：文本格式，每条记录都经过完整合法性校验
// ---------------------------------------------------------------------------

struct GameRecord {
    int id;
    string time;
    bool humanFirst;
    Strategy strategy;
    string result;          // HUMAN_WIN / COMPUTER_WIN / DRAW
    vector<int> moves;      // 0..8，按落子先后保存

    GameRecord() : id(0), humanFirst(true), strategy(MINIMAX_STRATEGY) {}
};

static bool isValidRecord(const GameRecord &record) {
    if (record.id <= 0 || record.time.empty()) {
        return false;
    }
    if (record.result != "HUMAN_WIN" && record.result != "COMPUTER_WIN" && record.result != "DRAW") {
        return false;
    }
    if (record.moves.empty() || record.moves.size() > 9) {
        return false;
    }

    const int humanMark = record.humanFirst ? X_MARK : O_MARK;
    int board[3][3];
    memset(board, 0, sizeof(board));
    int turn = X_MARK;

    for (size_t i = 0; i < record.moves.size(); ++i) {
        const int move = record.moves[i];
        if (move < 0 || move >= 9) {
            return false;
        }
        const int row = move / 3;
        const int col = move % 3;
        if (board[row][col] != EMPTY) {
            return false;
        }
        board[row][col] = turn;

        const int winner = boardWinner(board);
        if (winner != EMPTY) {
            if (i + 1 != record.moves.size()) {
                return false;  // 胜局后不能再有落子
            }
            const string expected = (winner == humanMark) ? "HUMAN_WIN" : "COMPUTER_WIN";
            return record.result == expected;
        }

        if (boardIsFull(board)) {
            return i + 1 == record.moves.size() && record.result == "DRAW";
        }
        if (i + 1 == record.moves.size()) {
            return false;  // 未结束的对局不应作为完整记录出现
        }
        turn = otherMark(turn);
    }
    return false;
}

class HistoryStore {
private:
    string path_;
    int skipped_;

    static bool parseBlock(const vector<string> &lines, GameRecord &record) {
        map<string, string> fields;
        for (size_t i = 0; i < lines.size(); ++i) {
            const string &line = lines[i];
            const size_t split = line.find_first_of(" \t");
            if (split == string::npos) {
                return false;
            }
            const string key = line.substr(0, split);
            const string value = trimText(line.substr(split + 1));
            if (key != "ID" && key != "TIME" && key != "HUMAN" &&
                key != "STRATEGY" && key != "RESULT" && key != "MOVES") {
                return false;
            }
            if (value.empty() || fields.find(key) != fields.end()) {
                return false;
            }
            fields[key] = value;
        }
        if (fields.size() != 6) {
            return false;
        }

        istringstream idStream(fields["ID"]);
        int id = 0;
        string extra;
        if (!(idStream >> id) || id <= 0 || (idStream >> extra)) {
            return false;
        }

        Strategy strategy = MINIMAX_STRATEGY;
        if (!strategyFromToken(fields["STRATEGY"], strategy)) {
            return false;
        }

        const string human = fields["HUMAN"];
        if (human != "FIRST" && human != "SECOND") {
            return false;
        }

        vector<int> moves;
        istringstream moveStream(fields["MOVES"]);
        int fileMove = 0;
        while (moveStream >> fileMove) {
            if (fileMove < 1 || fileMove > 9) {
                return false;
            }
            moves.push_back(fileMove - 1);
        }
        if (!moveStream.eof()) {
            return false;
        }

        record.id = id;
        record.time = fields["TIME"];
        record.humanFirst = (human == "FIRST");
        record.strategy = strategy;
        record.result = fields["RESULT"];
        record.moves = moves;
        return isValidRecord(record);
    }

public:
    explicit HistoryStore(const string &path) : path_(path), skipped_(0) {}

    string path() const {
        return path_;
    }

    int skipped() const {
        return skipped_;
    }

    bool load(vector<GameRecord> &records, string *warning) {
        records.clear();
        skipped_ = 0;

        ifstream in(path_.c_str());
        if (!in.is_open()) {
            if (warning != NULL) {
                warning->clear();
            }
            return true;  // 尚无存档不是错误
        }

        set<int> usedIds;
        vector<string> block;
        bool inBlock = false;
        string line;
        while (getline(in, line)) {
            if (!line.empty() && line[line.size() - 1] == '\r') {
                line.erase(line.size() - 1);
            }
            const string text = trimText(line);
            if (text.empty() || text[0] == '#') {
                continue;
            }
            if (text == "BEGIN_GAME") {
                if (inBlock) {
                    ++skipped_;
                }
                inBlock = true;
                block.clear();
            } else if (text == "END_GAME") {
                if (!inBlock) {
                    continue;
                }
                GameRecord record;
                if (parseBlock(block, record) && usedIds.find(record.id) == usedIds.end()) {
                    usedIds.insert(record.id);
                    records.push_back(record);
                } else {
                    ++skipped_;
                }
                inBlock = false;
                block.clear();
            } else if (inBlock) {
                block.push_back(text);
            }
        }
        if (inBlock) {
            ++skipped_;
        }

        if (warning != NULL) {
            if (skipped_ == 0) {
                warning->clear();
            } else {
                ostringstream message;
                message << "存档中有 " << skipped_ << " 条记录格式无效，已忽略（其余记录仍可回放）。";
                *warning = message.str();
            }
        }
        return true;
    }

    int nextId() {
        vector<GameRecord> records;
        load(records, NULL);
        int maximum = 0;
        for (size_t i = 0; i < records.size(); ++i) {
            maximum = max(maximum, records[i].id);
        }
        return maximum + 1;
    }

    bool append(const GameRecord &record, string &error) {
        error.clear();
        if (!isValidRecord(record)) {
            error = "对局记录未通过完整性校验";
            return false;
        }

        bool hasContent = false;
        char lastCharacter = '\n';
        ifstream check(path_.c_str(), ios::binary);
        if (check.is_open()) {
            check.seekg(0, ios::end);
            const streampos size = check.tellg();
            hasContent = (size > static_cast<streampos>(0));
            if (hasContent) {
                check.seekg(-1, ios::end);
                check.get(lastCharacter);
            }
        }
        check.close();

        ofstream out(path_.c_str(), ios::out | ios::app | ios::binary);
        if (!out.is_open()) {
            error = "无法打开存档文件 " + path_;
            return false;
        }
        if (!hasContent) {
            out << "# TicTacToe History v1\n";
        } else if (lastCharacter != '\n') {
            out << "\n";
        }

        out << "BEGIN_GAME\n";
        out << "ID " << record.id << "\n";
        out << "TIME " << record.time << "\n";
        out << "HUMAN " << (record.humanFirst ? "FIRST" : "SECOND") << "\n";
        out << "STRATEGY " << strategyToken(record.strategy) << "\n";
        out << "RESULT " << record.result << "\n";
        out << "MOVES";
        for (size_t i = 0; i < record.moves.size(); ++i) {
            out << " " << (record.moves[i] + 1);
        }
        out << "\nEND_GAME\n";
        out.flush();
        if (!out.good()) {
            error = "写入存档文件失败：" + path_;
            return false;
        }
        return true;
    }
};

// ---------------------------------------------------------------------------
// 控制台界面
// ---------------------------------------------------------------------------

static void setupConsole() {
#ifdef _WIN32
    // 源码与输出均为 UTF-8，让旧版控制台按 UTF-8 读写，避免中文乱码。
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif
}

static void readInput(const string &prompt, string &line, InputStatus &status) {
    cout << prompt << flush;
    if (!getline(cin, line)) {
        cout << "\n";
        status = INPUT_EOF;
        return;
    }
    if (!line.empty() && line[line.size() - 1] == '\r') {
        line.erase(line.size() - 1);
    }
    status = INPUT_OK;
}

static bool parseSingleInt(const string &text, int &value) {
    istringstream in(text);
    int number = 0;
    string extra;
    if (!(in >> number) || (in >> extra)) {
        return false;
    }
    value = number;
    return true;
}

static bool parseCoordinateInput(const string &line, int &row, int &col) {
    string cleaned = line;
    replaceAllText(cleaned, "，", " ");
    replaceAllText(cleaned, "；", " ");
    replaceAllText(cleaned, "（", " ");
    replaceAllText(cleaned, "）", " ");
    for (size_t i = 0; i < cleaned.size(); ++i) {
        const char ch = cleaned[i];
        if (ch == ',' || ch == ';' || ch == '(' || ch == ')' || ch == '[' || ch == ']') {
            cleaned[i] = ' ';
        }
    }
    istringstream in(cleaned);
    int parsedRow = 0;
    int parsedCol = 0;
    string extra;
    if (!(in >> parsedRow >> parsedCol) || (in >> extra)) {
        return false;
    }
    row = parsedRow;
    col = parsedCol;
    return true;
}

static void printBoard(const int board[3][3]) {
    cout << "\n      1   2   3\n";
    cout << "   +---+---+---+\n";
    for (int row = 0; row < 3; ++row) {
        cout << " " << (row + 1) << " |";
        for (int col = 0; col < 3; ++col) {
            cout << " " << markCharacter(board[row][col]) << " |";
        }
        cout << "\n";
        cout << "   +---+---+---+\n";
    }
}

static void printBanner() {
    cout << "\n================================================================\n";
    cout << "                    井字棋人机对战系统\n";
    cout << "================================================================\n";
}

static void printMainMenu() {
    cout << "\n------------------------- 主菜单 -------------------------\n";
    cout << "  [1] 开始新对局              [2] 回放历史对局\n";
    cout << "  [3] 算法与规则说明          [4] 对比两种搜索算法\n";
    cout << "  [5] 退出系统\n";
    cout << "-----------------------------------------------------------\n";
}

static InputStatus pauseForMenu() {
    string line;
    InputStatus status = INPUT_OK;
    readInput("按回车返回主菜单...", line, status);
    return status == INPUT_EOF ? INPUT_EOF : INPUT_CANCEL;
}

static void printRules() {
    cout << "\n======================== 算法与规则说明 ========================\n";
    cout << "【规则】\n";
    cout << "  棋盘为 3×3。玩家与电脑轮流在空位落子；横、竖或对角线先连成\n";
    cout << "  三个相同棋子的一方获胜。若 9 格全部下满且无人三连，则为和棋。\n";
    cout << "  玩家先手时执 X，电脑后手执 O；玩家后手时执 O，电脑先手执 X。\n";
    cout << "\n【操作】\n";
    cout << "  落子输入“行 列”，例如 2 3 表示第 2 行第 3 列；行列均从 1 开始。\n";
    cout << "  也支持 2,3 或 (2,3)。越界、重复落子、非数字输入都会被拒绝。\n";
    cout << "  在对局中落子提示处输入 q 可放弃本局；未完成的对局不会保存。\n";
    cout << "\n【电脑策略】\n";
    cout << "  1. 随机落子：从全部空位中等概率选一个位置。\n";
    cout << "  2. 极小极大搜索：按固定行列顺序枚举后续合法落子，递归到胜、\n";
    cout << "     负或和棋；不剪枝，完整访问博弈树。\n";
    cout << "  3. Alpha-Beta 搜索：沿用相同评分、动作顺序与平局取舍规则，\n";
    cout << "     通过 alpha/beta 上下界剪去不可能影响决策的分支。\n";
    cout << "\n【评分从哪一方定义】\n";
    cout << "  所有终局评分都从电脑视角定义：电脑胜 +10，电脑负 -10，和棋 0。\n";
    cout << "  轮到电脑时在子节点中取最大值（max），轮到玩家时取最小值（min）。\n";
    cout << "  因此正分表示对电脑有利，负分表示对电脑不利。\n";
    cout << "\n【状态恢复】\n";
    cout << "  搜索只操作棋盘的局部副本。每次试探落子后，递归返回就立即把该格\n";
    cout << "  恢复为 EMPTY；无论是否发生剪枝都会恢复，所以调用前后原始棋盘一致。\n";
    cout << "\n【存档与回放】\n";
    cout << "  每局结束后自动追加保存到 tictactoe_history.txt，主菜单 [2] 可按\n";
    cout << "  编号选择历史对局，并逐手回放。读取时还会校验落子是否重复、胜局\n";
    cout << "  后是否继续落子，以及保存的结果是否与棋盘一致。\n";
    cout << "==============================================================\n";
}

// 兼容 C++98 的计时：Windows 下用高精度性能计数器，其他平台退回 clock()。
static double currentSeconds() {
#ifdef _WIN32
    LARGE_INTEGER frequency;
    LARGE_INTEGER counter;
    QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&counter);
    return static_cast<double>(counter.QuadPart) / static_cast<double>(frequency.QuadPart);
#else
    return static_cast<double>(clock()) / static_cast<double>(CLOCKS_PER_SEC);
#endif
}

static double elapsedMilliseconds(double startSeconds) {
    return (currentSeconds() - startSeconds) * 1000.0;
}

static void showAlgorithmComparison() {
    struct DemoPosition {
        const char *title;
        const char *rows[3];
        int player;
        int computerMark;
    };

    const DemoPosition positions[] = {
        {"空棋盘（电脑执 X 先手）", {"...", "...", "..."}, X_MARK, X_MARK},
        {"一步获胜（电脑执 O）", {"XOX", "OO.", "X.."}, O_MARK, O_MARK},
        {"必须防守横线（电脑执 O）", {"XX.", "O.X", "XOO"}, O_MARK, O_MARK},
        {"后手应对（玩家先占上边中点）", {".X.", "...", "..."}, O_MARK, O_MARK},
        {"必须防守对角线（电脑执 O）", {".X.", "XXO", "OOX"}, O_MARK, O_MARK}
    };
    const int positionCount = static_cast<int>(sizeof(positions) / sizeof(positions[0]));

    cout << "\n==================== 极小极大 vs Alpha-Beta 对比实验 ====================\n";
    cout << "统一约定：双方都按 (1,1),(1,2),...,(3,3) 的固定顺序枚举；评分从电脑视角定义；\n";
    cout << "节点数包含搜索根节点，并用“进入一次递归 search”计 1 个节点。\n";

    long long totalMinimaxNodes = 0;
    long long totalAlphaNodes = 0;
    int consistentCount = 0;

    for (int i = 0; i < positionCount; ++i) {
        int board[3][3];
        boardFromRows(positions[i].rows, board);

        cout << "\n[" << (i + 1) << "] " << positions[i].title << "\n";
        printBoard(board);

        double begin = currentSeconds();
        const SearchResult minimax = SearchEngine::chooseBest(
            board, positions[i].player, positions[i].computerMark, false);
        const double minimaxMs = elapsedMilliseconds(begin);

        begin = currentSeconds();
        const SearchResult alphaBeta = SearchEngine::chooseBest(
            board, positions[i].player, positions[i].computerMark, true);
        const double alphaMs = elapsedMilliseconds(begin);

        const bool consistent = (minimax.move == alphaBeta.move && minimax.score == alphaBeta.score);
        if (consistent) {
            ++consistentCount;
        }
        totalMinimaxNodes += minimax.nodes;
        totalAlphaNodes += alphaBeta.nodes;

        cout << "  极小极大  ：落子 " << positionText(minimax.move)
             << "，评分 " << formatSignedScore(minimax.score)
             << "，节点数 " << formatCount(minimax.nodes)
             << "，用时 " << fixed << setprecision(3) << minimaxMs << " ms\n";
        cout << "  Alpha-Beta：落子 " << positionText(alphaBeta.move)
             << "，评分 " << formatSignedScore(alphaBeta.score)
             << "，节点数 " << formatCount(alphaBeta.nodes)
             << "，用时 " << fixed << setprecision(3) << alphaMs << " ms\n";
        cout << "  结果一致性：" << (consistent ? "一致（选择的落子与评分都相同）" : "不一致") << "\n";
    }

    double reduction = 0.0;
    if (totalMinimaxNodes > 0) {
        reduction = 100.0 * static_cast<double>(totalMinimaxNodes - totalAlphaNodes) /
                    static_cast<double>(totalMinimaxNodes);
    }
    cout << "\n汇总：\n";
    cout << "  一致局面数：" << consistentCount << " / " << positionCount << "\n";
    cout << "  极小极大累计节点数：" << formatCount(totalMinimaxNodes) << "\n";
    cout << "  Alpha-Beta 累计节点数：" << formatCount(totalAlphaNodes) << "\n";
    cout << "  节点数减少比例：" << fixed << setprecision(2) << reduction << "%\n";
    cout << "  说明：剪枝后访问的节点更少，但在这些测试局面中落子及评分仍与不剪枝版本相同。\n";
}

static InputStatus playNewGame(SearchEngine &engine, HistoryStore &store) {
    bool humanFirst = false;
    Strategy strategy = MINIMAX_STRATEGY;

    while (true) {
        cout << "\n==================== 新对局设置：先后手 ====================\n";
        cout << "  [1] 玩家先手，执 X（先落子）\n";
        cout << "  [2] 玩家后手，执 O（电脑先落子）\n";
        cout << "  [0] 返回主菜单\n";

        string line;
        InputStatus status = INPUT_OK;
        readInput("请选择先后手：", line, status);
        if (status == INPUT_EOF) {
            return INPUT_EOF;
        }
        int choice = 0;
        if (!parseSingleInt(trimText(line), choice)) {
            cout << "输入无效，请输入 0、1 或 2。\n";
            continue;
        }
        if (choice == 0) {
            return INPUT_CANCEL;
        }
        if (choice == 1) {
            humanFirst = true;
            break;
        }
        if (choice == 2) {
            humanFirst = false;
            break;
        }
        cout << "输入无效，请输入 0、1 或 2。\n";
    }

    while (true) {
        cout << "\n==================== 新对局设置：电脑策略 ====================\n";
        cout << "  [1] 随机落子（从空位中等概率选择）\n";
        cout << "  [2] 极小极大搜索（完整枚举，不剪枝）\n";
        cout << "  [3] Alpha-Beta 搜索（剪枝，评分与动作顺序同 [2]）\n";
        cout << "  [0] 返回主菜单\n";

        string line;
        InputStatus status = INPUT_OK;
        readInput("请选择电脑策略：", line, status);
        if (status == INPUT_EOF) {
            return INPUT_EOF;
        }
        int choice = 0;
        if (!parseSingleInt(trimText(line), choice)) {
            cout << "输入无效，请输入 0、1、2 或 3。\n";
            continue;
        }
        if (choice == 0) {
            return INPUT_CANCEL;
        }
        if (choice == 1) {
            strategy = RANDOM_STRATEGY;
            break;
        }
        if (choice == 2) {
            strategy = MINIMAX_STRATEGY;
            break;
        }
        if (choice == 3) {
            strategy = ALPHABETA_STRATEGY;
            break;
        }
        cout << "输入无效，请输入 0、1、2 或 3。\n";
    }

    TicTacToeGame game;
    game.startNewGame(humanFirst, strategy);

    cout << "\n==================== 对局开始 ====================\n";
    cout << "玩家：" << (humanFirst ? "先手，执 X" : "后手，执 O")
         << "；电脑：" << (humanFirst ? "后手，执 O" : "先手，执 X")
         << "；电脑策略：" << strategyDisplay(strategy) << "\n";

    vector<int> moves;
    int lastMove = -1;
    int lastMark = EMPTY;

    while (!game.isGameOver()) {
        int board[3][3];
        game.copyBoard(board);

        if (lastMove != -1) {
            cout << "\n上一手：" << (lastMark == game.getHumanMark() ? "玩家" : "电脑")
                 << " " << markCharacter(lastMark) << " -> " << positionText(lastMove) << "。\n";
        }
        printBoard(board);

        if (game.isHumanTurn()) {
            string line;
            InputStatus status = INPUT_OK;
            readInput("轮到你落子，请输入“行 列”（例如 2 3；输入 q 放弃本局）：", line, status);
            if (status == INPUT_EOF) {
                cout << "输入结束，本局未完成，不保存。\n";
                return INPUT_EOF;
            }
            const string text = trimText(line);
            if (text == "q" || text == "Q") {
                cout << "已放弃本局，未完成对局不会保存。\n";
                return INPUT_OK;
            }

            int row = 0;
            int col = 0;
            if (!parseCoordinateInput(text, row, col)) {
                cout << "输入格式无效：请输入两个 1~3 的整数，例如 2 3。\n";
                continue;
            }
            if (row < 1 || row > 3 || col < 1 || col > 3) {
                cout << "落子位置超出范围：行和列都必须是 1~3。\n";
                continue;
            }
            if (!game.isLegalMove(row - 1, col - 1)) {
                cout << "该位置已有棋子，请选择空位。\n";
                continue;
            }

            const int move = (row - 1) * 3 + (col - 1);
            game.playMove(row - 1, col - 1);
            moves.push_back(move);
            lastMove = move;
            lastMark = game.getHumanMark();
            cout << "你已落子：" << positionText(move) << "。\n";
        } else {
            int move = -1;
            if (strategy == RANDOM_STRATEGY) {
                move = engine.chooseRandom(board);
                if (move >= 0) {
                    cout << "电脑 [随机落子] 落子：" << positionText(move) << "。\n";
                }
            } else {
                const double begin = currentSeconds();
                const SearchResult result = SearchEngine::chooseBest(
                    board, game.getTurn(), game.getComputerMark(),
                    strategy == ALPHABETA_STRATEGY);
                const double milliseconds = elapsedMilliseconds(begin);
                move = result.move;
                if (move >= 0) {
                    cout << "电脑 [" << strategyDisplay(strategy) << "] 落子："
                         << positionText(move)
                         << "；评分 " << formatSignedScore(result.score) << "（从电脑视角）"
                         << "；搜索节点 " << formatCount(result.nodes)
                         << "；用时 " << fixed << setprecision(3) << milliseconds << " ms。\n";
                }
            }

            if (move < 0) {
                cout << "[错误] 电脑没有可落子的位置，本局未保存。\n";
                return INPUT_OK;
            }
            game.playMove(move / 3, move % 3);
            moves.push_back(move);
            lastMove = move;
            lastMark = game.getComputerMark();
        }
    }

    int board[3][3];
    game.copyBoard(board);
    cout << "\n==================== 对局结束 ====================\n";
    printBoard(board);

    string resultLabel;
    string resultToken;
    if (game.winnerMark() == game.getHumanMark()) {
        resultLabel = "你赢了！";
        resultToken = "HUMAN_WIN";
    } else if (game.winnerMark() == game.getComputerMark()) {
        resultLabel = "电脑获胜！";
        resultToken = "COMPUTER_WIN";
    } else {
        resultLabel = "棋盘已满，平局。";
        resultToken = "DRAW";
    }
    cout << resultLabel << "\n";

    GameRecord record;
    record.id = store.nextId();
    record.time = currentTimeText();
    record.humanFirst = humanFirst;
    record.strategy = strategy;
    record.result = resultToken;
    record.moves = moves;

    string error;
    if (store.append(record, error)) {
        cout << "对局已自动保存为编号 " << formatRecordId(record.id)
             << "，可在主菜单选择 [2] 回放。\n";
    } else {
        cout << "[警告] 对局未能保存：" << error << "\n";
    }
    return INPUT_OK;
}

static InputStatus replayRecord(const GameRecord &record) {
    cout << "\n==================== 回放对局 #" << formatRecordId(record.id)
         << " ====================\n";
    cout << "时间：" << record.time
         << " | " << (record.humanFirst ? "玩家先手（X），电脑后手（O）" : "电脑先手（X），玩家后手（O）")
         << "\n电脑策略：" << strategyDisplay(record.strategy)
         << " | 结果：" << resultDisplay(record.result)
         << " | 总手数：" << record.moves.size() << "\n";

    int board[3][3];
    memset(board, 0, sizeof(board));
    cout << "\n初始棋盘：";
    printBoard(board);

    int turn = X_MARK;
    const int humanMark = record.humanFirst ? X_MARK : O_MARK;
    for (size_t i = 0; i < record.moves.size(); ++i) {
        string line;
        InputStatus status = INPUT_OK;
        readInput("按回车查看下一手（输入 q 停止回放）：", line, status);
        if (status == INPUT_EOF) {
            cout << "输入结束，停止回放。\n";
            return INPUT_EOF;
        }
        const string text = trimText(line);
        if (text == "q" || text == "Q") {
            cout << "已停止回放。\n";
            return INPUT_OK;
        }

        const int move = record.moves[i];
        const int row = move / 3;
        const int col = move % 3;
        board[row][col] = turn;
        cout << "\n第 " << (i + 1) << " 手：" << (turn == humanMark ? "玩家" : "电脑")
             << "（" << markCharacter(turn) << "）落子于 " << positionText(move) << "。\n";
        printBoard(board);
        turn = otherMark(turn);
    }
    cout << "\n回放结束：" << resultDisplay(record.result) << "。\n";
    return INPUT_OK;
}

static InputStatus replayFromHistory(HistoryStore &store) {
    vector<GameRecord> records;
    string warning;
    store.load(records, &warning);
    if (!warning.empty()) {
        cout << "\n[提示] " << warning << "\n";
    }
    if (records.empty()) {
        cout << "\n暂无历史对局。完成一局后系统会自动保存。\n";
        return pauseForMenu();
    }

    cout << "\n==================== 历史对局列表 ====================\n";
    cout << "存档文件：" << store.path() << "（共 " << records.size() << " 局）\n";
    for (size_t i = 0; i < records.size(); ++i) {
        const GameRecord &record = records[i];
        cout << "编号 " << formatRecordId(record.id)
             << " | " << record.time
             << " | " << (record.humanFirst ? "玩家先手（X）" : "玩家后手（O）")
             << " | 电脑：" << strategyDisplay(record.strategy)
             << " | " << resultDisplay(record.result)
             << " | " << record.moves.size() << " 手\n";
    }

    while (true) {
        string line;
        InputStatus status = INPUT_OK;
        readInput("\n请输入要回放的编号（输入 0 返回主菜单）：", line, status);
        if (status == INPUT_EOF) {
            return INPUT_EOF;
        }
        const string text = trimText(line);
        if (text == "0") {
            return INPUT_CANCEL;
        }
        int id = 0;
        if (!parseSingleInt(text, id) || id <= 0) {
            cout << "输入无效，请输入列表中的编号或 0。\n";
            continue;
        }

        const GameRecord *selected = NULL;
        for (size_t i = 0; i < records.size(); ++i) {
            if (records[i].id == id) {
                selected = &records[i];
                break;
            }
        }
        if (selected == NULL) {
            cout << "未找到编号 " << id << "，请重新输入。\n";
            continue;
        }
        return replayRecord(*selected);
    }
}

// ---------------------------------------------------------------------------
// 内置自动化测试（--self-test）
// ---------------------------------------------------------------------------

class SelfTest {
private:
    int passed_;
    int failed_;

    void check(bool condition, const string &name) {
        if (condition) {
            ++passed_;
            cout << "[通过] " << name << "\n";
        } else {
            ++failed_;
            cout << "[失败] " << name << "\n";
        }
    }

    bool exploreOpponentResponses(int board[3][3], int turn, int computerMark,
                                  bool useAlphaBeta, long long &leaves, int &computerMoves) {
        const int winner = boardWinner(board);
        if (winner != EMPTY) {
            ++leaves;
            return winner == computerMark;
        }
        if (boardIsFull(board)) {
            ++leaves;
            return true;
        }

        if (turn == computerMark) {
            const SearchResult result = SearchEngine::chooseBest(
                board, turn, computerMark, useAlphaBeta);
            if (result.move < 0) {
                return false;
            }
            ++computerMoves;
            const int row = result.move / 3;
            const int col = result.move % 3;
            board[row][col] = turn;
            const bool safe = exploreOpponentResponses(
                board, otherMark(turn), computerMark, useAlphaBeta, leaves, computerMoves);
            board[row][col] = EMPTY;
            return safe;
        }

        bool allSafe = true;
        for (int row = 0; row < 3; ++row) {
            for (int col = 0; col < 3; ++col) {
                if (board[row][col] != EMPTY) {
                    continue;
                }
                board[row][col] = turn;  // 枚举玩家的每一种合法应对
                const bool safe = exploreOpponentResponses(
                    board, otherMark(turn), computerMark, useAlphaBeta, leaves, computerMoves);
                board[row][col] = EMPTY;
                if (!safe) {
                    allSafe = false;
                }
            }
        }
        return allSafe;
    }

    // 从空盘出发遍历所有可达的未终局局面（按棋盘+行动方去重），逐一比较两种搜索。
    void checkAllReachableStates(int board[3][3], int turn, set<int> &visited,
                                 int &checkedStates, bool &allConsistent) {
        int key = (turn == X_MARK) ? 0 : 1;
        for (int row = 0; row < 3; ++row) {
            for (int col = 0; col < 3; ++col) {
                key = key * 3 + board[row][col];
            }
        }
        if (visited.find(key) != visited.end()) {
            return;
        }
        visited.insert(key);

        if (boardWinner(board) != EMPTY || boardIsFull(board)) {
            return;
        }

        int before[3][3];
        memcpy(before, board, sizeof(before));
        // 当前行动方就作为电脑：X 回合对应电脑先手，O 回合对应电脑后手。
        const SearchResult minimax = SearchEngine::chooseBest(board, turn, turn, false);
        const SearchResult alphaBeta = SearchEngine::chooseBest(board, turn, turn, true);
        ++checkedStates;
        if (minimax.move < 0 || minimax.move != alphaBeta.move ||
            minimax.score != alphaBeta.score || alphaBeta.nodes > minimax.nodes ||
            !sameBoard(before, board)) {
            allConsistent = false;
        }

        for (int row = 0; row < 3; ++row) {
            for (int col = 0; col < 3; ++col) {
                if (board[row][col] != EMPTY) {
                    continue;
                }
                board[row][col] = turn;
                checkAllReachableStates(board, otherMark(turn), visited,
                                        checkedStates, allConsistent);
                board[row][col] = EMPTY;
            }
        }
    }

    void testRules() {
        cout << "\n--- 1. 先后手、合法落子与胜负判断 ---\n";
        TicTacToeGame game;
        game.startNewGame(true, MINIMAX_STRATEGY);
        check(game.getHumanMark() == X_MARK && game.getComputerMark() == O_MARK &&
              game.isHumanTurn() && !game.isComputerTurn(),
              "先手设置：玩家执 X 并先行");

        game.startNewGame(false, RANDOM_STRATEGY);
        check(game.getHumanMark() == O_MARK && game.getComputerMark() == X_MARK &&
              game.isComputerTurn() && !game.isHumanTurn(),
              "后手设置：玩家执 O，电脑执 X 并先行");

        game.startNewGame(true, MINIMAX_STRATEGY);
        check(game.isLegalMove(0, 0) && game.isLegalMove(2, 2) &&
              !game.isLegalMove(-1, 0) && !game.isLegalMove(0, 3) &&
              !game.isLegalMove(3, 2),
              "合法落子检查：空位合法，越界位置非法");

        const bool firstMoveAccepted = game.playMove(0, 0);
        const int turnAfterMove = game.getTurn();
        const bool duplicateRejected = !game.playMove(0, 0);
        check(firstMoveAccepted && game.getCell(0, 0) == X_MARK &&
              turnAfterMove == O_MARK && duplicateRejected &&
              game.getCell(0, 0) == X_MARK && game.getTurn() == O_MARK,
              "占位检查：落子后该格被占用；重复落子被拒绝且状态不变");

        game.startNewGame(true, MINIMAX_STRATEGY);
        game.playMove(0, 0);
        game.playMove(1, 0);
        game.playMove(0, 1);
        game.playMove(1, 1);
        const bool winningMove = game.playMove(0, 2);
        check(winningMove && game.winnerMark() == X_MARK && game.isGameOver() &&
              !game.isDraw() && !game.isLegalMove(2, 2),
              "一步获胜：横向三连判胜，终局后拒绝继续落子");

        bool allLinesOk = true;
        for (int mark = X_MARK; mark <= O_MARK; ++mark) {
            for (int line = 0; line < 8; ++line) {
                int board[3][3];
                memset(board, 0, sizeof(board));
                for (int k = 0; k < 3; ++k) {
                    board[WIN_LINES[line][k][0]][WIN_LINES[line][k][1]] = mark;
                }
                if (boardWinner(board) != mark) {
                    allLinesOk = false;
                }
            }
        }
        check(allLinesOk, "胜局检测：横、竖、两条对角线共 8 条连线，X/O 均判定正确");

        game.startNewGame(true, MINIMAX_STRATEGY);
        const int drawMoves[9][2] = {
            {0, 0}, {0, 1}, {0, 2}, {1, 1}, {1, 0},
            {2, 0}, {2, 2}, {1, 2}, {2, 1}
        };
        bool drawSequenceOk = true;
        for (int i = 0; i < 9; ++i) {
            if (!game.playMove(drawMoves[i][0], drawMoves[i][1])) {
                drawSequenceOk = false;
            }
            if (i < 8 && (game.winnerMark() != EMPTY || game.isGameOver())) {
                drawSequenceOk = false;
            }
        }
        check(drawSequenceOk && game.isBoardFull() && game.isDraw() &&
              game.winnerMark() == EMPTY && game.isGameOver(),
              "和棋判断：9 格下满、无人三连且终局");
    }

    void testSearch() {
        cout << "\n--- 2. 随机/搜索策略、评分与棋盘恢复 ---\n";

        const int winBoard[3][3] = {
            {X_MARK, O_MARK, X_MARK},
            {O_MARK, O_MARK, EMPTY},
            {X_MARK, EMPTY, EMPTY}
        };
        bool winOk = true;
        for (int mode = 0; mode < 2; ++mode) {
            int before[3][3];
            memcpy(before, winBoard, sizeof(before));
            const SearchResult result = SearchEngine::chooseBest(
                winBoard, O_MARK, O_MARK, mode == 1);
            if (result.move != 5 || result.score != WIN_SCORE || !sameBoard(before, winBoard)) {
                winOk = false;
            }
        }
        check(winOk, "一步获胜：两种搜索都选择 (2,3) 立即获胜，评分 +10，且棋盘未被改动");

        const int blockBoard[3][3] = {
            {X_MARK, X_MARK, EMPTY},
            {O_MARK, EMPTY, X_MARK},
            {X_MARK, O_MARK, O_MARK}
        };
        bool blockOk = true;
        for (int mode = 0; mode < 2; ++mode) {
            int before[3][3];
            memcpy(before, blockBoard, sizeof(before));
            const SearchResult result = SearchEngine::chooseBest(
                blockBoard, O_MARK, O_MARK, mode == 1);
            if (result.move != 2 || result.score != 0 || !sameBoard(before, blockBoard)) {
                blockOk = false;
            }
        }
        check(blockOk, "必须防守：电脑堵住玩家横线威胁 (1,3)，评分 0，且棋盘未被改动");

        const int losingBoard[3][3] = {
            {X_MARK, X_MARK, EMPTY},
            {EMPTY, O_MARK, EMPTY},
            {X_MARK, O_MARK, EMPTY}
        };
        const SearchResult mustLose = SearchEngine::chooseBest(
            losingBoard, O_MARK, O_MARK, false);
        check(mustLose.score == -WIN_SCORE && mustLose.move >= 0,
              "评分方向：玩家形成两个同时威胁时，电脑必败，从电脑视角评分为 -10");

        const int fullDrawBoard[3][3] = {
            {X_MARK, O_MARK, X_MARK},
            {X_MARK, O_MARK, O_MARK},
            {O_MARK, X_MARK, X_MARK}
        };
        const SearchResult noMoveMinimax = SearchEngine::chooseBest(
            fullDrawBoard, O_MARK, O_MARK, false);
        const SearchResult noMoveAlpha = SearchEngine::chooseBest(
            fullDrawBoard, O_MARK, O_MARK, true);
        check(noMoveMinimax.move == -1 && noMoveAlpha.move == -1,
              "满盘和棋：没有合法动作时搜索返回 move = -1");

        const char *demo[5][3] = {
            {"...", "...", "..."},
            {"XOX", "OO.", "X.."},
            {"XX.", "O.X", "XOO"},
            {".X.", "...", "..."},
            {".X.", "XXO", "OOX"}
        };
        const int players[5] = {X_MARK, O_MARK, O_MARK, O_MARK, O_MARK};
        bool compareOk = true;
        long long emptyMinimaxNodes = -1;
        long long emptyAlphaNodes = -1;
        for (int i = 0; i < 5; ++i) {
            int board[3][3];
            boardFromRows(demo[i], board);
            int before[3][3];
            memcpy(before, board, sizeof(before));
            const SearchResult full = SearchEngine::chooseBest(board, players[i], players[i], false);
            const SearchResult alpha = SearchEngine::chooseBest(board, players[i], players[i], true);
            if (full.move != alpha.move || full.score != alpha.score ||
                alpha.nodes > full.nodes || !sameBoard(before, board)) {
                compareOk = false;
            }
            if (i == 0) {
                emptyMinimaxNodes = full.nodes;
                emptyAlphaNodes = alpha.nodes;
            }
        }
        check(compareOk, "结果一致性：5 个对照局面中，两种搜索的落子、评分一致；Alpha-Beta 节点数不超过极小极大，且原始棋盘均保持不变");
        check(emptyMinimaxNodes > 0 && emptyAlphaNodes > 0 &&
              emptyAlphaNodes < emptyMinimaxNodes,
              "剪枝有效性：空棋盘同序搜索时，Alpha-Beta 节点数严格少于极小极大（" +
              formatCount(emptyAlphaNodes) + " < " + formatCount(emptyMinimaxNodes) + "）");

        int emptyBoard[3][3];
        memset(emptyBoard, 0, sizeof(emptyBoard));
        set<int> visitedStates;
        int checkedStates = 0;
        bool allStatesConsistent = true;
        checkAllReachableStates(emptyBoard, X_MARK, visitedStates,
                                checkedStates, allStatesConsistent);
        check(allStatesConsistent && checkedStates == 4520,
              "全状态一致性：从空盘可达的全部 4,520 个未终局局面中，两种搜索的落子与评分完全一致，Alpha-Beta 节点数不增加且棋盘全部恢复");

        int randomBoard[3][3] = {
            {X_MARK, EMPTY, O_MARK},
            {EMPTY, X_MARK, EMPTY},
            {O_MARK, EMPTY, EMPTY}
        };
        int beforeRandom[3][3];
        memcpy(beforeRandom, randomBoard, sizeof(beforeRandom));
        SearchEngine randomEngine;
        randomEngine.seed(20261223u);
        set<int> distinctMoves;
        bool allRandomLegal = true;
        for (int i = 0; i < 500; ++i) {
            const int move = randomEngine.chooseRandom(randomBoard);
            if (move < 0 || move >= 9 || randomBoard[move / 3][move % 3] != EMPTY) {
                allRandomLegal = false;
            } else {
                distinctMoves.insert(move);
            }
        }
        check(allRandomLegal && distinctMoves.size() >= 4 && sameBoard(beforeRandom, randomBoard),
              "随机策略：500 次抽样都落在合法空位、出现多个可选位置，且没有改动棋盘");
    }

    void testExhaustiveOpponentReplies() {
        cout << "\n--- 3. 枚举玩家的全部合法应对，检查电脑是否避免失败 ---\n";
        for (int mode = 0; mode < 2; ++mode) {
            for (int computerFirst = 0; computerFirst < 2; ++computerFirst) {
                int board[3][3];
                memset(board, 0, sizeof(board));
                const int computerMark = computerFirst ? X_MARK : O_MARK;
                long long leaves = 0;
                int computerMoves = 0;
                const bool safe = exploreOpponentResponses(
                    board, X_MARK, computerMark, mode == 1, leaves, computerMoves);
                ostringstream name;
                name << "完全应对枚举：" << (mode == 1 ? "Alpha-Beta" : "极小极大")
                     << "，电脑" << (computerFirst ? "先手" : "后手")
                     << "；玩家所有应对共到达 " << leaves << " 个终局，电脑落子 " << computerMoves << " 次，未发现玩家获胜";
                check(safe && leaves > 0 && computerMoves > 0, name.str());
            }
        }
    }

    void testHistoryAndInput() {
        cout << "\n--- 4. 存档回放、损坏记录与输入解析 ---\n";
        remove(HISTORY_TMP_FILE);
        HistoryStore store(HISTORY_TMP_FILE);
        vector<GameRecord> records;
        string warning;
        const bool emptyLoad = store.load(records, &warning) && records.empty();

        GameRecord first;
        first.id = 1;
        first.time = "2026-01-01 00:00:00";
        first.humanFirst = true;
        first.strategy = MINIMAX_STRATEGY;
        first.result = "HUMAN_WIN";
        const int firstMoves[] = {0, 3, 1, 4, 2};
        first.moves.assign(firstMoves, firstMoves + 5);

        GameRecord second;
        second.id = 2;
        second.time = "2026-01-01 00:01:00";
        second.humanFirst = false;
        second.strategy = ALPHABETA_STRATEGY;
        second.result = "DRAW";
        const int secondMoves[] = {0, 1, 2, 4, 3, 6, 8, 5, 7};
        second.moves.assign(secondMoves, secondMoves + 9);

        string error;
        const bool savedFirst = store.append(first, error);
        const bool savedSecond = store.append(second, error);
        const bool loaded = store.load(records, &warning);
        bool roundTrip = emptyLoad && savedFirst && savedSecond && loaded &&
                         records.size() == 2 && store.skipped() == 0 && warning.empty();
        if (roundTrip) {
            roundTrip = records[0].id == 1 && records[0].humanFirst &&
                        records[0].strategy == MINIMAX_STRATEGY &&
                        records[0].result == "HUMAN_WIN" &&
                        records[0].moves == first.moves &&
                        records[1].id == 2 && !records[1].humanFirst &&
                        records[1].strategy == ALPHABETA_STRATEGY &&
                        records[1].result == "DRAW" && records[1].moves == second.moves;
        }
        check(roundTrip, "存档往返：两条不同先后手/策略/结果的记录写入后能完整读回");
        check(store.nextId() == 3, "编号递增：已有 1、2 号记录时，下一局编号为 3");

        ofstream corrupt(HISTORY_TMP_FILE, ios::app);
        corrupt << "\nBEGIN_GAME\nID 99\nEND_GAME\n";
        corrupt.close();
        records.clear();
        const bool skippedLoad = store.load(records, &warning);
        check(skippedLoad && records.size() == 2 && store.skipped() == 1 &&
              !warning.empty() && store.nextId() == 3,
              "损坏记录处理：忽略不完整记录、保留有效记录并给出提示，不占用新编号");

        GameRecord duplicate = first;
        duplicate.id = 3;
        duplicate.moves.clear();
        duplicate.moves.push_back(0);
        duplicate.moves.push_back(0);
        duplicate.result = "HUMAN_WIN";
        string invalidError;
        const bool duplicateRejected = !store.append(duplicate, invalidError) && !invalidError.empty();
        GameRecord wrongResult = first;
        wrongResult.id = 3;
        wrongResult.result = "DRAW";
        const bool wrongResultRejected = !store.append(wrongResult, invalidError) && !invalidError.empty();
        check(duplicateRejected && wrongResultRejected,
              "记录校验：拒绝重复落子、与棋盘不符的胜负结果");

        int row = 0;
        int col = 0;
        bool parseOk = parseCoordinateInput("2 3", row, col) && row == 2 && col == 3;
        parseOk = parseOk && parseCoordinateInput("2,3", row, col) && row == 2 && col == 3;
        parseOk = parseOk && parseCoordinateInput("(2, 3)", row, col) && row == 2 && col == 3;
        parseOk = parseOk && parseCoordinateInput(" 2，3 ", row, col) && row == 2 && col == 3;
        bool rejectOk = true;
        if (parseCoordinateInput("abc", row, col) ||
            parseCoordinateInput("2", row, col) ||
            parseCoordinateInput("2 3 4", row, col) ||
            parseCoordinateInput("2 x", row, col)) {
            rejectOk = false;
        }
        int menuChoice = 0;
        rejectOk = rejectOk && parseSingleInt("3", menuChoice) && menuChoice == 3;
        if (parseSingleInt("3 4", menuChoice) || parseSingleInt("x", menuChoice)) {
            rejectOk = false;
        }
        check(parseOk && rejectOk,
              "输入解析：空格/逗号/括号均可分隔坐标，拒绝缺项、非数字和多余内容");

        remove(HISTORY_TMP_FILE);
    }

public:
    SelfTest() : passed_(0), failed_(0) {}

    bool run() {
        cout << "==================== 井字棋内置自动化测试 ====================\n";
        testRules();
        testSearch();
        testExhaustiveOpponentReplies();
        testHistoryAndInput();
        cout << "\n============================================================\n";
        cout << "测试汇总：通过 " << passed_ << " 项，失败 " << failed_ << " 项。\n";
        return failed_ == 0;
    }
};

// ---------------------------------------------------------------------------
// 入口
// ---------------------------------------------------------------------------

static void printArgumentHelp() {
    cout << "井字棋人机对战系统（C++11 控制台程序）\n";
    cout << "直接运行：进入交互式主菜单\n";
    cout << "--compare：运行极小极大与 Alpha-Beta 的节点数对比实验后退出\n";
    cout << "--self-test：运行内置自动化测试后退出（全部通过时退出码为 0）\n";
    cout << "--help：显示本帮助\n";
}

int main(int argc, char *argv[]) {
    setupConsole();
    ios::sync_with_stdio(false);
    cin.tie(NULL);

    if (argc > 1) {
        const string argument = argv[1];
        if (argument == "--self-test") {
            SelfTest tests;
            return tests.run() ? 0 : 1;
        }
        if (argument == "--compare") {
            showAlgorithmComparison();
            return 0;
        }
        if (argument == "--help") {
            printArgumentHelp();
            return 0;
        }
        cout << "未知参数：" << argument << "\n";
        printArgumentHelp();
        return 2;
    }

    printBanner();
    SearchEngine engine;
    HistoryStore store(HISTORY_FILE);

    while (true) {
        printMainMenu();
        string line;
        InputStatus status = INPUT_OK;
        readInput("请选择功能 [1-5]：", line, status);
        if (status == INPUT_EOF) {
            cout << "输入结束，程序退出。\n";
            break;
        }

        int choice = 0;
        if (!parseSingleInt(trimText(line), choice)) {
            cout << "输入无效，请输入 1~5 中的数字。\n";
            continue;
        }

        if (choice == 1) {
            status = playNewGame(engine, store);
            if (status == INPUT_EOF) {
                cout << "输入结束，程序退出。\n";
                break;
            }
        } else if (choice == 2) {
            status = replayFromHistory(store);
            if (status == INPUT_EOF) {
                cout << "输入结束，程序退出。\n";
                break;
            }
        } else if (choice == 3) {
            printRules();
            status = pauseForMenu();
            if (status == INPUT_EOF) {
                cout << "输入结束，程序退出。\n";
                break;
            }
        } else if (choice == 4) {
            showAlgorithmComparison();
            status = pauseForMenu();
            if (status == INPUT_EOF) {
                cout << "输入结束，程序退出。\n";
                break;
            }
        } else if (choice == 5) {
            cout << "感谢使用，再见！\n";
            break;
        } else {
            cout << "输入无效，请输入 1~5 中的数字。\n";
        }
    }
    return 0;
}
