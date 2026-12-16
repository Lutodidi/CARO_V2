#include "Board.h"

_POINT _A[BOARD_SIZE][BOARD_SIZE];
bool _TURN;
Move moves[BOARD_SIZE * BOARD_SIZE];
int moveCount = 0;
char PLAYER1[NAME_MAX_LEN + 1] = "Nguoi choi 1";
char PLAYER2[NAME_MAX_LEN + 1] = "Nguoi choi 2";
const char* PLAYER1_NAME = PLAYER1;
const char* PLAYER2_NAME = PLAYER2;
MatchStats g_matchStats = {};

void ResetData() {
	for (int row = 0; row < BOARD_SIZE; ++row) {
		for (int col = 0; col < BOARD_SIZE; ++col) {
			_A[row][col] = { LEFT + 4 * col, TOP + 2 * row, 0 };
		}
	}
	_TURN = true;
}

void recordMatchResult(int boardResult) {
	if (boardResult == -1) {
		++g_matchStats.player1Wins;
		++g_matchStats.player2Losses;
	}
	else if (boardResult == 1) {
		++g_matchStats.player2Wins;
		++g_matchStats.player1Losses;
	}
	else if (boardResult == 0) {
		++g_matchStats.draws;
	}
}

int TestBoard() {
	for (int row = 0; row < BOARD_SIZE; ++row) {
		for (int col = 0; col < BOARD_SIZE; ++col) {
			const int mark = _A[row][col].c;
			if (mark == 0) continue;

			const int directions[4][2] = { { 0, 1 }, { 1, 0 }, { 1, 1 }, { 1, -1 } };
			for (const auto& direction : directions) {
				const int endRow = row + direction[0] * 4;
				const int endCol = col + direction[1] * 4;
				if (endRow < 0 || endRow >= BOARD_SIZE || endCol < 0 || endCol >= BOARD_SIZE) continue;

				bool won = true;
				for (int step = 1; step <= 4; ++step) {
					if (_A[row + direction[0] * step][col + direction[1] * step].c != mark) {
						won = false;
						break;
					}
				}
				if (won) return mark;
			}
		}
	}

	for (int row = 0; row < BOARD_SIZE; ++row) {
		for (int col = 0; col < BOARD_SIZE; ++col) {
			if (_A[row][col].c == 0) return 2;
		}
	}
	return 0;
}

int toRecordResult(int boardResult) {
	if (boardResult == -1) return P1_WIN;
	if (boardResult == 1) return P2_WIN;
	if (boardResult == 0) return DRAW;
	return UNFINISHED;
}
