#pragma once

#include "SaveLoad.h"

#define BOARD_SIZE 12
#define LEFT 3
#define TOP 1
#define NAME_MAX_LEN 56 // UTF-8 buffer capacity: up to 14 four-byte characters

struct _POINT { int x; int y; int c; };

struct MatchStats {
	int player1Wins;
	int player1Losses;
	int player2Wins;
	int player2Losses;
	int draws;
};

extern _POINT _A[BOARD_SIZE][BOARD_SIZE];
extern bool _TURN;
extern int moveCount;
extern Move moves[BOARD_SIZE * BOARD_SIZE];
extern MatchStats g_matchStats;
extern char PLAYER1[NAME_MAX_LEN + 1];
extern char PLAYER2[NAME_MAX_LEN + 1];
extern const char* PLAYER1_NAME;
extern const char* PLAYER2_NAME;

void ResetData();
void recordMatchResult(int boardResult);
int TestBoard();
int toRecordResult(int boardResult);
