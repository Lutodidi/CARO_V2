#pragma once

#include "Board.h"

enum class BotDifficulty {
    Normal,
    Hard
};

struct BotMove {
    int row;
    int col;
};

BotMove ChooseBotMove(const _POINT board[BOARD_SIZE][BOARD_SIZE], int botMark, BotDifficulty difficulty);
const char* BotSaveTag(BotDifficulty difficulty);
const char* BotDisplayName(BotDifficulty difficulty);
bool ParseBotSaveTag(const char* value, BotDifficulty& difficulty);
