#include "Bot.h"

#include <algorithm>
#include <cmath>
#include <random>
#include <string.h>
#include <vector>

namespace {

constexpr int DIRECTIONS[4][2] = {
    { 0, 1 }, { 1, 0 }, { 1, 1 }, { 1, -1 }
};

bool InBoard(int row, int col) {
    return row >= 0 && row < BOARD_SIZE && col >= 0 && col < BOARD_SIZE;
}

bool IsWinningMove(const _POINT board[BOARD_SIZE][BOARD_SIZE], int row, int col, int mark) {
    if (board[row][col].c != 0) return false;

    for (const auto& direction : DIRECTIONS) {
        int count = 1;
        for (int sign : { -1, 1 }) {
            int r = row + direction[0] * sign;
            int c = col + direction[1] * sign;
            while (InBoard(r, c) && board[r][c].c == mark) {
                ++count;
                r += direction[0] * sign;
                c += direction[1] * sign;
            }
        }
        if (count >= 5) return true;
    }
    return false;
}

BotMove FindImmediateMove(const _POINT board[BOARD_SIZE][BOARD_SIZE], int mark) {
    for (int row = 0; row < BOARD_SIZE; ++row) {
        for (int col = 0; col < BOARD_SIZE; ++col) {
            if (IsWinningMove(board, row, col, mark)) return { row, col };
        }
    }
    return { -1, -1 };
}

int CenterScore(int row, int col) {
    const int center = BOARD_SIZE / 2;
    return 30 - 3 * (std::abs(row - center) + std::abs(col - center));
}

int NearbyPiecesScore(const _POINT board[BOARD_SIZE][BOARD_SIZE], int row, int col) {
    int score = 0;
    for (int dr = -2; dr <= 2; ++dr) {
        for (int dc = -2; dc <= 2; ++dc) {
            const int r = row + dr;
            const int c = col + dc;
            if ((dr != 0 || dc != 0) && InBoard(r, c) && board[r][c].c != 0) {
                const int distance = std::abs(dr) + std::abs(dc);
                score += distance == 1 ? 8 : (distance == 2 ? 4 : 1);
            }
        }
    }
    return score;
}

// Score the line shapes that would include a piece placed at this cell.
int PatternScore(const _POINT board[BOARD_SIZE][BOARD_SIZE], int row, int col, int mark) {
    int total = 0;
    for (const auto& direction : DIRECTIONS) {
        int count = 1;
        int openEnds = 0;

        for (int sign : { -1, 1 }) {
            int r = row + direction[0] * sign;
            int c = col + direction[1] * sign;
            while (InBoard(r, c) && board[r][c].c == mark) {
                ++count;
                r += direction[0] * sign;
                c += direction[1] * sign;
            }
            if (InBoard(r, c) && board[r][c].c == 0) ++openEnds;
        }

        if (count >= 5) total += 1000000;
        else if (count == 4) total += openEnds == 2 ? 50000 : (openEnds == 1 ? 9000 : 0);
        else if (count == 3) total += openEnds == 2 ? 2500 : (openEnds == 1 ? 350 : 0);
        else if (count == 2) total += openEnds == 2 ? 180 : (openEnds == 1 ? 30 : 0);
        else if (openEnds == 2) total += 5;
    }
    return total;
}

bool LeavesImmediateWin(const _POINT board[BOARD_SIZE][BOARD_SIZE], int row, int col, int botMark) {
    _POINT simulated[BOARD_SIZE][BOARD_SIZE];
    for (int r = 0; r < BOARD_SIZE; ++r) {
        for (int c = 0; c < BOARD_SIZE; ++c) simulated[r][c] = board[r][c];
    }
    simulated[row][col].c = botMark;

    for (int r = 0; r < BOARD_SIZE; ++r) {
        for (int c = 0; c < BOARD_SIZE; ++c) {
            if (IsWinningMove(simulated, r, c, -botMark)) return true;
        }
    }
    return false;
}

BotMove ChooseNormalMove(const _POINT board[BOARD_SIZE][BOARD_SIZE], int botMark) {
    BotMove move = FindImmediateMove(board, botMark);
    if (move.row >= 0) return move;

    move = FindImmediateMove(board, -botMark);
    if (move.row >= 0) return move;

    int bestScore = -1;
    std::vector<BotMove> bestMoves;
    for (int row = 0; row < BOARD_SIZE; ++row) {
        for (int col = 0; col < BOARD_SIZE; ++col) {
            if (board[row][col].c != 0) continue;
            const int score = NearbyPiecesScore(board, row, col) + CenterScore(row, col);
            if (score > bestScore) {
                bestScore = score;
                bestMoves.clear();
            }
            if (score == bestScore) bestMoves.push_back({ row, col });
        }
    }
    if (bestMoves.empty()) return { -1, -1 };

    static std::mt19937 randomEngine(std::random_device{}());
    std::uniform_int_distribution<int> pick(0, static_cast<int>(bestMoves.size()) - 1);
    return bestMoves[pick(randomEngine)];
}

BotMove ChooseHardMove(const _POINT board[BOARD_SIZE][BOARD_SIZE], int botMark) {
    BotMove move = FindImmediateMove(board, botMark);
    if (move.row >= 0) return move;

    move = FindImmediateMove(board, -botMark);
    if (move.row >= 0) return move;

    int bestScore = -1000000000;
    std::vector<BotMove> bestMoves;
    for (int row = 0; row < BOARD_SIZE; ++row) {
        for (int col = 0; col < BOARD_SIZE; ++col) {
            if (board[row][col].c != 0) continue;

            // Hard mode values its own threats and the threats it prevents.
            int score = PatternScore(board, row, col, botMark) * 2
                + PatternScore(board, row, col, -botMark)
                + NearbyPiecesScore(board, row, col) + CenterScore(row, col);
            if (LeavesImmediateWin(board, row, col, botMark)) score -= 10000000;

            if (score > bestScore) {
                bestScore = score;
                bestMoves.clear();
            }
            if (score == bestScore) bestMoves.push_back({ row, col });
        }
    }
    if (bestMoves.empty()) return { -1, -1 };

    static std::mt19937 randomEngine(std::random_device{}());
    std::uniform_int_distribution<int> pick(0, static_cast<int>(bestMoves.size()) - 1);
    return bestMoves[pick(randomEngine)];
}

} // namespace

BotMove ChooseBotMove(const _POINT board[BOARD_SIZE][BOARD_SIZE], int botMark, BotDifficulty difficulty) {
    if (difficulty == BotDifficulty::Normal) return ChooseNormalMove(board, botMark);
    return ChooseHardMove(board, botMark);
}

const char* BotSaveTag(BotDifficulty difficulty) {
    switch (difficulty) {
    case BotDifficulty::Normal: return "BOT_NORMAL";
    case BotDifficulty::Hard: return "BOT_HARD";
    }
    return "BOT_NORMAL";
}

const char* BotDisplayName(BotDifficulty difficulty) {
    switch (difficulty) {
    case BotDifficulty::Normal: return "Bot (Normal)";
    case BotDifficulty::Hard: return "Bot (Hard)";
    }
    return "Bot (Normal)";
}

bool ParseBotSaveTag(const char* value, BotDifficulty& difficulty) {
    if (value == nullptr) return false;
    if (strcmp(value, "BOT_EASY") == 0 || strcmp(value, "BOT_MEDIUM") == 0 ||
        strcmp(value, "BOT_NORMAL") == 0) difficulty = BotDifficulty::Normal;
    else if (strcmp(value, "BOT_HARD") == 0) difficulty = BotDifficulty::Hard;
    else return false;
    return true;
}
