#include "Tutorial.h"

static const int G = 1, E = 2, N1 = 3, N2 = 4, F = 11, M = 12, X = 14;

Tutorial::Tutorial(Vector2 origin, const char *bgHexCode) : Scene{ origin, bgHexCode } {}

Tutorial::~Tutorial() { shutdown(); }

void Tutorial::initialise()
{
    mGameState.nextSceneID = NO_SCENE;
    mGameState.playerHit   = false;
    mGameState.player      = nullptr;
    mPage = 0;
    mTime = 0.0f;

    mTiles    = LoadTexture("assets/tiles.png");
    mExplorer = LoadTexture("assets/explorer.png");
    mBird     = LoadTexture("assets/bird.png");
    mMole     = LoadTexture("assets/mole.png");
    mFairy    = LoadTexture("assets/fairy.png");
    mSelect   = LoadSound("assets/select.mp3");

    mGameState.bgm = LoadMusicStream("assets/music_menu.ogg");
    SetMusicVolume(mGameState.bgm, 0.3f);
    PlayMusicStream(mGameState.bgm);
}

void Tutorial::processInput(Vector2 worldMouse)
{
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D))
    {
        PlaySound(mSelect);
        if (mPage == PAGE_COUNT - 1) mGameState.nextSceneID = LEVEL_A;
        else mPage++;
    }
    else if ((IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)) && mPage > 0)
    {
        PlaySound(mSelect);
        mPage--;
    }
    else if (IsKeyPressed(KEY_BACKSPACE))
    {
        PlaySound(mSelect);
        mGameState.nextSceneID = MENU;
    }
}

void Tutorial::update(float deltaTime)
{
    UpdateMusicStream(mGameState.bgm);
    mTime += deltaTime;
}

void Tutorial::drawBoard(const int *tiles, int columns, int rows, float x, float y, float size)
{
    DrawRectangle(x - 6, y - 6, columns * size + 12, rows * size + 12, ColorFromHex("#2b1d14"));

    for (int r = 0; r < rows; r++)
        for (int c = 0; c < columns; c++)
            DrawTexturePro(mTiles, getUVRectangle(&mTiles, tiles[r * columns + c] - 1, 3, 8),
                           { x + c * size, y + r * size, size, size }, { 0, 0 }, 0, WHITE);
}

void Tutorial::drawFrame(Texture2D texture, int frame, int rows, int columns, float x, float y, float size)
{
    DrawTexturePro(texture, getUVRectangle(&texture, frame, rows, columns),
                   { x, y, size, size }, { size / 2, size / 2 }, 0, WHITE);
}

