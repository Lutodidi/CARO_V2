#include "Graphics.h"

#include "Board.h"
#include "Bot.h"
#include "SaveLoad.h"
#include "TextInput.h"

#include <raylib.h>
#include <algorithm>
#include <cmath>
#include <ctime>
#include <fstream>
#include <initializer_list>
#include <sstream>
#include <string>
#include <string.h>
#include <vector>
#include "Characters.h"

namespace {

    constexpr int WINDOW_WIDTH = 1040;
    constexpr int WINDOW_HEIGHT = 760;
    constexpr int CELL_SIZE = 48;
    constexpr int BOARD_X = 72;
    constexpr int BOARD_Y = 104;

    Color BACKGROUND = { 204, 229, 250, 255 };
    const Color BOARD_WHITE = { 255, 255, 255, 255 };
    Color ACCENT_BLUE = { 0, 87, 176, 255 };
    Color NAVY = { 13, 35, 61, 255 };
    Color PALE_BLUE = { 126, 169, 207, 255 };
    Color MUTED = { 54, 75, 98, 255 };

    enum class Screen { Menu, ModeSelect, DifficultySelect, NameEntry, SavedGames, Settings, Help, About, Playing, Pause, SaveName, Result };

    Screen screen = Screen::Menu;
    int cursorRow = 0;
    int cursorCol = 0;
    int menuSelection = 0;
    int modeSelection = 0;
    int difficultySelection = 0;
    int saveSelection = 0;
    int pauseSelection = 0;
    int settingsSelection = 0;
    int themeSelection = 0;
    bool vietnamese = true;
    float masterVolume = 0.5f;
    bool audioReady = false;
    Music backgroundMusic = {};
    Music winMusic = {};
    Music loseMusic = {};
    Sound moveSound = {};
    bool outcomeMusicActive = false;
    int resultCode = 2;
    bool savingFinishedGame = false;
    bool botGame = false;
    enum class OutcomeEffect { None, RainbowDraw, ConfettiWin };
    OutcomeEffect outcomeEffect = OutcomeEffect::None;
    double outcomeEffectStart = -10.0;
    BotDifficulty botDifficulty = BotDifficulty::Normal;
    std::u32string nameInput;
    std::string player1Input;
    std::string statusMessage;
    std::vector<GameRecord> savedGames;
    std::vector<std::string> aboutLines;
    int aboutScroll = 0;


    Color RED_PIECE = { 196, 48, 62, 255 };
    Color UI_GOLD = { 255, 205, 64, 255 };
    Font uiFont = {};
    bool customFontLoaded = false;

    const char* L(const char* english, const char* vietnameseText) {
        return vietnamese ? vietnameseText : english;
    }

    std::string LocalizedBotName(BotDifficulty difficulty) {
        if (!vietnamese) return BotDisplayName(difficulty);
        return difficulty == BotDifficulty::Hard ? "Máy (Khó)" : "Máy (Thường)";
    }

    void ApplyTheme() {
        if (themeSelection == 1) {          // theme xanh lá
            BACKGROUND = { 210, 239, 218, 255 }; ACCENT_BLUE = { 25, 125, 65, 255 };
            NAVY = { 20, 58, 38, 255 }; PALE_BLUE = { 126, 190, 145, 255 }; MUTED = { 52, 88, 63, 255 };
            RED_PIECE = { 196, 48, 62, 255 };   // O màu đỏ
        }
        else if (themeSelection == 2) {   // theme đỏ
            BACKGROUND = { 250, 220, 218, 255 }; ACCENT_BLUE = { 176, 45, 55, 255 };
            NAVY = { 70, 25, 34, 255 }; PALE_BLUE = { 210, 140, 145, 255 }; MUTED = { 105, 63, 68, 255 };
            RED_PIECE = { 0, 87, 176, 255 };    // O màu XANH DƯƠNG
        }
        else {                            // theme xanh dương
            BACKGROUND = { 204, 229, 250, 255 }; ACCENT_BLUE = { 0, 87, 176, 255 };
            NAVY = { 13, 35, 61, 255 }; PALE_BLUE = { 126, 169, 207, 255 }; MUTED = { 54, 75, 98, 255 };
            RED_PIECE = { 196, 48, 62, 255 };   // O màu đỏ
        }
    }

    void SaveSettings() {
        std::ofstream file("caro_settings.txt");
        if (file) file << "theme=" << themeSelection << "\nvolume=" << masterVolume
            << "\nlanguage=" << (vietnamese ? "vi" : "en") << '\n';
    }

    void LoadSettings() {
        std::ifstream file("caro_settings.txt");
        std::string line;
        while (std::getline(file, line)) {
            std::istringstream input(line); std::string key, value;
            if (std::getline(input, key, '=') && std::getline(input, value)) {
                std::istringstream parsed(value);
                if (key == "theme") { int selection = 0; if (parsed >> selection) themeSelection = std::clamp(selection, 0, 2); }
                else if (key == "volume") { float volume = masterVolume; if (parsed >> volume) masterVolume = std::clamp(volume, 0.0f, 1.0f); }
                else if (key == "language") vietnamese = value != "en";
            }
        }
        ApplyTheme();
    }

    std::string FindAsset(const char* relative) {
        if (FileExists(relative)) return relative;
        const std::string fromBuild = std::string("..\\..\\") + relative;
        return FileExists(fromBuild.c_str()) ? fromBuild : std::string();
    }

    void InitGameAudio() {
        InitAudioDevice();
        audioReady = IsAudioDeviceReady();
        if (!audioReady) return;
        std::string musicPath = FindAsset("assets/audio/background.mp3");
        if (musicPath.empty()) musicPath = FindAsset("assets/audio/background_music.mp3");
        const std::string movePath = FindAsset("assets/audio/move.mp3");
        const std::string winPath = FindAsset("assets/audio/win.mp3");
        const std::string losePath = FindAsset("assets/audio/lose.mp3");
        if (!musicPath.empty()) {
            backgroundMusic = LoadMusicStream(musicPath.c_str());
            if (IsMusicValid(backgroundMusic)) { backgroundMusic.looping = true; SetMusicVolume(backgroundMusic, masterVolume); PlayMusicStream(backgroundMusic); }
        }
        if (!movePath.empty()) { moveSound = LoadSound(movePath.c_str()); if (IsSoundValid(moveSound)) SetSoundVolume(moveSound, masterVolume); }
        if (!winPath.empty()) { winMusic = LoadMusicStream(winPath.c_str()); if (IsMusicValid(winMusic)) SetMusicVolume(winMusic, masterVolume); }
        if (!losePath.empty()) { loseMusic = LoadMusicStream(losePath.c_str()); if (IsMusicValid(loseMusic)) SetMusicVolume(loseMusic, masterVolume); }
    }

