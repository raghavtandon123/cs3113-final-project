#ifndef SCENE_H
#define SCENE_H

#include "Entity.h"

struct GameState
{
    Entity               *player = nullptr;
    Map                  *map    = nullptr;
    std::vector<Entity *> props;

    Music bgm = {};

    bool    playerHit    = false;
    bool    gotExtraLife = false;
    SceneID nextSceneID  = NO_SCENE;

    const char *levelName = "";
    const char *tip       = "";
    int         jumpsLeft = 0;
    int         minesLeft = 0;
    int         tilesLeft = 0;
    float       hitFlash  = 0.0f;
    float       shake     = 0.0f;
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
