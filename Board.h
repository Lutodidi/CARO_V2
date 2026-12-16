#pragma once   // Tránh việc file .h bị include nhiều lần
#include "SaveLoad.h"
//HẰNG SỐ//
// Kích thước bàn cờ 12x12, vị trí bắt đầu vẽ bàn cờ
#define BOARD_SIZE 12
#define LEFT 3
#define TOP 1
#define PANEL_X 52
#define PANEL_Y 1
#define NAME_MAX_LEN 14

//KIỂU DỮ LIỆU
struct _POINT { int x; int y; int c; };

// BIẾN TOÀN CỤC
extern _POINT _A[BOARD_SIZE][BOARD_SIZE];
extern bool _TURN;
extern int _COMMAND;
extern int _X, _Y;
extern int moveCount;
extern Move moves[BOARD_SIZE * BOARD_SIZE];
extern char PLAYER1[NAME_MAX_LEN + 1];
extern char PLAYER2[NAME_MAX_LEN + 1];
extern const char* PLAYER1_NAME;
extern const char* PLAYER2_NAME;

//KHAI BÁO HÀM//
// Console
void FixConsoleWindow();          // Khóa console (không cho phóng to/kéo giãn)
void GotoXY(int x, int y);        // Di chuyển con trỏ tới tọa độ (x, y)

// Dữ liệu và vẽ bàn cờ
void ResetData();                 // Reset bàn cờ
void DrawBoard(int pSize);        // Vẽ bàn cờ
void drawMoveCounts();
void recordMatchResult(int boardResult);
bool inputPlayerNames();

// Điều khiển game
void StartGame();                 // Bắt đầu game
void GarbageCollect();            // Dọn dẹp bộ nhớ
void ExitGame();                  // Thoát game

// Kết quả
int ProcessFinish(int pWhoWin);   // Thông báo thắng/thua/hòa
int AskContinue();                // Hỏi có chơi tiếp không
int TestBoard();                  // Kiểm tra thắng/thua/hòa
int CheckBoard(int pX, int pY);   // Đánh dấu 1 ô

// Lưu ván đấu
void recordMove(int c);           // Ghi lại nước đi vừa đánh
int  toRecordResult(int boardResult);  // Đổi kết quả TestBoard() sang GameResult
void trySave(int result);         // Hỏi người chơi có muốn lưu không

// Di chuyển con trỏ (WASD)
void MoveRight();
void MoveLeft();
void MoveDown();
void MoveUp();