    void UpdateGameAudio() {
        if (audioReady && IsMusicValid(backgroundMusic)) UpdateMusicStream(backgroundMusic);
        if (audioReady && IsMusicValid(winMusic)) UpdateMusicStream(winMusic);
        if (audioReady && IsMusicValid(loseMusic)) UpdateMusicStream(loseMusic);
        if (outcomeMusicActive) {
            const Music& active = (botGame && resultCode == 1) ? loseMusic : winMusic;
            if (!IsMusicValid(active) || !IsMusicStreamPlaying(active)) {
                outcomeMusicActive = false;
                if (IsMusicValid(backgroundMusic)) PlayMusicStream(backgroundMusic);
            }
        }
    }

    void PlayMoveSound() { if (audioReady && IsSoundValid(moveSound)) PlaySound(moveSound); }

    void PlayOutcomeMusic(int result) {
        if (!audioReady || result == 0) return;
        const bool humanLostToBot = botGame && result == 1;
        Music& selected = humanLostToBot ? loseMusic : winMusic;
        if (!IsMusicValid(selected)) return;
        if (IsMusicValid(backgroundMusic)) StopMusicStream(backgroundMusic);
        selected.looping = false;
        SetMusicVolume(selected, masterVolume);
        PlayMusicStream(selected);
        outcomeMusicActive = true;
    }

    bool FontHasGlyph(Font font, int codepoint) {
        if (!IsFontValid(font)) return false;
        const int index = GetGlyphIndex(font, codepoint);
        return index >= 0 && index < font.glyphCount && font.glyphs[index].value == codepoint;
    }

    void LoadUiFonts() {
        std::vector<int> codepoints;
        for (int cp = 32; cp <= 0x024F; ++cp) codepoints.push_back(cp);
        for (int cp = 0x1E00; cp <= 0x1EFF; ++cp) codepoints.push_back(cp);

        // Verify actual Vietnamese glyphs instead of trusting IsFontValid alone.
        constexpr int requiredVietnameseGlyphs[] = { 0x0103, 0x1EA5, 0x1EC7, 0x1EEB, 0x01A1 };
        const char* fontPaths[] = {
            "C:/Windows/Fonts/arial.ttf",
            "C:/Windows/Fonts/segoeui.ttf",
            "C:/Windows/Fonts/tahoma.ttf"
        };
        for (const char* fontPath : fontPaths) {
            if (!FileExists(fontPath)) continue;
            // Rasterize well above the largest UI text size to avoid stretching a tiny font atlas.
            Font candidate = LoadFontEx(fontPath, 96, codepoints.data(), static_cast<int>(codepoints.size()));
            bool supportsVietnamese = IsFontValid(candidate);
            for (int glyph : requiredVietnameseGlyphs) {
                if (!FontHasGlyph(candidate, glyph)) { supportsVietnamese = false; break; }
            }
            if (supportsVietnamese) {
                uiFont = candidate;
                customFontLoaded = true;
                break;
            }
            if (IsFontValid(candidate)) UnloadFont(candidate);
        }
        if (!customFontLoaded) uiFont = GetFontDefault();
        SetTextureFilter(uiFont.texture, customFontLoaded ? TEXTURE_FILTER_BILINEAR : TEXTURE_FILTER_POINT);
    }

    // Slightly enlarge UI text while keeping its requested proportions.
    float PixelSize(float fontSize) {
        return std::max(1.0f, fontSize * 1.08f);
    }

    int MeasureUiText(const char* text, float fontSize, bool = false) {
        const float size = PixelSize(fontSize);
        return static_cast<int>(MeasureTextEx(uiFont, text, size, size / 10).x);
    }

    void DrawUiText(const char* text, int x, int y, float fontSize, Color color, bool = false) {
        const float size = PixelSize(fontSize);
        DrawTextEx(uiFont, text, { static_cast<float>(x), static_cast<float>(y) }, size, size / 10, color);
    }


    void SetName(char* target, const std::string& value) {
        strncpy_s(target, NAME_MAX_LEN + 1, value.c_str(), _TRUNCATE);
    }

    std::string Utf32ToUtf8(const std::u32string& value) {
        std::string result;
        for (char32_t codepoint : value) {
            if (codepoint == 0x202F) continue; // UniKey's temporary composition spacer
            if (codepoint > 0x10FFFF || (codepoint >= 0xD800 && codepoint <= 0xDFFF)) continue;
            int byteCount = 0;
            const char* bytes = CodepointToUTF8(static_cast<int>(codepoint), &byteCount);
            if (bytes && byteCount > 0) result.append(bytes, byteCount);
        }
        return result;
    }

    std::u32string Utf8ToUtf32(const std::string& value) {
        std::u32string result;
        int count = 0;
        int* codepoints = LoadCodepoints(value.c_str(), &count);
        if (codepoints) {
            result.reserve(static_cast<size_t>(count));
            for (int i = 0; i < count; ++i) result.push_back(static_cast<char32_t>(codepoints[i]));
            UnloadCodepoints(codepoints);
        }
        return result;
    }

    void StartFreshGame() {
        ResetData();
        moveCount = 0;
        cursorRow = cursorCol = 0;
        outcomeEffect = OutcomeEffect::None;
        outcomeEffectStart = -10.0;
        screen = Screen::Playing;
    }

    void StartNewGame() {
        g_openedIndex = -1;
        g_openedRecord = GameRecord();
        botGame = false;
        player1Input.clear();
        nameInput.clear();
        screen = Screen::NameEntry;
    }

    void StartBotSetup(BotDifficulty difficulty) {
        g_openedIndex = -1;
        g_openedRecord = GameRecord();
        botGame = true;
        botDifficulty = difficulty;
        player1Input.clear();
        nameInput.clear();
        screen = Screen::NameEntry;
    }

    void RefreshSavedGames() {
        savedGames = ReadAllRecords();
        if (saveSelection >= static_cast<int>(savedGames.size())) {
            saveSelection = std::max(0, static_cast<int>(savedGames.size()) - 1);
        }
    }

