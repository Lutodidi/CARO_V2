#include <stdio.h>
#include <string.h>
#include <time.h>
#include <string>
#include <vector>
#include "SaveLoad.h"
int g_openedIndex = -1;
GameRecord g_openedRecord;


//Hàm tiện ích
//chuyển giây thành định dạng ngày/tháng/năm và giờ/phút/giây
//Kiểm tra tên trùng
bool nameExists(const char* name) {
    vector<GameRecord> ds = ReadAllRecords();

    for (size_t i = 0; i < ds.size(); i++) {
        if (ds[i].name == name) {
            return true;
        }
    }
    return false;
}

//Hỏi lưu khi thoát
//Chơi tiếp từ trận đấu đã lưu
void rebuildBoard(const GameRecord& r, int board[MAX_BOARD_SIZE][MAX_BOARD_SIZE])
{
    for (int i = 0; i < r.boardSize; i++)
    {
        for (int j = 0; j < r.boardSize; j++)
        {
            board[i][j] = 0;
        }
    }

    for (size_t k = 0; k < r.moves.size(); k++)
    {
        const Move& m = r.moves[k];
        board[m.row][m.col] = m.player;
    }
}

int nextPlayer(const GameRecord& r) {
    if (r.moves.empty()) return 1;
    return r.moves.back().player == 1 ? 2 : 1;
}

////////////////////////



// Định dạng mỗi bản ghi:
//   name / player1 / player2
//   result savedTime boardSize moveCount
//   row col player   (lặp moveCount dòng)

void writeRecord(FILE* fp, const GameRecord& record) {
    fprintf_s(fp, "%s\n%s\n%s\n", record.name.c_str(), record.player1.c_str(), record.player2.c_str());
    fprintf_s(fp, "%d %lld %d %d\n", record.result, (long long)record.savedTime, record.boardSize, (int)record.moves.size());

    for (size_t i = 0; i < record.moves.size(); i++) {
        fprintf_s(fp, "%d %d %d\n", record.moves[i].row, record.moves[i].col, record.moves[i].player);
    }
}

bool saveRecordTo(const GameRecord& record, const char* path) {
    FILE* fp = nullptr;
    if (fopen_s(&fp, path, "a") != 0 || fp == nullptr) {
        return false;
    }

    fprintf_s(fp, "%s\n%s\n%s\n", record.name.c_str(), record.player1.c_str(), record.player2.c_str());
    fprintf_s(fp, "%d %lld %d %d\n", record.result, (long long)record.savedTime, record.boardSize, (int)record.moves.size());

    for (size_t i = 0; i < record.moves.size(); i++) {
        fprintf_s(fp, "%d %d %d\n", record.moves[i].row, record.moves[i].col, record.moves[i].player);
    }

    fclose(fp);
    return true;
}

bool saveRecord(const GameRecord& record) {
    FILE* fp = nullptr;
    if (fopen_s(&fp, SAVE_FILE.c_str(), "a") != 0 || fp == nullptr) {
        return false;
    }
    writeRecord(fp, record);

    fclose(fp);
    return true;
}

bool saveAllRecords(const vector<GameRecord>& list) {
    FILE* fp = nullptr;
    if (fopen_s(&fp, SAVE_TEMP_FILE.c_str(), "w") != 0 || fp == nullptr) {
        return false;
    }
    fclose(fp);

    for (size_t i = 0; i < list.size(); i++) {
        if (!saveRecordTo(list[i], SAVE_TEMP_FILE.c_str())) {
            remove(SAVE_TEMP_FILE.c_str());
            return false;
        }
    }

    remove(SAVE_FILE.c_str());
    return rename(SAVE_TEMP_FILE.c_str(), SAVE_FILE.c_str()) == 0;
}

bool deleteRecord(int index) {
    vector<GameRecord> list = ReadAllRecords();
    if (index < 0 || index >=(int)list.size()) {
        return false;
    }

    list.erase(list.begin() + index);
    return saveAllRecords(list);
}

// Ghi 1 bản ghi vào file fp đã được mở sẵn (dùng chung cho nhiều hàm)


// Thay bản ghi thứ index (đếm từ 0) bằng record, rồi ghi lại cả file
// Update record thứ index, trả về true nếu thành công, false nếu lỗi
bool updateRecord(int index, const GameRecord& record) {
    vector<GameRecord> list = ReadAllRecords();
    if (index < 0 || index >= (int)list.size()) {
        return false;
    }
    list[index] = record;

    FILE* fp = nullptr;
    if (fopen_s(&fp, SAVE_FILE.c_str(), "w") != 0 || fp == nullptr) {
        return false;
    }
    for (size_t i = 0; i < list.size(); i++) {
        writeRecord(fp, list[i]);
    }
    fclose(fp);
    return true;
}

// Đọc 1 dòng từ file (hoặc stdin), bỏ ký tự xuống dòng
bool Readlines(FILE* fp, string& out) {
    char str_cap[256];
    if (fgets(str_cap, sizeof(str_cap), fp) == NULL) {
        out.clear();
        return false;
    }

    str_cap[strcspn(str_cap, "\r\n")] = '\0';

    out = str_cap;
    return true;
}

vector<GameRecord> ReadAllRecords() {
    vector<GameRecord> list;
    FILE* fp = nullptr;
    if (fopen_s(&fp, SAVE_FILE.c_str(), "r") != 0 || fp == nullptr) {
        return list;
    }

    string line;
    while (true) {
        GameRecord record;

        if (!Readlines(fp, record.name))    break;
        if (!Readlines(fp, record.player1)) break;
        if (!Readlines(fp, record.player2)) break;
        if (!Readlines(fp, line))           break;

        int result = 0, sizeBoard = 0, moveCount = 0;
        long long time = 0;
        if (sscanf_s(line.c_str(), "%d %lld %d %d", &result, &time, &sizeBoard, &moveCount) != 4) {
            break;
        }
        if (result < UNFINISHED || result > DRAW) break;
        if (sizeBoard <= 0 || sizeBoard > MAX_BOARD_SIZE) break;
        if (moveCount < 0 || moveCount > sizeBoard * sizeBoard) break;

        record.result = result;
        record.savedTime = (time_t)time;
        record.boardSize = sizeBoard;

        bool ok = true;
        for (int i = 0; i < moveCount; i++) {
            Move move;
            if (!Readlines(fp, line) ||
                sscanf_s(line.c_str(), "%d %d %d", &move.row, &move.col, &move.player) != 3 ||
                move.row < 0 || move.row >= sizeBoard ||
                move.col < 0 || move.col >= sizeBoard ||
                (move.player != 1 && move.player != 2)) {
                ok = false;
                break;
            }
            record.moves.push_back(move);
        }
        if (!ok) break;

        list.push_back(record);
    }

    fclose(fp);
    return list;
}

