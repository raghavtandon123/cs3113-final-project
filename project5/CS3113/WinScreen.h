#ifndef WINSCREEN_H
#define WINSCREEN_H

#include "Scene.h"

class WinScreen : public Scene
{
private:
    Sound mJingle = {};
    Sound mSelect = {};
    Texture2D mText = {};
    float mTime   = 0.0f;

public:
    WinScreen(Vector2 origin, const char *bgHexCode);
    ~WinScreen();

    void initialise() override;
    void processInput(Vector2 worldMouse) override;
    void update(float deltaTime) override;
    void render() override;
    void shutdown() override;
};

#endif // WINSCREEN_H