    void ContinueSavedGame() {
        if (savedGames.empty()) return;
        const GameRecord record = savedGames[saveSelection];
        g_openedIndex = saveSelection;
        g_openedRecord = record;
        SetName(PLAYER1, record.player1);
        botGame = ParseBotSaveTag(record.player2.c_str(), botDifficulty);
        SetName(PLAYER2, botGame ? LocalizedBotName(botDifficulty) : record.player2);

        if (record.result != UNFINISHED) {
            StartFreshGame();
            return;
        }

        ResetData();
        int restored[MAX_BOARD_SIZE][MAX_BOARD_SIZE] = {};
        rebuildBoard(record, restored);
        for (int row = 0; row < BOARD_SIZE; ++row) {
            for (int col = 0; col < BOARD_SIZE; ++col) {
                if (restored[row][col] == 1) _A[row][col].c = -1;
                else if (restored[row][col] == 2) _A[row][col].c = 1;
            }
        }

        moveCount = std::min(static_cast<int>(record.moves.size()), BOARD_SIZE * BOARD_SIZE);
        for (int i = 0; i < moveCount; ++i) moves[i] = record.moves[i];
        _TURN = nextPlayer(record) == 1;
        cursorRow = cursorCol = 0;
        screen = Screen::Playing;
    }

    void SaveCurrentGame() {
        const std::string saveName = Utf32ToUtf8(nameInput);
        if (g_openedIndex < 0 && nameInput.empty()) {
            statusMessage = L("Save name cannot be empty.", "Tên bản lưu không được để trống.");
            return;
        }
        if (g_openedIndex < 0 && nameExists(saveName.c_str())) {
            statusMessage = L("That save name already exists.", "Tên bản lưu này đã tồn tại.");
            return;
        }

        GameRecord record;
        record.name = g_openedIndex >= 0 ? g_openedRecord.name : saveName;
        record.player1 = PLAYER1;
        record.player2 = botGame ? BotSaveTag(botDifficulty) : PLAYER2;
        record.result = savingFinishedGame ? toRecordResult(resultCode) : UNFINISHED;
        record.boardSize = BOARD_SIZE;
        record.savedTime = time(nullptr);
        record.moves.assign(moves, moves + moveCount);

        bool saved = g_openedIndex >= 0
            ? updateRecord(g_openedIndex, record)
            : saveRecord(record);
        statusMessage = saved ? L("Game saved.", "Đã lưu ván chơi.") : L("Could not write the save file.", "Không thể ghi tệp lưu.");
        if (saved) {
            g_openedRecord = record;
            if (g_openedIndex < 0) g_openedIndex = static_cast<int>(ReadAllRecords().size()) - 1;
            screen = savingFinishedGame ? Screen::Result : Screen::Menu;
        }
    }


    void DrawCentered(const char* text, int y, float fontSize, Color color, bool bold = false) {
        DrawUiText(text, (WINDOW_WIDTH - MeasureUiText(text, fontSize)) / 2, y, fontSize, color, bold);
    }

    // A box with a hard shadow and a thick square border
    void DrawPanel(Rectangle r, Color fill) {
        DrawRectangleRec({ r.x + 6, r.y + 6, r.width, r.height }, NAVY);
        DrawRectangleRec(r, fill);
        DrawRectangleLinesEx(r, 4, NAVY);
    }

    // 7x7 pixel-art pieces: '#' is a filled block
    const char* const SPRITE_X[7] = {
        "##...##", "###.###", ".#####.", "..###..", ".#####.", "###.###", "##...##" };
    const char* const SPRITE_O[7] = {
        "..###..", ".#####.", "##...##", "##...##", "##...##", ".#####.", "..###.." };

    void DrawSprite(const char* const rows[7], Vector2 center, Color color) {
        const int left = static_cast<int>(center.x) - 14;
        const int top = static_cast<int>(center.y) - 14;
        for (int r = 0; r < 7; ++r) {
            for (int c = 0; c < 7; ++c) {
                if (rows[r][c] == '#') DrawRectangle(left + c * 4, top + r * 4, 4, 4, color);
            }
        }
    }

    void DrawButton(const char* text, Rectangle bounds, bool selected) {
        DrawPanel(bounds, selected ? UI_GOLD : BOARD_WHITE);
        const int textY = static_cast<int>(bounds.y + (bounds.height - 20) / 2);
        DrawUiText(text, static_cast<int>(bounds.x + (bounds.width - MeasureUiText(text, 20)) / 2), textY, 20, NAVY);
        if (selected) DrawUiText(">", static_cast<int>(bounds.x) + 18, textY, 20, NAVY);
    }

    Vector2 BoardPoint(int row, int col) {
        return { static_cast<float>(BOARD_X + col * CELL_SIZE), static_cast<float>(BOARD_Y + row * CELL_SIZE) };
    }

    void DrawMenu() {
        DrawCentered("CARO", 130, 80, NAVY);
        DrawSprite(SPRITE_X, { 340, 165 }, ACCENT_BLUE);
        DrawSprite(SPRITE_O, { 700, 165 }, RED_PIECE);
        DrawCentered(L("A quiet board. A sharp mind.", "Bàn cờ tĩnh lặng. Trí tuệ sắc bén."), 228, 20, MUTED);
        DrawButton(L("PLAY", "CHƠI"), { 350, 285, 340, 50 }, menuSelection == 0);
        DrawButton(L("CONTINUE / LOAD", "TIẾP TỤC / TẢI"), { 350, 345, 340, 50 }, menuSelection == 1);
        DrawButton(L("SETTINGS", "CÀI ĐẶT"), { 350, 405, 340, 50 }, menuSelection == 2);
        DrawButton(L("HELP", "HƯỚNG DẪN"), { 350, 465, 340, 50 }, menuSelection == 3);
        DrawButton(L("ABOUT", "GIỚI THIỆU"), { 350, 525, 340, 50 }, menuSelection == 4);
        DrawButton(L("EXIT", "THOÁT"), { 350, 585, 340, 50 }, menuSelection == 5);
        if (!statusMessage.empty()) DrawCentered(statusMessage.c_str(), 655, 20, ACCENT_BLUE);
    }

    void DrawSettings() {
        DrawCentered(L("SETTINGS", "CÀI ĐẶT"), 100, 48, NAVY);
        DrawPanel({ 220, 205, 600, 335 }, BOARD_WHITE);
        const char* themesEn[] = { "BLUE", "GREEN", "RED" };
        const char* themesVi[] = { "XANH DƯƠNG", "XANH LÁ", "ĐỎ" };
        const char** themes = vietnamese ? themesVi : themesEn;
        DrawUiText(settingsSelection == 0 ? ">" : " ", 260, 265, 24, ACCENT_BLUE);
        DrawUiText(L("Theme", "Giao diện"), 290, 265, 24, NAVY);
        DrawUiText(TextFormat("<  %s  >", themes[themeSelection]), 515, 265, 24, ACCENT_BLUE);
        DrawUiText(settingsSelection == 1 ? ">" : " ", 260, 360, 24, ACCENT_BLUE);
        DrawUiText(L("Sound volume", "Âm lượng"), 290, 360, 24, NAVY);
        DrawRectangle(515, 370, 210, 18, PALE_BLUE);
        DrawRectangle(515, 370, static_cast<int>(210 * masterVolume), 18, ACCENT_BLUE);
        DrawUiText(TextFormat("%d%%", static_cast<int>(masterVolume * 100 + 0.5f)), 745, 360, 20, NAVY);
        DrawUiText(settingsSelection == 2 ? ">" : " ", 260, 455, 24, ACCENT_BLUE);
        DrawUiText(L("Language", "Ngôn ngữ"), 290, 455, 24, NAVY);
        DrawUiText(vietnamese ? "<  TIẾNG VIỆT  >" : "<  ENGLISH  >", 515, 455, 24, ACCENT_BLUE);
    }

