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

    for (int i = 0; i < PAGE_COUNT; i++)
    {
        std::string path = "assets/text/tutorial_" + std::to_string(i + 1) + ".png";
        mPageText[i] = LoadTexture(path.c_str());
    }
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

    switch (mPage)
    {
    case 0:
    {
        int row[] = { E, G, G, G, G, X };
        drawBoard(row, 6, 1, cx - 216, 250, 72);
        drawFrame(mExplorer, 8 + blink, 4, 4, cx - 180, 286, 72);
        break;
    }

    case 1:
    {
        int hidden[] = { G, G, G,  G, N2, G,  G, G, G };
        int shown[]  = { M, E, E,  E, N2, E,  E, E, M };
        drawBoard(hidden, 3, 3, cx - 300, 220, 64);
        drawBoard(shown,  3, 3, cx + 108, 220, 64);
        break;
    }

    case 2:
    {
        int board[] = { E, E, N1, G, G,
                        E, E, N1, G, G,
                        E, E, N1, N2, G,
                        E, E, E,  N1, G };
        drawBoard(board, 5, 4, cx - 160, 220, 64);
        drawFrame(mExplorer, 12 + blink, 4, 4, cx - 128, 220 + 64 * 3 + 32, 64);
        break;
    }

    case 3:
    {
        int before[] = { E, N1, G,  E, N1, N1,  E, E, E };
        int after[]  = { E, N1, F,  E, N1, N1,  E, E, E };
        drawBoard(before, 3, 3, cx - 300, 200, 64);
        drawBoard(after,  3, 3, cx + 108, 200, 64);

        if (pulse)
        {
            DrawRectangleLines(cx - 300 + 128, 200, 64, 64, ColorFromHex("#ff6b6b"));
            DrawRectangleLines(cx - 300 + 129, 201, 62, 62, ColorFromHex("#ff6b6b"));
            DrawRectangleLines(cx - 300 + 130, 202, 60, 60, ColorFromHex("#ff6b6b"));
        }
        break;
    }

    case 4:
    {
        for (int i = 0; i < 3; i++)
        {
            float y = 180 + i * 90;
            DrawRectangle(cx - 430, y - 10, 250, 46, ColorFromHex("#343a40"));
        }
        break;
    }

    case 5:
    {
        drawFrame(mBird,  2 + blink % 2, 2, 2, cx - 300, 260, 96);
        drawFrame(mMole,  2 + blink % 2, 2, 2, cx,       260, 96);
        drawFrame(mFairy, blink,         1, 4, cx + 300, 260, 96);
        break;
    }
    }

    drawImage(&mPageText[mPage], 0.0f, 0.0f);
}

void Tutorial::shutdown()
{
    if (mGameState.bgm.stream.buffer != nullptr)
    {
        UnloadMusicStream(mGameState.bgm);
        mGameState.bgm = {};
        UnloadTexture(mTiles); UnloadTexture(mExplorer); UnloadTexture(mBird);
        UnloadTexture(mMole);  UnloadTexture(mFairy);    UnloadSound(mSelect);

        for (int i = 0; i < PAGE_COUNT; i++) UnloadTexture(mPageText[i]);
    }
}
