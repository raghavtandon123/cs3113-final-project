/**
* Author: Raghav Tandon
* Assignment: Mine Trek
* Date due: 12/07/2026, 2:00pm
* I pledge that I have completed this assignment without
* collaborating with anyone else, in conformance with the
* NYU School of Engineering Policies and Procedures on
* Academic Misconduct.
**/

#include "CS3113/LevelA.h"
#include "CS3113/LevelB.h"
#include "CS3113/LevelC.h"
#include "CS3113/Menu.h"
#include "CS3113/Tutorial.h"
#include "CS3113/WinScreen.h"
#include "CS3113/LoseScreen.h"
#include "CS3113/ShaderProgram.h"

// Global Constants
constexpr int SCREEN_WIDTH  = 1000,
              SCREEN_HEIGHT = 600,
              FPS           = 120,
              MAX_LIVES     = 3,
              LIVES_CAP     = 5,
              HUD_HEIGHT    = 44,
              TIP_HEIGHT    = 34;

constexpr float FIXED_TIMESTEP = 1.0f / 60.0f,
                LANTERN_RADIUS = 150.0f,
                MAX_SHAKE      = 9.0f,
                FADE_SPEED     = 2.0f;

constexpr Vector2 ORIGIN = { SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 };

// Global Variables
AppStatus gAppStatus       = RUNNING;
float     gPreviousTicks   = 0.0f,
          gTimeAccumulator = 0.0f,
          gFadeAlpha       = 1.0f;

Camera2D      gCamera = {};
ShaderProgram gShader;
Texture2D     gHearts;
Texture2D     gDigits;
Texture2D     gLevelNames[3];
Texture2D     gMinesLabel;
Texture2D     gTilesLabel;
Texture2D     gTips[TIP_COUNT];
int           gLives  = MAX_LIVES;

Scene                     *gCurrentScene = nullptr;
std::map<SceneID, Scene *> gScenes       = {};

// Function Declarations
void switchToScene(Scene *scene);
void initialise();
void processInput();
void update();
void render();
void shutdown();

float clampFloat(float value, float low, float high)
{
    return fminf(fmaxf(value, low), high);
}

Vector2 cameraGoal()
{
    GameState state = gCurrentScene->getState();
    if (state.player == nullptr || state.map == nullptr) return ORIGIN;

    Vector2 goal = state.player->getPosition();
    Map    *map  = state.map;

    const float margin     = 16.0f;
    const float viewTop    = HUD_HEIGHT + margin;
    const float viewBottom = SCREEN_HEIGHT - TIP_HEIGHT - margin;

    float fieldWidth = map->getRightBoundary() - map->getLeftBoundary();
    if (fieldWidth <= SCREEN_WIDTH - 2 * margin) goal.x = ORIGIN.x;
    else goal.x = clampFloat(goal.x, map->getLeftBoundary() - margin + ORIGIN.x,
                                     map->getRightBoundary() + margin - ORIGIN.x);

    float fieldHeight = map->getBottomBoundary() - map->getTopBoundary();
    float viewCentre  = (viewTop + viewBottom) / 2.0f;
    if (fieldHeight <= viewBottom - viewTop)
        goal.y = (map->getTopBoundary() + map->getBottomBoundary()) / 2.0f + (ORIGIN.y - viewCentre);
    else goal.y = clampFloat(goal.y, map->getTopBoundary() - viewTop + ORIGIN.y,
                                     map->getBottomBoundary() + (SCREEN_HEIGHT - viewBottom) - ORIGIN.y);

    return goal;
}

void switchToScene(Scene *scene)
{
    if (gCurrentScene) gCurrentScene->shutdown();

    gCurrentScene = scene;
    gCurrentScene->initialise();

    gCamera.target = cameraGoal();
    gFadeAlpha     = 1.0f;
}