    void DrawHelp() {
        DrawCentered(L("HOW TO PLAY", "HƯỚNG DẪN"), 105, 48, NAVY);
        DrawPanel({ 180, 190, 680, 370 }, BOARD_WHITE);
        DrawUiText(L("Place your mark on an empty intersection.", "Đặt quân cờ vào một giao điểm trống."), 225, 235, 20, NAVY);
        DrawUiText(L("Be the first player to make five in a row.", "Người đầu tiên có năm quân liên tiếp sẽ thắng."), 225, 285, 20, NAVY);
        DrawUiText(L("Move: Arrow keys or W A S D", "Di chuyển: phím mũi tên hoặc W A S D"), 225, 355, 20, ACCENT_BLUE);
        DrawUiText(L("Place: Enter or Space", "Đánh cờ: Enter hoặc Space"), 225, 405, 20, ACCENT_BLUE);
        DrawUiText(L("Esc: pause and open save options", "Esc: tạm dừng và mở tùy chọn lưu"), 225, 455, 20, ACCENT_BLUE);
        DrawUiText(L("Bot levels: Normal and Hard", "Độ khó máy: Thường và Khó"), 225, 505, 20, ACCENT_BLUE);
        DrawCentered(L("Press Esc or Enter to return", "Nhấn Esc hoặc Enter để quay lại"), 625, 20, MUTED);
    }

    void LoadAboutText() {
        aboutLines.clear();
        std::ifstream file("about.txt");
        std::string sourceLine;
        constexpr float maxLineWidth = 720.0f;
        while (std::getline(file, sourceLine)) {
            for (size_t position = 0; (position = sourceLine.find('\t', position)) != std::string::npos; position += 4) {
                sourceLine.replace(position, 1, "    ");
            }
            if (sourceLine.empty()) continue;

            std::istringstream words(sourceLine);
            std::string word;
            std::string wrappedLine;
            while (words >> word) {
                const std::string candidate = wrappedLine.empty() ? word : wrappedLine + " " + word;
                if (MeasureUiText(candidate.c_str(), 20) <= maxLineWidth || wrappedLine.empty()) {
                    wrappedLine = candidate;
                } else {
                    aboutLines.push_back(wrappedLine);
                    wrappedLine = word;
                }
            }
            if (!wrappedLine.empty()) aboutLines.push_back(wrappedLine);
        }
    }

    int AboutPanelHeight() {
        constexpr int lineHeight = 26;
        constexpr int verticalPadding = 56;
        return std::clamp(static_cast<int>(aboutLines.size()) * lineHeight + verticalPadding, 300, 500);
    }

    int AboutVisibleLines() {
        return std::max(1, (AboutPanelHeight() - 56) / 26);
    }

    void DrawAbout() {
        DrawCentered(L("ABOUT", "GIỚI THIỆU"), 105, 48, NAVY);
        constexpr int lineHeight = 26;
        constexpr int verticalPadding = 56;
        const int panelHeight = AboutPanelHeight();
        const int panelY = std::max(170, (WINDOW_HEIGHT - panelHeight) / 2 + 40);
        const int visibleLines = AboutVisibleLines();
        DrawPanel({ 120, static_cast<float>(panelY), 800, static_cast<float>(panelHeight) }, BOARD_WHITE);
        const int firstLineY = panelY + 28;
        BeginScissorMode(145, panelY + 18, 750, panelHeight - 36);
        for (int i = 0; i < visibleLines && aboutScroll + i < static_cast<int>(aboutLines.size()); ++i) {
            DrawUiText(aboutLines[aboutScroll + i].c_str(), 150, firstLineY + i * lineHeight, 20, NAVY);
        }
        EndScissorMode();

        if (static_cast<int>(aboutLines.size()) > visibleLines) {
            const int trackY = panelY + 28;
            const int trackHeight = panelHeight - verticalPadding;
            DrawRectangle(885, trackY, 8, trackHeight, PALE_BLUE);
            const float thumbHeight = trackHeight * static_cast<float>(visibleLines) / aboutLines.size();
            const int maxScroll = static_cast<int>(aboutLines.size()) - visibleLines;
            const int thumbY = trackY + static_cast<int>((trackHeight - thumbHeight) * aboutScroll / maxScroll);
            DrawRectangle(883, thumbY, 12, static_cast<int>(thumbHeight), ACCENT_BLUE);
        }
    }

    void DrawModeSelect() {
        DrawCentered(L("CHOOSE GAME MODE", "CHỌN CHẾ ĐỘ"), 105, 44, NAVY);
        DrawButton(L("TWO PLAYERS", "HAI NGƯỜI CHƠI"), { 350, 245, 340, 58 }, modeSelection == 0);
        DrawButton(L("VS BOT", "ĐẤU VỚI MÁY"), { 350, 325, 340, 58 }, modeSelection == 1);
        DrawButton(L("BACK", "QUAY LẠI"), { 350, 405, 340, 58 }, modeSelection == 2);
    }

    void DrawDifficultySelect() {
        DrawCentered(L("CHOOSE BOT LEVEL", "CHỌN ĐỘ KHÓ"), 105, 44, NAVY);
        DrawButton(L("NORMAL", "THƯỜNG"), { 350, 245, 340, 58 }, difficultySelection == 0);
        DrawButton(L("HARD", "KHÓ"), { 350, 325, 340, 58 }, difficultySelection == 1);
        DrawButton(L("BACK", "QUAY LẠI"), { 350, 405, 340, 58 }, difficultySelection == 2);
        const char* description = difficultySelection == 0 ? L("Takes wins and blocks your wins", "Biết thắng và chặn nước thắng của bạn")
            : difficultySelection == 1 ? L("Builds and blocks stronger patterns", "Tạo thế và chặn nước cờ tốt hơn")
            : L("Return to game modes", "Quay lại chọn chế độ");
        DrawCentered(description, 565, 20, MUTED);
    }

