#ifndef LOSESCREEN_H
#define LOSESCREEN_H

#include "Scene.h"

class LoseScreen : public Scene
{
private:
    Sound mJingle = {};
    Sound mSelect = {};
    Texture2D mText = {};
    float mTime   = 0.0f;

public:
    LoseScreen(Vector2 origin, const char *bgHexCode);
    ~LoseScreen();

    void initialise() override;
    void processInput(Vector2 worldMouse) override;
    void update(float deltaTime) override;
    void render() override;
    void shutdown() override;
};

#endif // LOSESCREEN_H
