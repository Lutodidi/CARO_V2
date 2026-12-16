#include <stdio.h>
#include <windows.h>
#include "Board.h"      // BOARD_SIZE, _A, _X, _Y, moves, moveCount, GotoXY
#include "Effect.h"

// ---------- Hang so ----------
const int FX_MIN_LINE = 5;         // so quan lien tiep de thang
const int FX_COLOR_ON = 0xE0;      // nen vang sang, chu den
const int FX_COLOR_OFF = 0x07;     // mau mac dinh cua console

// Hieu ung thang (song mau chay doc day thang)
const int FX_WIN_SWEEPS = 2;       // so luot song chay qua day thang
const int FX_WIN_DELAY = 40;       // mili giay moi buoc (nho = chay nhanh)
const int FX_WIN_TRAIL = 3;        // do dai duoi song mau phia sau dau song
const int FX_WIN_HEAD = 0x0F;      // mau dau song: chu trang sang (khong dung nen)

// Hieu ung hoa
const int FX_WAVE_SWEEPS = 2;      // so luot quet
const int FX_WAVE_DELAY = 40;      // mili giay moi buoc (nho = quet nhanh)
const int FX_WAVE_TRAIL = 3;       // dai mau rong may duong cheo
const int FX_PALETTE_SIZE = 6;
const int FX_PALETTE[FX_PALETTE_SIZE] = { 0x09, 0x0B, 0x0A, 0x0E, 0x0C, 0x0D }; // xanh duong, cyan, xanh la, vang, do, tim

// ---------- Du lieu cua phan hieu ung ----------
int g_fxCells[BOARD_SIZE][2];      // cac o cua day thang: [k][0] = hang, [k][1] = cot
int g_fxCount = 0;                 // so o dang luu

// O (row, col) co nam trong ban co khong?
bool fxInBoard(int row, int col) {
    return row >= 0 && row < BOARD_SIZE && col >= 0 && col < BOARD_SIZE;
}

// Tim day >= FX_MIN_LINE o cung loai di qua o (row, col).
// Tra ve true neu thay (cac o nam trong g_fxCells, theo thu tu tu dau day den cuoi day), false neu khong.
bool fxFindLine(int row, int col) {
    int c = _A[row][col].c;
    if (c == 0) return false;

    // 4 huong: ngang, doc, cheo xuong phai, cheo xuong trai
    const int dr[4] = { 0, 1, 1,  1 };
    const int dc[4] = { 1, 0, 1, -1 };

    for (int d = 0; d < 4; d++) {
        int r = row, k = col;

        // 1) lui ve dau day
        while (fxInBoard(r - dr[d], k - dc[d]) && _A[r - dr[d]][k - dc[d]].c == c) {
            r -= dr[d];
            k -= dc[d];
        }

        // 2) tu dau day di toi, ghi lai cac o cung loai
        g_fxCount = 0;
        while (fxInBoard(r, k) && _A[r][k].c == c) {
            g_fxCells[g_fxCount][0] = r;
            g_fxCells[g_fxCount][1] = k;
            g_fxCount++;
            r += dr[d];
            k += dc[d];
        }

        // 3) du dai thi xong
        if (g_fxCount >= FX_MIN_LINE) return true;
    }

    g_fxCount = 0;      // khong huong nao du: xoa ket qua cu
    return false;
}

// Ve lai 1 o voi mau attr, roi tra ve mau mac dinh
void fxPaintCell(int row, int col, int attr) {

    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    GotoXY(_A[row][col].x, _A[row][col].y);
    SetConsoleTextAttribute(h, (WORD)attr);
    printf_s("%c", _A[row][col].c == -1 ? 'X' : 'O');   // c = -1 la X, c = 1 la O
    SetConsoleTextAttribute(h, FX_COLOR_OFF);
}

// Hieu ung thang:
//  - Dau song (chu trang sang) chay doc day thang, de lai duoi song nhieu mau phia sau
//  - Moi o co 1 mau rieng theo vi tri trong day: o thu i dung FX_PALETTE[i]
//  - Chay xong thi giu nguyen: 5 chu cua day thang hien 5 mau khac nhau
void winEffect() {
    if (moveCount == 0) return;                         // chua co nuoc nao

    const Move& last = moves[moveCount - 1];            // nuoc vua danh, chac chan nam trong day thang
    if (!fxFindLine(last.row, last.col)) return;        // khong thay day thang thi bo qua

    // 1) Song mau chay doc day
    for (int s = 0; s < FX_WIN_SWEEPS; s++) {
        for (int head = 0; head < g_fxCount + FX_WIN_TRAIL + 1; head++) {
            for (int i = 0; i < g_fxCount; i++) {
                int dist = head - i;                    // khoang cach tu o i toi dau song
                int attr;
                if (dist == 0)
                    attr = FX_WIN_HEAD;                 // dau song: trang sang
                else if (dist > 0 && dist <= FX_WIN_TRAIL)
                    attr = FX_PALETTE[i % FX_PALETTE_SIZE];   // duoi song: mau rieng cua o do
                else
                    attr = FX_COLOR_OFF;                // chua toi hoac da qua: mau thuong
                fxPaintCell(g_fxCells[i][0], g_fxCells[i][1], attr);
            }
            Sleep(FX_WIN_DELAY);
        }
    }

    // 2) Ket thuc: moi o cua day thang giu 1 mau rieng
    for (int i = 0; i < g_fxCount; i++)
        fxPaintCell(g_fxCells[i][0], g_fxCells[i][1], FX_PALETTE[i % FX_PALETTE_SIZE]);

    GotoXY(_X, _Y);                                     // tra con tro ve o dang chon
}

//Hiệu ứng: Hòa
void fxPaintDiagonal(int d, int attr) {
    for (int row = 0; row < BOARD_SIZE; row++) {
        int col = d - row;
        if (fxInBoard(row, col))
            fxPaintCell(row, col, attr);
    }
}

void tieEffect() {
    int lastDiag = 2 * (BOARD_SIZE - 1);            // hang + cot lon nhat

    for (int s = 0; s < FX_WAVE_SWEEPS; s++) {
        for (int d = 0; d <= lastDiag + FX_WAVE_TRAIL; d++) {
            if (d <= lastDiag)                       // dau song: to mau cau vong
                fxPaintDiagonal(d, FX_PALETTE[(d + s) % FX_PALETTE_SIZE]);

            int tail = d - FX_WAVE_TRAIL;            // duoi song: tra ve mau thuong
            if (tail >= 0 && tail <= lastDiag)
                fxPaintDiagonal(tail, FX_COLOR_OFF);

            Sleep(FX_WAVE_DELAY);
        }
    }

    GotoXY(_X, _Y);                                  // tra con tro ve o dang chon
}