    void DrawNameEntry() {
        DrawCentered(botGame ? L("PLAY VS BOT", "ĐẤU VỚI MÁY") : L("NEW GAME", "VÁN MỚI"), 120, 40, NAVY);
        const std::string prompt = player1Input.empty() ? L("Enter your name (X)", "Nhập tên người chơi (X)")
            : (botGame ? LocalizedBotName(botDifficulty) : L("Enter player 2 name (O)", "Nhập tên người chơi (O)"));
        DrawCentered(prompt.c_str(), 265, 20, MUTED);
        DrawPanel({ 250, 320, 540, 64 }, BOARD_WHITE);
        const std::string displayName = Utf32ToUtf8(nameInput);
        DrawUiText(displayName.c_str(), 275, 342, 20, NAVY);
        if (static_cast<int>(GetTime() * 2) % 2 == 0) {
            DrawUiText("_", 278 + MeasureUiText(displayName.c_str(), 20), 342, 20, ACCENT_BLUE);
        }
        DrawCentered(L("Type a name, Enter to confirm, Esc to go back", "Nhập tên, Enter để xác nhận, Esc để quay lại"), 440, 20, MUTED);
        if (!statusMessage.empty()) DrawCentered(statusMessage.c_str(), 490, 20, ACCENT_BLUE);
    }

    std::string DisplayPlayerName(const std::string& name) {
        BotDifficulty difficulty;
        if (ParseBotSaveTag(name.c_str(), difficulty)) return LocalizedBotName(difficulty);
        return name;
    }

    std::string RecordResultText(const GameRecord& record) {
        if (record.result == P1_WIN) return DisplayPlayerName(record.player1) + L(" won", " thắng");
        if (record.result == P2_WIN) return DisplayPlayerName(record.player2) + L(" won", " thắng");
        if (record.result == DRAW) return L("Draw", "Hòa");
        return L("In progress", "Đang chơi");
    }

    std::string RecordTimeText(time_t savedTime) {
        struct tm timeInfo = {};
        char text[32] = {};
        if (localtime_s(&timeInfo, &savedTime) == 0) {
            strftime(text, sizeof(text), "%d/%m/%Y %H:%M", &timeInfo);
        }
        return text;
    }

    void DrawSavedGames() {
        DrawCentered(L("SAVED GAMES", "VÁN ĐÃ LƯU"), 50, 40, NAVY);
        if (savedGames.empty()) {
            DrawCentered(L("No saved games yet", "Chưa có ván nào được lưu"), 310, 30, MUTED);
        }
        else {
            const int visible = std::min(8, static_cast<int>(savedGames.size()));
            const int first = std::max(0, std::min(saveSelection - visible / 2,
                static_cast<int>(savedGames.size()) - visible));
            for (int i = first; i < first + visible; ++i) {
                const GameRecord& record = savedGames[i];
                Rectangle row = { 140, 112.0f + (i - first) * 70.0f, 760, 60 };
                const int y = static_cast<int>(row.y);
                DrawPanel(row, i == saveSelection ? UI_GOLD : BOARD_WHITE);
                DrawUiText(record.name.c_str(), 160, y + 8, 20, NAVY);
                const std::string players = DisplayPlayerName(record.player1) + L(" vs ", " đấu với ") + DisplayPlayerName(record.player2);
                DrawUiText(players.c_str(), 160, y + 34, 20, MUTED);
                DrawUiText(RecordResultText(record).c_str(), 600, y + 10, 20, ACCENT_BLUE);
                const std::string saved = RecordTimeText(record.savedTime) +
                    L("   Moves ", "   Nước đi ") + std::to_string(record.moves.size());
                DrawUiText(saved.c_str(), 600, y + 40, 10, MUTED);
            }
        }
        DrawCentered(L("Enter: open   Delete: remove   Esc: menu", "Enter: mở   Delete: xóa   Esc: menu"), 705, 20, MUTED);
    }

    void DrawBoard(bool highlightWin);

    void DrawPause() {
        DrawBoard(false);
        DrawRectangle(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, { 15, 35, 58, 145 });
        DrawPanel({ 250, 190, 540, 390 }, BOARD_WHITE);
        DrawCentered(L("PAUSED", "TẠM DỪNG"), 225, 40, NAVY);
        DrawButton(L("RESUME", "TIẾP TỤC"), { 330, 295, 380, 54 }, pauseSelection == 0);
        DrawButton(L("SAVE AND RETURN TO MENU", "LƯU VÀ VỀ MENU"), { 330, 370, 380, 54 }, pauseSelection == 1);
        DrawButton(L("RETURN TO MENU", "VỀ MENU"), { 330, 445, 380, 54 }, pauseSelection == 2);
        DrawCentered(L("Esc: resume", "Esc: tiếp tục"), 530, 20, MUTED);
    }

    bool IsWinningCell(int row, int col, int value) {
        constexpr int dr[] = { 0, 1, 1, 1 };
        constexpr int dc[] = { 1, 0, 1, -1 };
        for (int direction = 0; direction < 4; ++direction) {
            int count = 1;
            for (int sign : { -1, 1 }) {
                int r = row + sign * dr[direction];
                int c = col + sign * dc[direction];
                while (r >= 0 && r < BOARD_SIZE && c >= 0 && c < BOARD_SIZE && _A[r][c].c == value) {
                    ++count;
                    r += sign * dr[direction];
                    c += sign * dc[direction];
                }
            }
            if (count >= 5) return true;
        }
        return false;
    }

    int CountMovesFor(int player) {
        int count = 0;
        for (int i = 0; i < moveCount; ++i) {
            if (moves[i].player == player) ++count;
        }
        return count;
    }

    bool OutcomeEffectActive() {
        constexpr double DURATION = 2.4;
        return outcomeEffect != OutcomeEffect::None && GetTime() - outcomeEffectStart < DURATION;
    }

    void StartOutcomeEffect(int result) {
        // A bot victory gets no celebratory or losing animation.
        if (botGame && result == 1) outcomeEffect = OutcomeEffect::None;
        else if (result == 0) outcomeEffect = OutcomeEffect::RainbowDraw;
        else outcomeEffect = OutcomeEffect::ConfettiWin;
        outcomeEffectStart = GetTime();
    }

