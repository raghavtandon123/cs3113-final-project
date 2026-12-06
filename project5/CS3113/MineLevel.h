#ifndef MINE_LEVEL_H
#define MINE_LEVEL_H

#include "Scene.h"

enum TileID
{
    T_HIDDEN = 1, T_EMPTY = 2, T_NUM1 = 3,
    T_FLAG = 11, T_MINE = 12, T_BOOM = 13, T_EXIT = 14,
    T_HIDDEN_ALT = 15, T_WRONG_FLAG = 16, T_EXIT_LOCKED = 17
};

struct LevelConfig
{
    int         columns;
    int         rows;
    int         mineCount;
    int         levelNumber;
    const char *musicPath;
    TipID       tip;
    SceneID     nextScene;
};

enum PlayState { PLAYING, DYING, CLEARED };

class MineLevel : public Scene
{
protected:
    LevelConfig mConfig;

    std::vector<unsigned int> mLevelData;
    std::vector<bool>         mIsMine;
    std::vector<bool>         mIsRevealed;
    std::vector<bool>         mIsFlagged;
    std::vector<int>          mAdjacentMines;

    int mStartCol = 0, mStartRow = 0;
    int mExitCol  = 0, mExitRow  = 0;
    int mPlayerCol = 0, mPlayerRow = 0;
    int mHoverCol  = -1, mHoverRow = -1;

    PlayState   mPlayState       = PLAYING;
    float       mStateTimer      = 0.0f;
    bool        mShowAllMines    = false;
    bool        mStairsOpen      = false;
    int         mFlagsPlaced     = 0;
    bool        mMouseWasDown    = false;
    TipID       mMessage         = NO_TIP;
    float       mMessageTimer    = 0.0f;

    Sound mStepSound, mRevealSound, mFlagSound, mUnflagSound,
          mExplosionSound, mBlockedSound, mUnlockSound, mClearSound,
          mHelperFlagSound, mHelperClearSound, mExtraLifeSound;

    static constexpr float TILE_SIZE        = 48.0f;
    static constexpr float WALK_SPEED       = 140.0f;
    static constexpr float FOOT_SIZE        = 20.0f;
    static constexpr float MINE_HITBOX_SIZE = 32.0f;
    static constexpr float PLAYER_SIZE      = 48.0f;
    static constexpr float MESSAGE_TIME     = 2.5f;
    static constexpr int   SAFE_RADIUS      = 2;

    int     index(int col, int row) const { return row * mConfig.columns + col; }
    bool    inBounds(int col, int row) const;
    Vector2 tileCentre(int col, int row) const;
    bool    worldToTile(Vector2 world, int *col, int *row) const;

    void generateField();
    void countAdjacentMines();
    bool solvableWithoutGuessing() const;
    bool allSafeTilesConnected() const;
    int  revealFrom(int col, int row);
    int  safeTilesLeft() const;
    void refreshTiles();
    void showMessage(TipID message);

    void toggleFlag(int col, int row);
    void enterTile(int col, int row);
    bool isBlocked(Vector2 position) const;
    bool onMineHitbox(int col, int row) const;
    void loseLife();
    void useHelper(Entity *helper);

    void addBird(int row, int fromCol, int toCol, int speed);
    void addMole(int col, int row, float rangeInTiles, int speed);
    void addFairy(float col, float row, float radiusInTiles, float speed, float startAngle);

    virtual void spawnHelpers() = 0;

public:
    MineLevel(Vector2 origin, const char *bgHexCode, LevelConfig config);
    virtual ~MineLevel();

    void initialise() override;
    void processInput(Vector2 worldMouse) override;
    void update(float deltaTime) override;
    void render() override;
    void shutdown() override;
};

#endif // MINE_LEVEL_H
