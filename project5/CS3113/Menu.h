#ifndef MENU_H
#define MENU_H

#include "Scene.h"

class Menu : public Scene
{
private:
    Texture2D mTiles   = {};
    Texture2D mText    = {};
    Sound     mSelect  = {};
    float     mTime    = 0.0f;

public:
    Menu(Vector2 origin, const char *bgHexCode);
    ~Menu();

    void initialise() override;
    void processInput(Vector2 worldMouse) override;
    void update(float deltaTime) override;
    void render() override;
    void shutdown() override;
};

#endif // MENU_H