    void DrawOutcomeEffect() {
        if (!OutcomeEffectActive()) return;
        const float elapsed = static_cast<float>(GetTime() - outcomeEffectStart);
        const float progress = std::clamp(elapsed / 2.4f, 0.0f, 1.0f);

        if (outcomeEffect == OutcomeEffect::RainbowDraw) {
            const float boardSpan = (BOARD_SIZE - 1) * CELL_SIZE * 2.0f;
            const float wave = progress * (boardSpan + 180.0f) - 90.0f;
            for (int row = 0; row < BOARD_SIZE; ++row) {
                for (int col = 0; col < BOARD_SIZE; ++col) {
                    if (_A[row][col].c == 0) continue;
                    const Vector2 center = BoardPoint(row, col);
                    const float diagonal = static_cast<float>((row + col) * CELL_SIZE);
                    const float distance = std::fabs(diagonal - wave);
                    if (distance > 58.0f) continue;
                    const float strength = 1.0f - distance / 58.0f;
                    const Color rainbow = ColorFromHSV(std::fmod(progress * 360.0f + (row + col) * 19.0f, 360.0f), 0.82f, 1.0f);
                    DrawCircleLines(static_cast<int>(center.x), static_cast<int>(center.y), 17.0f + strength * 5.0f,
                        Fade(rainbow, strength));
                    DrawCircleLines(static_cast<int>(center.x), static_cast<int>(center.y), 22.0f + strength * 7.0f,
                        Fade(ColorFromHSV(std::fmod(progress * 360.0f + (row + col) * 19.0f + 55.0f, 360.0f), 0.82f, 1.0f), strength * 0.72f));
                }
            }
        }
        else if (outcomeEffect == OutcomeEffect::ConfettiWin) {
            constexpr int PIECES = 72;
            for (int i = 0; i < PIECES; ++i) {
                const float seed = static_cast<float>(i);
                const float x = std::fmod(seed * 83.0f + std::sin(seed * 12.3f) * 45.0f + elapsed * (32.0f + (i % 5) * 11.0f),
                    static_cast<float>(WINDOW_WIDTH));
                const float y = std::fmod(seed * 47.0f + elapsed * (110.0f + (i % 7) * 24.0f), static_cast<float>(WINDOW_HEIGHT));
                const Color color = ColorFromHSV(std::fmod(seed * 47.0f + elapsed * 120.0f, 360.0f), 0.82f, 1.0f);
                DrawRectanglePro({ x, y, 8.0f, 5.0f }, { 4.0f, 2.5f }, std::sin(elapsed * 7.0f + seed) * 55.0f,
                    Fade(color, 1.0f - progress * 0.25f));
            }
        }
    }

    void DrawBoard(bool highlightWin = false) {
        DrawPanel({ 40, 28, 960, 704 }, BOARD_WHITE);
        DrawUiText("CARO", 72, 45, 30, NAVY);
        const std::string turnText = std::string(L("Turn: ", "Lượt: ")) + (_TURN ? PLAYER1 : PLAYER2);
        DrawUiText(turnText.c_str(), 700, 50, 20, _TURN ? ACCENT_BLUE : RED_PIECE);

        const int length = (BOARD_SIZE - 1) * CELL_SIZE;
        for (int i = 0; i < BOARD_SIZE; ++i) {
            DrawRectangle(BOARD_X + i * CELL_SIZE - 1, BOARD_Y, 2, length, PALE_BLUE);
            DrawRectangle(BOARD_X, BOARD_Y + i * CELL_SIZE - 1, length, 2, PALE_BLUE);
        }

        const bool blinkOn = static_cast<int>(GetTime() * 4) % 2 == 0;
        for (int row = 0; row < BOARD_SIZE; ++row) {
            for (int col = 0; col < BOARD_SIZE; ++col) {
                const Vector2 center = BoardPoint(row, col);
                if (Fx::Hidden(center)) continue;
                const int cell = _A[row][col].c;
                if (highlightWin && cell != 0 && cell == resultCode && IsWinningCell(row, col, cell)) {
                    DrawRectangle(static_cast<int>(center.x) - 20, static_cast<int>(center.y) - 20, 40, 40,
                        blinkOn ? UI_GOLD : Fade(UI_GOLD, 0.45f));
                }
                if (cell == -1) DrawSprite(SPRITE_X, center, ACCENT_BLUE);
                else if (cell == 1) DrawSprite(SPRITE_O, center, RED_PIECE);
            }
        }

        // Cursor: four corner brackets
        const Vector2 cursor = BoardPoint(cursorRow, cursorCol);
        const int cx = static_cast<int>(cursor.x);
        const int cy = static_cast<int>(cursor.y);
        for (int sx : { -1, 1 }) {
            for (int sy : { -1, 1 }) {
                DrawRectangle(cx + sx * 22 - (sx > 0 ? 12 : 0), cy + sy * 22 - (sy > 0 ? 4 : 0), 12, 4, NAVY);
                DrawRectangle(cx + sx * 22 - (sx > 0 ? 4 : 0), cy + sy * 22 - (sy > 0 ? 12 : 0), 4, 12, NAVY);
            }
        }

        const std::string footer = std::string(PLAYER1) + " (X)   vs   " + PLAYER2 + " (O)";
        DrawUiText(footer.c_str(), 72, 680, 20, NAVY);
        DrawUiText(L("Arrows/WASD: move   Enter/Space: place   Esc: pause", "Mũi tên/WASD: đi   Enter/Space: đánh   Esc: tạm dừng"), 72, 706, 18, MUTED);

        DrawUiText(L("MATCH", "TRẬN ĐẤU"), 700, 155, 20, MUTED);
        DrawUiText(PLAYER1, 700, 200, 20, ACCENT_BLUE);
        DrawSprite(SPRITE_X, { 940, 210 }, ACCENT_BLUE);
        DrawUiText(PLAYER2, 700, 255, 20, RED_PIECE);
        DrawSprite(SPRITE_O, { 940, 265 }, RED_PIECE);
        DrawUiText(TextFormat(L("Moves: %d", "Nước đi: %d"), CountMovesFor(1)), 700, 310, 18, ACCENT_BLUE);
        DrawUiText(TextFormat(L("Moves: %d", "Nước đi: %d"), CountMovesFor(2)), 840, 310, 18, RED_PIECE);
        DrawUiText(TextFormat(L("Wins: %d   Losses: %d", "Thắng: %d   Thua: %d"), g_matchStats.player1Wins, g_matchStats.player1Losses), 700, 355, 18, ACCENT_BLUE);
        DrawUiText(TextFormat(L("Wins: %d   Losses: %d", "Thắng: %d   Thua: %d"), g_matchStats.player2Wins, g_matchStats.player2Losses), 700, 390, 18, RED_PIECE);
        DrawUiText(TextFormat(L("Draws: %d", "Hòa: %d"), g_matchStats.draws), 700, 430, 18, MUTED);
        DrawRectangle(700, 470, 250, 4, NAVY);
        DrawUiText(L("Five in a row wins", "Năm quân liên tiếp sẽ thắng"), 700, 495, 18, ACCENT_BLUE);
        const int displayedResult = screen == Screen::Result && !(botGame && resultCode == 1) ? resultCode : 2;
        Fx::Draw(_TURN, displayedResult, ACCENT_BLUE, RED_PIECE);
        DrawOutcomeEffect();
    }

