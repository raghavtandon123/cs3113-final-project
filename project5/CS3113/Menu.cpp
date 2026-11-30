#include "Menu.h"

Menu::Menu(Vector2 origin, const char *bgHexCode) : Scene{ origin, bgHexCode } {}

Menu::~Menu() { shutdown(); }

void Menu::initialise()
{
    mGameState.nextSceneID = NO_SCENE;
    mGameState.playerHit   = false;
    mTime = 0.0f;

    mTiles  = LoadTexture("assets/tiles.png");
    mSelect = LoadSound("assets/select.mp3");

    mGameState.bgm = LoadMusicStream("assets/music_menu.ogg");
    SetMusicVolume(mGameState.bgm, 0.45f);
    PlayMusicStream(mGameState.bgm);

    std::map<Direction, std::vector<int>> explorerAtlas = {
        { LEFT,  {  0,  1,  2,  3 } }, { UP,   {  4,  5,  6,  7 } },
        { RIGHT, {  8,  9, 10, 11 } }, { DOWN, { 12, 13, 14, 15 } },
    };
    mGameState.player = nullptr;
    mGameState.props.push_back(new Entity(
        { mOrigin.x, mOrigin.y - 70.0f }, { 96.0f, 96.0f }, "assets/explorer.png",
        ATLAS, { 4, 4 }, explorerAtlas, NONE));
    mGameState.props.back()->setDirection(DOWN);
}

void Menu::processInput(Vector2 worldMouse)
{
    if (IsKeyPressed(KEY_ENTER))
    {
        PlaySound(mSelect);
        mGameState.nextSceneID = LEVEL_A;
    }
    else if (IsKeyPressed(KEY_T))
    {
        PlaySound(mSelect);
        mGameState.nextSceneID = TUTORIAL;
    }
}

void Menu::update(float deltaTime)
{
    UpdateMusicStream(mGameState.bgm);
    mTime += deltaTime;

    for (Entity *e : mGameState.props) e->update(deltaTime, nullptr, nullptr, nullptr, 0);
}

void Menu::render()
{
    ClearBackground(ColorFromHex(mBGColourHexCode));

    int pattern[] = { 1, 3, 2, 4, 11, 1, 15, 5, 2, 3, 1, 11, 2, 6, 15, 1, 3, 2, 4, 1, 11 };
    for (int i = 0; i < 21; i++)
    {
        Rectangle source = getUVRectangle(&mTiles, pattern[i] - 1, 3, 8);
        DrawTexturePro(mTiles, source, { i * 48.0f, 0, 48, 48 }, { 0, 0 }, 0, WHITE);
        DrawTexturePro(mTiles, getUVRectangle(&mTiles, pattern[20 - i] - 1, 3, 8),
                       { i * 48.0f, mOrigin.y * 2 - 48, 48, 48 }, { 0, 0 }, 0, WHITE);
    }

    drawShadowText("MINE HOP", mOrigin.x, 70, 84, ColorFromHex("#ffd84d"));
    drawCentredText("a Minesweeper adventure", mOrigin.x, 160, 22, ColorFromHex("#c3fae8"));

    for (Entity *e : mGameState.props) e->render();

    drawShadowText("Press ENTER to start", mOrigin.x, 330, 34, WHITE);

    drawCentredText("New to Minesweeper?  Press T for the tutorial!", mOrigin.x, 380, 22,
                    ColorFromHex("#ffa94d"));

    drawCentredText("HOW TO PLAY", mOrigin.x, 425, 20, ColorFromHex("#8ce99a"));
    drawCentredText("Uncover every safe tile to unlock the stairs. Numbers count nearby mines.", mOrigin.x, 450, 18, LIGHTGRAY);
    drawCentredText("Catch the bird, mole and winged heart for help. 3 lives for the whole game.", mOrigin.x, 472, 18, LIGHTGRAY);
    drawCentredText("WASD / arrows: move     CLICK or F: flag     SPACE: jump 2 tiles", mOrigin.x, 500, 18, WHITE);
}

void Menu::shutdown()
{
    for (Entity *e : mGameState.props) delete e;
    mGameState.props.clear();

    if (mGameState.bgm.stream.buffer != nullptr)
    {
        UnloadMusicStream(mGameState.bgm);
        mGameState.bgm = {};
        UnloadTexture(mTiles);
        UnloadSound(mSelect);
    }
}
