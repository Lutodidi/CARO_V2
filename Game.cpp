#include <stdio.h>
#include <stdlib.h>
#include <cctype>
#include <conio.h>
#include <string>
#include <string.h>

#include "Board.h"
#include "Game.h"
#include "SaveLoad.h"

namespace {

bool inputOneName(const char* prompt, char* destination, const char* otherName) {
    char line[100];

    while (true) {
        printf_s("%s", prompt);
        if (fgets(line, sizeof(line), stdin) == nullptr) return false;

        size_t length = strcspn(line, "\r\n");
        if (length == sizeof(line) - 1) {
            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF) {}
        }
        line[length] = '\0';

        if (length == 0) {
            printf_s("Ten khong duoc de trong!\n");
            continue;
        }
        if (length > NAME_MAX_LEN) {
            printf_s("Ten toi da %d ky tu!\n", NAME_MAX_LEN);
            continue;
        }
        if (strcmp(line, otherName) == 0) {
            printf_s("Ten da ton tai, vui long chon ten khac!\n");
            continue;
        }

        strncpy_s(destination, NAME_MAX_LEN + 1, line, _TRUNCATE);
        return true;
    }
}

void GameLoop() {
    bool validEnter = true;
    while (1) {
        _COMMAND = toupper(_getch());
        if (_COMMAND == 27) {
            trySave(UNFINISHED);
            ExitGame();
            return;
        }

        if (_COMMAND == 'A') MoveLeft();
        else if (_COMMAND == 'W') MoveUp();
        else if (_COMMAND == 'S') MoveDown();
        else if (_COMMAND == 'D') MoveRight();
        else if (_COMMAND == 13) {
            int c = CheckBoard(_X, _Y);
            switch (c) {
            case -1:
                printf_s("X");
                recordMove(c);
                drawMoveCounts();
                break;
            case 1:
                printf_s("O");
                recordMove(c);
                drawMoveCounts();
                break;
            case 0:
                validEnter = false;
                break;
            }

            if (validEnter) {
                int boardResult = TestBoard();
                if (boardResult == -1 || boardResult == 1 || boardResult == 0) {
                    recordMatchResult(boardResult);
                    drawMoveCounts();
                }

                switch (ProcessFinish(boardResult)) {
                case -1:
                case 1:
                case 0:
                    trySave(toRecordResult(boardResult));
                    if (AskContinue() != 'Y') {
                        ExitGame();
                        return;
                    }

                    moveCount = 0;
                    StartGame();
                    break;
                }
            }
            validEnter = true;
        }
    }
}

void PlayNewGame() {
    g_openedIndex = -1;
    g_openedRecord = GameRecord();
    if (!inputPlayerNames()) return;
    moveCount = 0;
    StartGame();
    GameLoop();
}

void RestoreGame(const GameRecord& r) {
    strncpy_s(PLAYER1, sizeof(PLAYER1), r.player1.c_str(), _TRUNCATE);
    strncpy_s(PLAYER2, sizeof(PLAYER2), r.player2.c_str(), _TRUNCATE);

    system("cls");
    ResetData();
    DrawBoard(BOARD_SIZE);

    int board[MAX_BOARD_SIZE][MAX_BOARD_SIZE];
    rebuildBoard(r, board);

    for (int i = 0; i < BOARD_SIZE; i++) {
        for (int j = 0; j < BOARD_SIZE; j++) {
            if (board[i][j] == 0) continue;

            GotoXY(_A[i][j].x, _A[i][j].y);
            if (board[i][j] == 1) {
                _A[i][j].c = -1;
                printf_s("X");
            }
            else {
                _A[i][j].c = 1;
                printf_s("O");
            }
        }
    }

    moveCount = 0;
    for (size_t k = 0; k < r.moves.size(); k++) {
        moves[moveCount++] = r.moves[k];
    }

    _TURN = (nextPlayer(r) == 1);
    _X = _A[0][0].x;
    _Y = _A[0][0].y;
    drawMoveCounts();
    GotoXY(_X, _Y);
}

void DelAndSave() {
    system("cls");
    GameRecord records[100];
    int count = loadGameRecords(records, 100);

    showSavedGames();
    if (count <= 0) {
        printf("\nNhan phim bat ky de quay lai menu...");
        _getch();
        return;
    }

    printf("\nNhap STT van muon choi hoac xoa (0 = quay lai): ");
    std::string line;
    Readlines(stdin, line);
    int index = atoi(line.c_str());
    if (index < 1 || index > count) return;

    const GameRecord& record = records[index - 1];
    const char* playOption = record.result == UNFINISHED
        ? "Choi tiep"
        : "Choi van moi voi cung nguoi choi";
    printf_s("\n  1. %s\n  2. Xoa\n  0. Quay lai\nChon: ", playOption);
    int choice = _getch();

    if (choice == '1') {
        g_openedIndex = index - 1;
        g_openedRecord = record;

        if (record.result == UNFINISHED) {
            RestoreGame(record);
        }
        else {
            strncpy_s(PLAYER1, sizeof(PLAYER1), record.player1.c_str(), _TRUNCATE);
            strncpy_s(PLAYER2, sizeof(PLAYER2), record.player2.c_str(), _TRUNCATE);
            moveCount = 0;
            StartGame();
        }

        GameLoop();
    }
    else if (choice == '2') {
        printf("\n\n");
        deleteSavedGame(index);
        printf("\nNhan phim bat ky de tiep tuc...");
        _getch();
    }
}

int ShowMenu() {
    system("cls");
    printf("========== CARO ==========\n\n");
    printf("  1. Choi moi\n");
    printf("  2. Choi tiep van da luu\n");
    printf("  0. Thoat\n\n");
    printf("Chon: ");
    return _getch();
}

} // namespace

bool inputPlayerNames() {
    system("cls");
    printf_s("===== NHAP TEN NGUOI CHOI =====\n\n");
    return inputOneName("Nhap ten nguoi choi 1 (X): ", PLAYER1, "")
        && inputOneName("Nhap ten nguoi choi 2 (O): ", PLAYER2, PLAYER1);
}

int RunGame() {
    FixConsoleWindow();
    while (true) {
        int choice = ShowMenu();
        if (choice == '1') PlayNewGame();
        else if (choice == '2') DelAndSave();
        else if (choice == '0') return 0;
    }
}
