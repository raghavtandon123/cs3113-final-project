#ifndef SCENE_H
#define SCENE_H

#include "Entity.h"

enum TipID
{
    NO_TIP = -1,
    TIP_LEVEL_1, TIP_LEVEL_2, TIP_LEVEL_3,
    MESSAGE_CLEARED, MESSAGE_LOCKED, MESSAGE_BIRD, MESSAGE_MOLE, MESSAGE_LIFE,
    TIP_COUNT
};

struct GameState
{
    Entity               *player = nullptr;
    Map                  *map    = nullptr;
    std::vector<Entity *> props;

    Music bgm = {};

    bool    playerHit    = false;
    bool    gotExtraLife = false;
    SceneID nextSceneID  = NO_SCENE;

    int   levelNumber = 0;
    TipID tip         = NO_TIP;
    int   minesLeft   = 0;
    int   tilesLeft   = 0;
    float hitFlash    = 0.0f;
    float shake       = 0.0f;
};

class Scene
{
protected:
    GameState   mGameState;
    Vector2     mOrigin;
    const char *mBGColourHexCode = "#000000";

public:
    Scene();
    Scene(Vector2 origin, const char *bgHexCode);
    virtual ~Scene() {}

    virtual void initialise() = 0;
    virtual void processInput(Vector2 worldMouse) {}
    virtual void update(float deltaTime) = 0;
    virtual void render() = 0;
    virtual void shutdown() = 0;

    void useExtraLife() { mGameState.gotExtraLife = false; }

    GameState   getState()           const { return mGameState;        }
    Vector2     getOrigin()          const { return mOrigin;           }
    const char *getBGColourHexCode() const { return mBGColourHexCode; }
};

#endif // SCENE_H
