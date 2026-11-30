#include "LoseScreen.h"

LoseScreen::LoseScreen(Vector2 origin, const char *bgHexCode) : Scene{ origin, bgHexCode } {}

LoseScreen::~LoseScreen() { shutdown(); }

void LoseScreen::initialise()
{
    mGameState.nextSceneID = NO_SCENE;
    mGameState.playerHit   = false;
    mGameState.player      = nullptr;
    mTime = 0.0f;

    mJingle = LoadSound("assets/lose.mp3");
    mSelect = LoadSound("assets/select.mp3");
    PlaySound(mJingle);

    std::map<Direction, std::vector<int>> atlas = { { DOWN, { 12, 13, 14, 15 } }, { LEFT, { 0, 1, 2, 3 } }, { RIGHT, { 8, 9, 10, 11 } }, { UP, { 4, 5, 6, 7 } } };
    mGameState.props.push_back(new Entity({ mOrigin.x, mOrigin.y + 10.0f }, { 110.0f, 110.0f },
        "assets/explorer.png", ATLAS, { 4, 4 }, atlas, NONE));
    mGameState.props.back()->setDirection(DOWN);
}

void LoseScreen::processInput(Vector2 worldMouse)
{
    if (IsKeyPressed(KEY_ENTER))
    {
        PlaySound(mSelect);
        mGameState.nextSceneID = MENU;
    }
}

void LoseScreen::update(float deltaTime)
{
    mTime += deltaTime;
    for (Entity *e : mGameState.props) e->update(deltaTime, nullptr, nullptr, nullptr, 0);
}

void LoseScreen::render()
{
    ClearBackground(ColorFromHex(mBGColourHexCode));

    drawShadowText("YOU LOSE", mOrigin.x, 90, 90, ColorFromHex("#ff6b6b"));

    for (Entity *e : mGameState.props) e->render();

    drawCentredText("Out of lives... the minefield wins this time.", mOrigin.x, 410, 24, WHITE);
    drawCentredText("Tip: when in doubt, plant a flag and count again!", mOrigin.x, 445, 20, LIGHTGRAY);

    drawCentredText("Press ENTER to return to the menu", mOrigin.x, 520, 26, ColorFromHex("#ffd84d"));
}

void LoseScreen::shutdown()
{
    for (Entity *e : mGameState.props) delete e;
    mGameState.props.clear();

    if (mJingle.frameCount > 0)
    {
        UnloadSound(mJingle);
        UnloadSound(mSelect);
        mJingle = {};
    }
}