void initialise()
{
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Mine Trek");
    InitAudioDevice();
    srand(static_cast<unsigned int>(time(nullptr)));

    gShader.load("shaders/vertex.glsl", "shaders/fragment.glsl");
    gHearts = LoadTexture("assets/hearts.png");
    gDigits = LoadTexture("assets/text/digits.png");
    gMinesLabel = LoadTexture("assets/text/label_mines.png");
    gTilesLabel = LoadTexture("assets/text/label_tiles.png");

    const char *levelNameFiles[3] = {
        "assets/text/level_1.png", "assets/text/level_2.png", "assets/text/level_3.png"
    };
    for (int i = 0; i < 3; i++) gLevelNames[i] = LoadTexture(levelNameFiles[i]);

    const char *tipFiles[TIP_COUNT] = {
        "assets/text/tip_level_1.png", "assets/text/tip_level_2.png", "assets/text/tip_level_3.png",
        "assets/text/message_cleared.png", "assets/text/message_locked.png",
        "assets/text/message_bird.png", "assets/text/message_mole.png", "assets/text/message_life.png"
    };
    for (int i = 0; i < TIP_COUNT; i++) gTips[i] = LoadTexture(tipFiles[i]);

    gScenes[LEVEL_A]  = new LevelA(ORIGIN, "#1f3a24");
    gScenes[LEVEL_B]  = new LevelB(ORIGIN, "#1b2238");
    gScenes[LEVEL_C]  = new LevelC(ORIGIN, "#22131f");
    gScenes[MENU]     = new Menu(ORIGIN, "#1a1423");
    gScenes[TUTORIAL] = new Tutorial(ORIGIN, "#1a1423");
    gScenes[WIN]      = new WinScreen(ORIGIN, "#12261b");
    gScenes[LOSE]     = new LoseScreen(ORIGIN, "#2a1216");

    gCamera.offset   = ORIGIN;
    gCamera.rotation = 0.0f;
    gCamera.zoom     = 1.0f;

    switchToScene(gScenes[MENU]);

    SetTargetFPS(FPS);
}

void processInput()
{
    if (WindowShouldClose()) gAppStatus = TERMINATED;

    if      (IsKeyPressed(KEY_ONE))   { switchToScene(gScenes[LEVEL_A]); return; }
    else if (IsKeyPressed(KEY_TWO))   { switchToScene(gScenes[LEVEL_B]); return; }
    else if (IsKeyPressed(KEY_THREE)) { switchToScene(gScenes[LEVEL_C]); return; }

    if (gCurrentScene->getState().player != nullptr)
    {
        gCurrentScene->getState().player->resetMovement();

        if      (IsKeyDown(KEY_A)) gCurrentScene->getState().player->moveLeft();
        else if (IsKeyDown(KEY_D)) gCurrentScene->getState().player->moveRight();

        if      (IsKeyDown(KEY_W)) gCurrentScene->getState().player->moveUp();
        else if (IsKeyDown(KEY_S)) gCurrentScene->getState().player->moveDown();

        // to avoid faster diagonal speed
        if (GetLength(gCurrentScene->getState().player->getMovement()) > 1.0f)
            gCurrentScene->getState().player->normaliseMovement();
    }

    Vector2 mouse = GetMousePosition();
    Vector2 worldMouse = {
        (mouse.x - gCamera.offset.x) / gCamera.zoom + gCamera.target.x,
        (mouse.y - gCamera.offset.y) / gCamera.zoom + gCamera.target.y
    };

    gCurrentScene->processInput(worldMouse);
}

void update()
{
    // Delta time
    float ticks     = static_cast<float>(GetTime());
    float deltaTime = ticks - gPreviousTicks;
    gPreviousTicks  = ticks;

    gFadeAlpha = fmaxf(0.0f, gFadeAlpha - FADE_SPEED * deltaTime);

    // Fixed timestep
    deltaTime += gTimeAccumulator;

    if (deltaTime < FIXED_TIMESTEP)
    {
        gTimeAccumulator = deltaTime;
        return;
    }

    while (deltaTime >= FIXED_TIMESTEP)
    {
        gCurrentScene->update(FIXED_TIMESTEP);
        deltaTime -= FIXED_TIMESTEP;

        Vector2 goal = cameraGoal();
        panCamera(&gCamera, &goal);
    }

    gTimeAccumulator = deltaTime;
}

// draws a number using the 0-9 digit sprite sheet, ending at rightX; returns where it starts
float drawNumber(int value, float rightX, float y)
{
    std::string digits = std::to_string(value);
    float cellWidth = gDigits.width / 10.0f;
    float x = rightX - digits.size() * cellWidth;

    for (size_t i = 0; i < digits.size(); i++)
    {
        Rectangle source = getUVRectangle(&gDigits, digits[i] - '0', 1, 10);
        DrawTexturePro(gDigits, source, { x + i * cellWidth, y, cellWidth, source.height },
                       { 0.0f, 0.0f }, 0.0f, WHITE);
    }
    return x;
}

