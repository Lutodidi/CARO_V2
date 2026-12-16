#pragma once
#include <raylib.h>
#include <cmath>

// Animated pixel fighters: a robot (X) and a cat (O)
namespace Fx {

    const float CHARGE_END = 0.20f;   // seconds: energy builds up
    const float BEAM_END = 0.45f;     // beam reaches the cell
    const float TOTAL = 0.75f;        // impact sparks finish

    static double startTime = -10.0;
    static int attacker = 1;          // 1 = robot (X), 2 = cat (O)
    static Vector2 target = { 0, 0 };

    inline float Elapsed() { return static_cast<float>(GetTime() - startTime); }
    inline bool Active() { return Elapsed() < TOTAL; }

    inline void Start(int player, Vector2 cell) {
        attacker = player;
        target = cell;
        startTime = GetTime();
    }

    // The new piece stays invisible until the beam hits it
    inline bool Hidden(Vector2 cell) {
        return Elapsed() < BEAM_END && cell.x == target.x && cell.y == target.y;
    }

    // 12x12 sprites: '#' body color, 'd' dark, 'w' eyes, '.' empty
    static const char* const ROBOT[12] = {
        ".....##.....", ".....dd.....", "..dddddddd..", "..d######d..",
        "..d#w##w#d..", "..d######d..", "..dddddddd..", "...######...",
        ".##d####d##.", ".##d####d##.", "...dd..dd...", "..ddd..ddd.." };
    static const char* const CAT[12] = {
        ".d........d.", ".dd......dd.", ".d#d....d#d.", ".d##dddd##d.",
        ".d########d.", ".d#ww##ww#d.", ".d###dd###d.", "..dddddddd..",
        "...######..d", "..########.d", "..#d####d#d.", "..dd....dd.." };

    inline void DrawFighter(int player, float x, float y, bool myTurn, int winner) {
        const float t = static_cast<float>(GetTime());
        const bool won = winner == player;
        const bool lost = winner != 0 && !won;

        float offsetY = std::sin(t * 3 + player) * 3;            // idle breathing
        float offsetX = 0;
        if (won) offsetY = -std::fabs(std::sin(t * 7)) * 22;      // victory jumps
        if (lost) offsetY = 6;                                    // slump
        if (Active() && attacker == player && Elapsed() < BEAM_END) {
            offsetX = static_cast<float>(GetRandomValue(-2, 2));  // shake while firing
        }

        Color body = player == 1 ? Color{ 0, 87, 176, 255 } : Color{ 196, 48, 62, 255 };
        if (lost) body = GRAY;
        const Color dark = { 13, 35, 61, 255 };
        const bool blink = std::fmod(t + player * 1.3f, 3.0f) < 0.12f;

        const char* const* rows = player == 1 ? ROBOT : CAT;
        for (int r = 0; r < 12; ++r) {
            for (int c = 0; c < 12; ++c) {
                const char p = rows[r][c];
                if (p == '.') continue;
                Color color = p == '#' ? body : dark;
                if (p == 'w' && !blink) color = { 255, 205, 64, 255 };
                DrawRectangle(static_cast<int>(x - 36 + offsetX) + c * 6,
                    static_cast<int>(y - 36 + offsetY) + r * 6, 6, 6, color);
            }
        }
        if (myTurn && winner == 0) {                              // turn marker
            DrawRectangle(static_cast<int>(x) - 24, static_cast<int>(y) + 44, 48, 6,
                { 255, 205, 64, 255 });
        }
    }

    // Call at the end of DrawBoard. resultCode: -1 X won, 1 O won, other = no winner
    inline void Draw(bool xTurn, int resultCode) {
        int winner = 0;
        if (!Active() && resultCode == -1) winner = 1;
        if (!Active() && resultCode == 1) winner = 2;

        DrawFighter(1, 750, 590, xTurn, winner);
        DrawFighter(2, 890, 590, !xTurn, winner);
        if (!Active()) return;

        const float e = Elapsed();
        const Vector2 from = { attacker == 1 ? 750.0f : 890.0f, 548.0f };
        const Color color = attacker == 1 ? Color{ 40, 150, 255, 255 } : Color{ 255, 80, 90, 255 };

        if (e < CHARGE_END) {                                     // 1. charge
            const float size = 6 + 22 * (e / CHARGE_END);
            DrawRectangleV({ from.x - size / 2, from.y - size / 2 }, { size, size }, color);
            DrawRectangleV({ from.x - size / 4, from.y - size / 4 }, { size / 2, size / 2 }, WHITE);
        }
        else if (e < BEAM_END) {                                  // 2. beam
            const float k = (e - CHARGE_END) / (BEAM_END - CHARGE_END);
            const Vector2 tip = { from.x + (target.x - from.x) * k, from.y + (target.y - from.y) * k };
            DrawLineEx(from, tip, 14, color);
            DrawLineEx(from, tip, 5, WHITE);
            DrawRectangleV({ tip.x - 10, tip.y - 10 }, { 20, 20 }, color);
        }
        else {                                                    // 3. impact
            const float k = (e - BEAM_END) / (TOTAL - BEAM_END);
            for (int i = 0; i < 8; ++i) {
                const float angle = i * PI / 4;
                const float dist = 12 + 36 * k;
                DrawRectangleV({ target.x + std::cos(angle) * dist - 4, target.y + std::sin(angle) * dist - 4 },
                    { 8, 8 }, Fade(color, 1 - k));
            }
        }
    }

} // namespace Fx
#pragma once