void Tutorial::render()
{
    ClearBackground(ColorFromHex(mBGColourHexCode));

    float cx = mOrigin.x;
    int   blink = static_cast<int>(mTime * 4) % 4;
    bool  pulse = fmodf(mTime, 1.0f) < 0.6f;

    char pageText[32];
    snprintf(pageText, sizeof(pageText), "HOW TO PLAY  (%d/%d)", mPage + 1, PAGE_COUNT);
    drawCentredText(pageText, cx, 20, 20, ColorFromHex("#8ce99a"));

    switch (mPage)
    {
    case 0:
    {
        drawShadowText("THE GOAL", cx, 60, 48, ColorFromHex("#ffd84d"));
        drawCentredText("Walk your explorer from the bottom-left corner", cx, 130, 24, WHITE);
        drawCentredText("to the glowing stairs in the top-right corner.", cx, 160, 24, WHITE);

        int row[] = { E, G, G, G, G, X };
        drawBoard(row, 6, 1, cx - 216, 250, 72);
        drawFrame(mExplorer, 8 + blink, 4, 4, cx - 180, 286, 72);

        drawCentredText("Some grass tiles are hiding MINES.", cx, 360, 24, ColorFromHex("#ff8787"));
        drawCentredText("Step on one and you lose a life (you have 3 for the whole game).", cx, 392, 20, LIGHTGRAY);
        drawCentredText("The stairs stay LOCKED until you uncover every safe tile.", cx, 430, 22, ColorFromHex("#ffd84d"));
        drawCentredText("Luckily, the field gives you clues...", cx, 470, 22, ColorFromHex("#c3fae8"));
        break;
    }

    case 1:
    {
        drawShadowText("NUMBERS ARE CLUES", cx, 60, 48, ColorFromHex("#ffd84d"));
        drawCentredText("Every safe tile you step on shows a number: how many mines", cx, 130, 22, WHITE);
        drawCentredText("are touching it, counting all 8 tiles around it (diagonals too).", cx, 158, 22, WHITE);

        int hidden[] = { G, G, G,  G, N2, G,  G, G, G };
        int shown[]  = { M, E, E,  E, N2, E,  E, E, M };
        drawBoard(hidden, 3, 3, cx - 300, 220, 64);
        drawBoard(shown,  3, 3, cx + 108, 220, 64);
        drawShadowText("->", cx, 300, 48, WHITE);

        drawCentredText("what you see", cx - 204, 430, 20, LIGHTGRAY);
        drawCentredText("what's really there", cx + 204, 430, 20, LIGHTGRAY);
        drawCentredText("This 2 means exactly 2 of the 8 tiles around it are mines.", cx, 480, 22,
                        ColorFromHex("#ffa94d"));
        break;
    }

    case 2:
    {
        drawShadowText("BLANK TILES", cx, 60, 48, ColorFromHex("#ffd84d"));
        drawCentredText("A blank tile means ZERO mines are touching it.", cx, 130, 24, WHITE);
        drawCentredText("So the game safely opens up everything around it for you!", cx, 162, 22, WHITE);

        int board[] = { E, E, N1, G, G,
                        E, E, N1, G, G,
                        E, E, N1, N2, G,
                        E, E, E,  N1, G };
        drawBoard(board, 5, 4, cx - 160, 220, 64);
        drawFrame(mExplorer, 12 + blink, 4, 4, cx - 128, 220 + 64 * 3 + 32, 64);

        drawCentredText("The numbers at the edge of the opened area are where", cx, 500, 20, LIGHTGRAY);
        drawCentredText("the danger starts. That's where you need to think.", cx, 524, 20, LIGHTGRAY);
        break;
    }

    case 3:
    {
        drawShadowText("FIGURING IT OUT", cx, 60, 48, ColorFromHex("#ffd84d"));
        drawCentredText("Look at the 1 in the middle. It only touches ONE grass tile...", cx, 130, 22, WHITE);

        int before[] = { E, N1, G,  E, N1, N1,  E, E, E };
        int after[]  = { E, N1, F,  E, N1, N1,  E, E, E };
        drawBoard(before, 3, 3, cx - 300, 200, 64);
        drawBoard(after,  3, 3, cx + 108, 200, 64);
        drawShadowText("->", cx, 280, 48, WHITE);

        if (pulse)
            {
            DrawRectangleLines(cx - 300 + 128, 200, 64, 64, ColorFromHex("#ff6b6b"));
            DrawRectangleLines(cx - 300 + 129, 201, 62, 62, ColorFromHex("#ff6b6b"));
            DrawRectangleLines(cx - 300 + 130, 202, 60, 60, ColorFromHex("#ff6b6b"));
        }

        drawCentredText("...so that tile HAS to be the mine. Flag it! (click it, or press F)", cx, 420, 22,
                        ColorFromHex("#ffa94d"));
        drawCentredText("Once a number has all its mines flagged, every other tile", cx, 462, 20, LIGHTGRAY);
        drawCentredText("touching it is safe to step on.", cx, 486, 20, LIGHTGRAY);
        drawCentredText("Stuck and have to guess? That's what jumps are for (next page).", cx, 526, 20, LIGHTGRAY);
        break;
    }

    case 4:
    {
        drawShadowText("CONTROLS", cx, 60, 48, ColorFromHex("#ffd84d"));

        const char *keys[] = { "W A S D / ARROWS", "CLICK  or  F", "SPACE", "ESC" };
        const char *what[] = {
            "Move one tile at a time",
            "Plant or remove a flag (flagged tiles are blocked)",
            "Jump 2 tiles forward, right over the next tile. Limited!",
            "Quit the game"
        };
        for (int i = 0; i < 4; i++)
        {
            float y = 150 + i * 75;
            DrawRectangle(cx - 430, y - 10, 250, 46, ColorFromHex("#343a40"));
            drawCentredText(keys[i], cx - 305, y, 22, ColorFromHex("#ffd84d"));
            DrawText(what[i], cx - 160, y + 2, 19, WHITE);
        }
        drawCentredText("The top bar shows your lives, jumps, mines left and safe tiles left.", cx, 470, 20, LIGHTGRAY);
        drawCentredText("Level 1 is small and easy, so it's a great place to practise!", cx, 500, 20,
                        ColorFromHex("#c3fae8"));
        break;
    }


    case 5:
    {
        drawShadowText("HELPERS", cx, 60, 48, ColorFromHex("#ffd84d"));
        drawCentredText("Friendly critters roam the fields. Walk into one to use its power!", cx, 130, 22, WHITE);

        drawFrame(mBird,  2 + blink % 2, 2, 2, cx - 300, 260, 96);
        drawFrame(mMole,  2 + blink % 2, 2, 2, cx,       260, 96);
        drawFrame(mFairy, blink,         1, 4, cx + 300, 260, 96);

        drawCentredText("BIRD", cx - 300, 330, 24, ColorFromHex("#74c0fc"));
        drawCentredText("flies back and forth", cx - 300, 362, 18, LIGHTGRAY);
        drawCentredText("plants a flag on a mine", cx - 300, 384, 18, WHITE);
        drawCentredText("MOLE", cx, 330, 24, ColorFromHex("#e8a982"));
        drawCentredText("digs toward you when close", cx, 362, 18, LIGHTGRAY);
        drawCentredText("clears the safe tiles around you", cx, 384, 18, WHITE);
        drawCentredText("WINGED HEART", cx + 300, 330, 24, ColorFromHex("#ff8787"));
        drawCentredText("flies in circles", cx + 300, 362, 18, LIGHTGRAY);
        drawCentredText("gives you an extra life", cx + 300, 384, 18, WHITE);

        drawCentredText("Careful: they move over hidden tiles, so chasing them can be risky!", cx, 450, 20,
                        ColorFromHex("#c3fae8"));
        break;
    }
    }

    const char *next = mPage == PAGE_COUNT - 1 ? "ENTER: start Level 1!" : "ENTER / RIGHT: next";
    if (pulse || mPage != PAGE_COUNT - 1)
        drawCentredText(next, cx + 250, 565, 20, WHITE);
    if (mPage > 0) drawCentredText("LEFT: back", cx - 250, 565, 20, LIGHTGRAY);
    drawCentredText("BACKSPACE: menu", cx, 565, 20, GRAY);
}

void Tutorial::shutdown()
{
    if (mGameState.bgm.stream.buffer != nullptr)
    {
        UnloadMusicStream(mGameState.bgm);
        mGameState.bgm = {};
        UnloadTexture(mTiles); UnloadTexture(mExplorer); UnloadTexture(mBird);
        UnloadTexture(mMole);  UnloadTexture(mFairy);    UnloadSound(mSelect);
    }
}