void drawHUD()
{
    GameState state = gCurrentScene->getState();

    DrawRectangle(0, 0, SCREEN_WIDTH, HUD_HEIGHT, { 15, 10, 20, 225 });
    drawImage(&gLevelNames[state.levelNumber - 1], 16.0f, 10.0f);

    int hearts = gLives > MAX_LIVES ? gLives : MAX_LIVES;
    for (int i = 0; i < hearts; i++)
    {
        Rectangle source = getUVRectangle(&gHearts, i < gLives ? 0 : 1, 1, 2);
        DrawTexturePro(gHearts, source, { 330.0f + i * 36.0f, 6, 32, 32 }, { 0, 0 }, 0, WHITE);
    }

    // "MINES: 4    TILES LEFT: 12", built from right to left
    float x = drawNumber(state.tilesLeft, SCREEN_WIDTH - 16.0f, 10.0f);
    x -= gTilesLabel.width + 4.0f;
    drawImage(&gTilesLabel, x, 10.0f);
    x = drawNumber(state.minesLeft, x - 28.0f, 10.0f);
    x -= gMinesLabel.width + 4.0f;
    drawImage(&gMinesLabel, x, 10.0f);

    if (state.tip != NO_TIP)
    {
        DrawRectangle(0, SCREEN_HEIGHT - TIP_HEIGHT, SCREEN_WIDTH, TIP_HEIGHT, { 15, 10, 20, 200 });
        drawImageCentred(&gTips[state.tip], ORIGIN.x, SCREEN_HEIGHT - 26.0f);
    }
}

void render()
{
    GameState state   = gCurrentScene->getState();
    bool      inLevel = state.player != nullptr;

    // screen shake when a mine goes off
    Camera2D view = gCamera;
    if (state.shake > 0.0f)
    {
        float strength = state.shake * MAX_SHAKE;
        view.target.x += (rand() % 200 - 100) / 100.0f * strength;
        view.target.y += (rand() % 200 - 100) / 100.0f * strength;
    }

    BeginDrawing();
    BeginMode2D(view);

    if (inLevel)
    {
        gShader.begin();
        gShader.setVector2("lightPosition", state.player->getPosition());
        gShader.setFloat("lanternRadius", LANTERN_RADIUS);
        gShader.setFloat("hitFlash", state.hitFlash);
    }

    gCurrentScene->render();

    if (inLevel) gShader.end();

    EndMode2D();

    if (inLevel) drawHUD();

    if (gFadeAlpha > 0.0f)
        DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, gFadeAlpha));

    EndDrawing();
}

void shutdown()
{
    if (gCurrentScene) gCurrentScene->shutdown();

    for (std::pair<const SceneID, Scene *> &entry : gScenes)
        delete entry.second;

    gScenes.clear();

    gShader.unload();
    UnloadTexture(gDigits);
    UnloadTexture(gMinesLabel);
    UnloadTexture(gTilesLabel);
    for (int i = 0; i < 3; i++) UnloadTexture(gLevelNames[i]);
    for (int i = 0; i < TIP_COUNT; i++) UnloadTexture(gTips[i]);
    UnloadTexture(gHearts);
    CloseAudioDevice();
    CloseWindow();
}

int main(void)
{
    initialise();

    while (gAppStatus == RUNNING)
    {
        processInput();
        update();

        GameState state = gCurrentScene->getState();

        if (state.gotExtraLife)
        {
            if (gLives < LIVES_CAP) gLives++;
            gCurrentScene->useExtraLife();
        }

        if (state.playerHit)
        {
            gLives--;

            if (gLives <= 0) switchToScene(gScenes[LOSE]);
            else switchToScene(gCurrentScene);
        }
        else if (state.nextSceneID != NO_SCENE)
        {
            if (state.nextSceneID == MENU || state.nextSceneID == LEVEL_A) gLives = MAX_LIVES;
            switchToScene(gScenes[state.nextSceneID]);
        }

        render();
    }

    shutdown();

    return 0;
}
