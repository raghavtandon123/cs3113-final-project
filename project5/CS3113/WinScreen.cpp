#include "WinScreen.h"

WinScreen::WinScreen(Vector2 origin, const char *bgHexCode) : Scene{ origin, bgHexCode } {}

WinScreen::~WinScreen() { shutdown(); }

void WinScreen::initialise()
{
    mGameState.nextSceneID = NO_SCENE;
    mGameState.playerHit   = false;
    mGameState.player      = nullptr;
    mTime = 0.0f;

    mJingle = LoadSound("assets/win.mp3");
    mSelect = LoadSound("assets/select.mp3");
    PlaySound(mJingle);

    std::map<Direction, std::vector<int>> atlas = { { DOWN, { 12, 13, 14, 15 } }, { LEFT, { 0, 1, 2, 3 } }, { RIGHT, { 8, 9, 10, 11 } }, { UP, { 4, 5, 6, 7 } } };
    mGameState.props.push_back(new Entity({ mOrigin.x, mOrigin.y + 10.0f }, { 110.0f, 110.0f },
        "assets/explorer.png", ATLAS, { 4, 4 }, atlas, NONE));
    mGameState.props.back()->setDirection(DOWN);
}

void WinScreen::processInput(Vector2 worldMouse)
{
    if (IsKeyPressed(KEY_ENTER))
    {
        PlaySound(mSelect);
        mGameState.nextSceneID = MENU;
    }
}

void WinScreen::update(float deltaTime)
{
    mTime += deltaTime;
    for (Entity *e : mGameState.props) e->update(deltaTime, nullptr, nullptr, nullptr, 0);
}

void WinScreen::render()
{
    ClearBackground(ColorFromHex(mBGColourHexCode));

    drawShadowText("YOU WIN!", mOrigin.x, 90, 90, ColorFromHex("#8ce99a"));

    for (Entity *e : mGameState.props) e->render();

    drawCentredText("You made it out of every minefield!", mOrigin.x, 410, 24, WHITE);
    drawCentredText("Your explorer lives to dig another day.", mOrigin.x, 445, 20, LIGHTGRAY);

    drawCentredText("Press ENTER to return to the menu", mOrigin.x, 520, 26, ColorFromHex("#ffd84d"));
}

void WinScreen::shutdown()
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