    void DrawSaveName() {
        DrawBoard();
        DrawRectangle(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, { 15, 35, 58, 150 });
        DrawPanel({ 230, 260, 580, 220 }, BOARD_WHITE);
        DrawCentered(savingFinishedGame ? L("SAVE FINISHED GAME", "LƯU VÁN ĐÃ KẾT THÚC") : L("SAVE GAME", "LƯU VÁN"), 292, 30, NAVY);
        DrawPanel({ 275, 350, 490, 54 }, BACKGROUND);
        const std::string displayName = Utf32ToUtf8(nameInput);
        DrawUiText(displayName.c_str(), 294, 367, 20, NAVY);
        DrawCentered(L("Enter: save   Esc: cancel", "Enter: lưu   Esc: hủy"), 425, 20, MUTED);
        if (!statusMessage.empty()) DrawCentered(statusMessage.c_str(), 453, 20, ACCENT_BLUE);
    }

    void DrawResult() {
        if (Fx::Active() || OutcomeEffectActive()) { DrawBoard(false); return; }
        DrawBoard(true);
        DrawRectangle(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, { 15, 35, 58, 125 });
        DrawPanel({ 210, 240, 620, 250 }, BOARD_WHITE);
        const std::string headline = resultCode == -1 ? std::string(PLAYER1) + L(" wins!", " thắng!")
            : resultCode == 1 ? std::string(PLAYER2) + L(" wins!", " thắng!") : L("It's a draw!", "Ván đấu hòa!");
        DrawCentered(headline.c_str(), 285, 40, resultCode == 1 ? RED_PIECE : ACCENT_BLUE);
        DrawCentered(resultCode == 0 ? L("The board is full.", "Bàn cờ đã kín.") : L("A line of five!", "Đã có năm quân liên tiếp!"), 355, 20, NAVY);
        DrawCentered(L("S: save match   Enter: another match   Esc: menu", "S: lưu ván   Enter: chơi ván mới   Esc: menu"), 425, 20, MUTED);
        if (!statusMessage.empty()) DrawCentered(statusMessage.c_str(), 458, 20, ACCENT_BLUE);
    }

    bool ReadNameInput() {
        for (char32_t codepoint : TakeTypedText()) {
            if (codepoint == 8) {
                if (!nameInput.empty()) nameInput.pop_back();
            }
            else if (codepoint >= 32 && codepoint != 127 && codepoint <= 0x10FFFF &&
                !(codepoint >= 0xD800 && codepoint <= 0xDFFF) &&
                (codepoint == 0x202F || nameInput.size() < 14)) {
                nameInput.push_back(codepoint);
            }
        }

        const bool escapePressed = IsKeyPressed(KEY_ESCAPE);
        const bool enterPressed = IsKeyPressed(KEY_ENTER);
        if (escapePressed) {
            if (screen == Screen::NameEntry) {
                screen = Screen::Menu;
                player1Input.clear();
            }
            else {
                screen = savingFinishedGame ? Screen::Result : Screen::Pause;
            }
            statusMessage.clear();
            return false;
        }
        return enterPressed;
    }

    void HandlePlayingInput() {
        if (IsKeyPressed(KEY_ESCAPE)) {
            pauseSelection = 0;
            screen = Screen::Pause;
            return;
        }
        if (Fx::Active()) return;
        if (botGame && !_TURN) {
            const BotMove botMove = ChooseBotMove(_A, 1, botDifficulty);
            if (botMove.row < 0 || botMove.col < 0) return;
            _A[botMove.row][botMove.col].c = 1;
            PlayMoveSound();
            Fx::Start(2, BoardPoint(botMove.row, botMove.col));
            moves[moveCount++] = { botMove.row, botMove.col, 2 };
            _TURN = true;
            const int boardResult = TestBoard();
            if (boardResult == -1 || boardResult == 1 || boardResult == 0) {
                recordMatchResult(boardResult);
                resultCode = boardResult;
                StartOutcomeEffect(boardResult);
                PlayOutcomeMusic(boardResult);
                statusMessage.clear();
                screen = Screen::Result;
            }
            return;
        }
        if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)) cursorCol = std::max(0, cursorCol - 1);
        if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) cursorCol = std::min(BOARD_SIZE - 1, cursorCol + 1);
        if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) cursorRow = std::max(0, cursorRow - 1);
        if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) cursorRow = std::min(BOARD_SIZE - 1, cursorRow + 1);

        if ((IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) && _A[cursorRow][cursorCol].c == 0) {
            const int mark = _TURN ? -1 : 1;
            _A[cursorRow][cursorCol].c = mark;
            PlayMoveSound();
            Fx::Start(_TURN ? 1 : 2, BoardPoint(cursorRow, cursorCol));
            moves[moveCount++] = { cursorRow, cursorCol, _TURN ? 1 : 2 };
            _TURN = !_TURN;
            const int result = TestBoard();
            if (result == -1 || result == 1 || result == 0) {
                recordMatchResult(result);
                resultCode = result;
                StartOutcomeEffect(result);
                PlayOutcomeMusic(result);
                statusMessage.clear();
                screen = Screen::Result;
            }
        }
    }

} // namespace

