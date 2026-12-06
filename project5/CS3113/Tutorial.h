#ifndef TUTORIAL_H
#define TUTORIAL_H

#include "Scene.h"

class Tutorial : public Scene
{
private:
    static constexpr int PAGE_COUNT = 6;

    Texture2D mTiles = {}, mExplorer = {}, mBird = {}, mMole = {}, mFairy = {};
    Texture2D mPageText[PAGE_COUNT] = {};
    Sound     mSelect = {};
    int       mPage   = 0;
    float     mTime   = 0.0f;

    void drawBoard(const int *tiles, int columns, int rows, float x, float y, float size);
    void drawFrame(Texture2D texture, int frame, int rows, int columns, float x, float y, float size);

public:
    Tutorial(Vector2 origin, const char *bgHexCode);
    ~Tutorial();

    void initialise() override;
    void processInput(Vector2 worldMouse) override;
    void update(float deltaTime) override;
    void render() override;
    void shutdown() override;
};

#endif // TUTORIAL_H