int RunGraphicsGame() {
    SetConfigFlags(FLAG_WINDOW_HIGHDPI);
    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Caro | Blue and White");
    InstallTextInput(GetWindowHandle());
    LoadUiFonts();
    LoadSettings();
    InitGameAudio();
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    while (!WindowShouldClose()) {
        if (screen != Screen::NameEntry && screen != Screen::SaveName) (void)TakeTypedText();
        if (screen == Screen::Menu) {
            if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) menuSelection = (menuSelection + 5) % 6;
            if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) menuSelection = (menuSelection + 1) % 6;
            if (IsKeyPressed(KEY_ENTER)) {
                if (menuSelection == 0) { modeSelection = 0; screen = Screen::ModeSelect; }
                else if (menuSelection == 1) { saveSelection = 0; RefreshSavedGames(); screen = Screen::SavedGames; }
                else if (menuSelection == 2) { settingsSelection = 0; screen = Screen::Settings; }
                else if (menuSelection == 3) screen = Screen::Help;
                else if (menuSelection == 4) { aboutScroll = 0; LoadAboutText(); screen = Screen::About; }
                else break;
            }
        }
        else if (screen == Screen::Settings) {
            if (IsKeyPressed(KEY_ESCAPE)) screen = Screen::Menu;
            if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) settingsSelection = (settingsSelection + 2) % 3;
            if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) settingsSelection = (settingsSelection + 1) % 3;
            const int direction = (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) ? 1 :
                ((IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)) ? -1 : 0);
            if (direction) {
                if (settingsSelection == 0) themeSelection = (themeSelection + direction + 3) % 3;
                else if (settingsSelection == 1) masterVolume = std::clamp(masterVolume + direction * 0.05f, 0.0f, 1.0f);
                else vietnamese = direction < 0;
                ApplyTheme(); SaveSettings();
                if (audioReady && IsMusicValid(backgroundMusic)) SetMusicVolume(backgroundMusic, masterVolume);
                if (audioReady && IsMusicValid(winMusic)) SetMusicVolume(winMusic, masterVolume);
                if (audioReady && IsMusicValid(loseMusic)) SetMusicVolume(loseMusic, masterVolume);
                if (audioReady && IsSoundValid(moveSound)) SetSoundVolume(moveSound, masterVolume);
            }
        }
        else if (screen == Screen::About) {
            const int maxScroll = std::max(0, static_cast<int>(aboutLines.size()) - AboutVisibleLines());
            if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_ENTER)) screen = Screen::Menu;
            else if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) aboutScroll = std::max(0, aboutScroll - 1);
            else if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) aboutScroll = std::min(maxScroll, aboutScroll + 1);
            const float wheel = GetMouseWheelMove();
            if (wheel != 0) aboutScroll = std::clamp(aboutScroll - static_cast<int>(wheel), 0, maxScroll);
        }
        else if (screen == Screen::Help) {
            if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_ENTER)) screen = Screen::Menu;
        }
        else if (screen == Screen::ModeSelect) {
            if (IsKeyPressed(KEY_ESCAPE)) screen = Screen::Menu;
            if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) modeSelection = (modeSelection + 2) % 3;
            if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) modeSelection = (modeSelection + 1) % 3;
            if (IsKeyPressed(KEY_ENTER)) {
                if (modeSelection == 0) StartNewGame();
                else if (modeSelection == 1) { difficultySelection = 0; screen = Screen::DifficultySelect; }
                else screen = Screen::Menu;
            }
        }
        else if (screen == Screen::DifficultySelect) {
            if (IsKeyPressed(KEY_ESCAPE)) screen = Screen::ModeSelect;
            if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) difficultySelection = (difficultySelection + 2) % 3;
            if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) difficultySelection = (difficultySelection + 1) % 3;
            if (IsKeyPressed(KEY_ENTER)) {
                if (difficultySelection == 0) StartBotSetup(BotDifficulty::Normal);
                else if (difficultySelection == 1) StartBotSetup(BotDifficulty::Hard);
                else screen = Screen::ModeSelect;
            }
        }
        else if (screen == Screen::NameEntry) {
            const bool confirmName = ReadNameInput();
            if (confirmName && !nameInput.empty()) {
                if (player1Input.empty()) {
                    player1Input = Utf32ToUtf8(nameInput);
                    SetName(PLAYER1, player1Input);
                    nameInput.clear();
                    statusMessage.clear();
                    if (botGame) {
                        SetName(PLAYER2, LocalizedBotName(botDifficulty));
                        StartFreshGame();
                    }
                }
                else if (Utf32ToUtf8(nameInput) != player1Input) {
                    SetName(PLAYER1, player1Input);
                    SetName(PLAYER2, Utf32ToUtf8(nameInput));
                    StartFreshGame();
                    statusMessage.clear();
                }
                else statusMessage = L("Choose a different name for player 2.", "Hãy chọn tên khác cho người chơi thứ hai.");
            }
        }
        else if (screen == Screen::SavedGames) {
            if (IsKeyPressed(KEY_ESCAPE)) screen = Screen::Menu;
            if (!savedGames.empty()) {
                if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) saveSelection = std::max(0, saveSelection - 1);
                if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) saveSelection = std::min(static_cast<int>(savedGames.size()) - 1, saveSelection + 1);
                if (IsKeyPressed(KEY_ENTER)) ContinueSavedGame();
                if (IsKeyPressed(KEY_DELETE)) {
                    deleteRecord(saveSelection);
                    RefreshSavedGames();
                }
            }
        }
        else if (screen == Screen::Playing) HandlePlayingInput();
        else if (screen == Screen::Pause) {
            if (IsKeyPressed(KEY_ESCAPE)) screen = Screen::Playing;
            if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) pauseSelection = (pauseSelection + 2) % 3;
            if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) pauseSelection = (pauseSelection + 1) % 3;
            if (IsKeyPressed(KEY_ENTER)) {
                if (pauseSelection == 0) screen = Screen::Playing;
                else if (pauseSelection == 1) {
                    savingFinishedGame = false;
                    nameInput = g_openedIndex >= 0 ? Utf8ToUtf32(g_openedRecord.name) : std::u32string();
                    statusMessage.clear();
                    screen = Screen::SaveName;
                }
                else {
                    statusMessage.clear();
                    screen = Screen::Menu;
                }
            }
        }
        else if (screen == Screen::SaveName) {
            if (ReadNameInput()) SaveCurrentGame();
        }
        else if (screen == Screen::Result && !Fx::Active() && !OutcomeEffectActive()) {
            if (IsKeyPressed(KEY_S)) {
                savingFinishedGame = true;
                nameInput.clear();
                statusMessage.clear();
                screen = Screen::SaveName;
            }
            else if (IsKeyPressed(KEY_ESCAPE)) {
                statusMessage.clear();
                screen = Screen::Menu;
            }
            else if (IsKeyPressed(KEY_ENTER)) StartFreshGame();
        }

        UpdateGameAudio();
        BeginDrawing();
        ClearBackground(BACKGROUND);
        switch (screen) {
        case Screen::Menu: DrawMenu(); break;
        case Screen::ModeSelect: DrawModeSelect(); break;
        case Screen::DifficultySelect: DrawDifficultySelect(); break;
        case Screen::NameEntry: DrawNameEntry(); break;
        case Screen::SavedGames: DrawSavedGames(); break;
        case Screen::Settings: DrawSettings(); break;
        case Screen::Help: DrawHelp(); break;
        case Screen::About: DrawAbout(); break;
        case Screen::Playing: DrawBoard(); break;
        case Screen::Pause: DrawPause(); break;
        case Screen::SaveName: DrawSaveName(); break;
        case Screen::Result: DrawResult(); break;
        }
        EndDrawing();
    }

    if (audioReady) {
        if (IsMusicValid(backgroundMusic)) UnloadMusicStream(backgroundMusic);
        if (IsMusicValid(winMusic)) UnloadMusicStream(winMusic);
        if (IsMusicValid(loseMusic)) UnloadMusicStream(loseMusic);
        if (IsSoundValid(moveSound)) UnloadSound(moveSound);
        CloseAudioDevice();
    }
    if (customFontLoaded) UnloadFont(uiFont);
    CloseWindow();
    return 0;
}
