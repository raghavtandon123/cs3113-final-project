#include "MineLevel.h"

static const int DIR_COL[4] = { -1, 0, 1, 0 }; // LEFT, UP, RIGHT, DOWN
static const int DIR_ROW[4] = { 0, -1, 0, 1 };

MineLevel::MineLevel(Vector2 origin, const char *bgHexCode, LevelConfig config)
    : Scene{ origin, bgHexCode }, mConfig{ config } {}

MineLevel::~MineLevel() { shutdown(); }

/*
    ----------- GRID HELPERS -----------
*/
bool MineLevel::inBounds(int col, int row) const
{
    return col >= 0 && col < mConfig.columns && row >= 0 && row < mConfig.rows;
}

Vector2 MineLevel::tileCentre(int col, int row) const
{
    float left = mOrigin.x - mConfig.columns * TILE_SIZE / 2.0f;
    float top  = mOrigin.y - mConfig.rows * TILE_SIZE / 2.0f;

    return { left + col * TILE_SIZE + TILE_SIZE / 2.0f,
             top  + row * TILE_SIZE + TILE_SIZE / 2.0f };
}

bool MineLevel::worldToTile(Vector2 world, int *col, int *row) const
{
    float left = mOrigin.x - mConfig.columns * TILE_SIZE / 2.0f;
    float top  = mOrigin.y - mConfig.rows * TILE_SIZE / 2.0f;

    *col = static_cast<int>(floorf((world.x - left) / TILE_SIZE));
    *row = static_cast<int>(floorf((world.y - top) / TILE_SIZE));

    return inBounds(*col, *row);
}

/*
    ----------- FIELD GENERATION -----------
*/
bool MineLevel::allSafeTilesConnected() const
{
    // every safe tile has to be reachable on foot, since you need to clear them all
    std::vector<bool> seen(mConfig.columns * mConfig.rows, false);
    std::vector<int>  queue = { index(mStartCol, mStartRow) };
    seen[queue[0]] = true;

    for (size_t i = 0; i < queue.size(); i++)
    {
        int col = queue[i] % mConfig.columns;
        int row = queue[i] / mConfig.columns;

        for (int d = 0; d < 4; d++)
        {
            int nc = col + DIR_COL[d], nr = row + DIR_ROW[d];
            if (!inBounds(nc, nr)) continue;

            int n = index(nc, nr);
            if (seen[n] || mIsMine[n]) continue;

            seen[n] = true;
            queue.push_back(n);
        }
    }

    return static_cast<int>(queue.size()) == mConfig.columns * mConfig.rows - mConfig.mineCount;
}

void MineLevel::generateField()
{
    int total = mConfig.columns * mConfig.rows;

    do
    {
        mIsMine.assign(total, false);

        int placed = 0;
        while (placed < mConfig.mineCount)
        {
            int col = rand() % mConfig.columns;
            int row = rand() % mConfig.rows;

            if (abs(col - mStartCol) <= SAFE_RADIUS && abs(row - mStartRow) <= SAFE_RADIUS) continue;
            if (col == mExitCol && row == mExitRow) continue;
            if (mIsMine[index(col, row)]) continue;

            mIsMine[index(col, row)] = true;
            placed++;
        }
    } while (!allSafeTilesConnected());

    // count mines around each tile
    mAdjacentMines.assign(total, 0);
    for (int row = 0; row < mConfig.rows; row++)
        for (int col = 0; col < mConfig.columns; col++)
            for (int dr = -1; dr <= 1; dr++)
                for (int dc = -1; dc <= 1; dc++)
                    if ((dr || dc) && inBounds(col + dc, row + dr) &&
                        mIsMine[index(col + dc, row + dr)])
                        mAdjacentMines[index(col, row)]++;
}

int MineLevel::revealFrom(int col, int row)
{
    int opened = 0;
    std::vector<int> stack = { index(col, row) };

    while (!stack.empty())
    {
        int i = stack.back();
        stack.pop_back();

        if (mIsRevealed[i] || mIsFlagged[i] || mIsMine[i]) continue;

        mIsRevealed[i] = true;
        opened++;

        if (mAdjacentMines[i] != 0) continue;

        int c = i % mConfig.columns, r = i / mConfig.columns;
        for (int dr = -1; dr <= 1; dr++)
            for (int dc = -1; dc <= 1; dc++)
                if ((dr || dc) && inBounds(c + dc, r + dr))
                    stack.push_back(index(c + dc, r + dr));
    }

    refreshTiles();
    return opened;
}

int MineLevel::safeTilesLeft() const
{
    int left = 0;
    for (int i = 0; i < mConfig.columns * mConfig.rows; i++)
        if (!mIsMine[i] && !mIsRevealed[i] && i != index(mExitCol, mExitRow)) left++;

    return left;
}

void MineLevel::refreshTiles()
{
    for (int row = 0; row < mConfig.rows; row++)
    {
        for (int col = 0; col < mConfig.columns; col++)
        {
            int i = index(col, row);
            unsigned int tile;

            if (col == mExitCol && row == mExitRow)  tile = mStairsOpen ? T_EXIT : T_EXIT_LOCKED;
            else if (mShowAllMines && mIsMine[i])
                tile = (col == mPlayerCol && row == mPlayerRow) ? T_BOOM : T_MINE;
            else if (mShowAllMines && mIsFlagged[i]) tile = T_WRONG_FLAG;
            else if (mIsRevealed[i])
                tile = mAdjacentMines[i] == 0 ? T_EMPTY : T_NUM1 + mAdjacentMines[i] - 1;
            else if (mIsFlagged[i])                  tile = T_FLAG;
            else tile = ((col * 7 + row * 13) % 5 == 0) ? T_HIDDEN_ALT : T_HIDDEN;

            mLevelData[i] = tile;
        }
    }

    mGameState.minesLeft = mConfig.mineCount - mFlagsPlaced;
    mGameState.tilesLeft = safeTilesLeft();

    if (!mStairsOpen && mGameState.tilesLeft == 0 && !mShowAllMines)
    {
        mStairsOpen = true;
        mLevelData[index(mExitCol, mExitRow)] = T_EXIT;
        PlaySound(mUnlockSound);
        showMessage("Field cleared! The stairs are open - head to the top-right corner.");
    }
}

void MineLevel::showMessage(const char *message)
{
    mMessage      = message;
    mMessageTimer = MESSAGE_TIME;
}

/*
    ----------- HELPERS -----------
*/
void MineLevel::addBird(int row, int fromCol, int toCol, int speed)
{
    std::map<Direction, std::vector<int>> atlas = {
        { LEFT,  { 0, 1 } }, { RIGHT, { 2, 3 } },
        { UP,    { 0, 1 } }, { DOWN,  { 2, 3 } },
    };

    Entity *bird = new Entity(tileCentre(fromCol, row), { 44.0f, 44.0f },
        "assets/bird.png", ATLAS, { 2, 2 }, atlas, NPC);

    bird->setAIType(WANDERER);
    bird->setSpeed(speed);
    bird->setPatrol(tileCentre(fromCol, row).x, tileCentre(toCol, row).x);
    bird->setColliderDimensions({ 30.0f, 30.0f });
    bird->setAlwaysAnimate(true);
    bird->setFrameSpeed(5);
    bird->moveRight();

    mGameState.props.push_back(bird);
}

void MineLevel::addMole(int col, int row, float rangeInTiles, int speed)
{
    std::map<Direction, std::vector<int>> atlas = {
        { LEFT,  { 0, 1 } }, { RIGHT, { 2, 3 } },
        { UP,    { 0, 1 } }, { DOWN,  { 2, 3 } },
    };

    Entity *mole = new Entity(tileCentre(col, row), { 44.0f, 44.0f },
        "assets/mole.png", ATLAS, { 2, 2 }, atlas, NPC);

    mole->setAIType(FOLLOWER);
    mole->setAIState(IDLE);
    mole->setSpeed(speed);
    mole->setDetectionRange(rangeInTiles * TILE_SIZE);
    mole->setColliderDimensions({ 30.0f, 30.0f });
    mole->setAlwaysAnimate(true);
    mole->setFrameSpeed(4);

    mGameState.props.push_back(mole);
}

void MineLevel::addFairy(float col, float row, float radiusInTiles, float speed, float startAngle)
{
    std::map<Direction, std::vector<int>> atlas = {
        { LEFT, { 0, 1, 2, 3 } }, { RIGHT, { 0, 1, 2, 3 } },
        { UP,   { 0, 1, 2, 3 } }, { DOWN,  { 0, 1, 2, 3 } },
    };

    float left = mOrigin.x - mConfig.columns * TILE_SIZE / 2.0f;
    float top  = mOrigin.y - mConfig.rows * TILE_SIZE / 2.0f;
    Vector2 anchor = { left + col * TILE_SIZE, top + row * TILE_SIZE };

    Entity *fairy = new Entity(anchor, { 42.0f, 42.0f },
        "assets/fairy.png", ATLAS, { 1, 4 }, atlas, NPC);

    fairy->setAIType(ORBITER);
    fairy->setOrbit(anchor, radiusInTiles * TILE_SIZE, speed, startAngle);
    fairy->setColliderDimensions({ 26.0f, 26.0f });
    fairy->setAlwaysAnimate(true);
    fairy->setFrameSpeed(8);

    mGameState.props.push_back(fairy);
}

void MineLevel::useHelper(Entity *helper)
{
    helper->deactivate();

    switch (helper->getAIType())
    {
    case WANDERER:
    {
        // the bird flags the closest mine you haven't flagged yet
        int best = -1, bestDistance = 0;
        for (int i = 0; i < mConfig.columns * mConfig.rows; i++)
        {
            if (!mIsMine[i] || mIsFlagged[i]) continue;

            int distance = abs(i % mConfig.columns - mPlayerCol) + abs(i / mConfig.columns - mPlayerRow);
            if (best == -1 || distance < bestDistance) { best = i; bestDistance = distance; }
        }

        if (best != -1)
        {
            mIsFlagged[best] = true;
            mFlagsPlaced++;
            refreshTiles();
        }
        PlaySound(mHelperFlagSound);
        showMessage("The bird flagged the closest mine for you!");
        break;
    }

    case FOLLOWER:
    {
        // the mole digs up every safe tile in a 5x5 patch around you
        for (int dr = -2; dr <= 2; dr++)
            for (int dc = -2; dc <= 2; dc++)
                if (inBounds(mPlayerCol + dc, mPlayerRow + dr))
                    revealFrom(mPlayerCol + dc, mPlayerRow + dr);

        PlaySound(mHelperClearSound);
        showMessage("The mole dug up the safe tiles around you!");
        break;
    }

    case ORBITER:
        mGameState.gotExtraLife = true;
        PlaySound(mExtraLifeSound);
        showMessage("Extra life!");
        break;

    default:
        break;
    }
}

/*
    ----------- SCENE LIFECYCLE -----------
*/
void MineLevel::initialise()
{
    mGameState.nextSceneID  = NO_SCENE;
    mGameState.playerHit    = false;
    mGameState.gotExtraLife = false;
    mGameState.levelName    = mConfig.name;
    mGameState.tip          = mConfig.tip;
    mGameState.jumpsLeft    = mConfig.jumps;
    mGameState.hitFlash     = 0.0f;
    mGameState.shake        = 0.0f;

    mPlayState       = STANDING;
    mStateTimer      = 0.0f;
    mShowAllMines    = false;
    mStairsOpen      = false;
    mFlagsPlaced     = 0;
    mQueuedDirection = -1;
    mMouseWasDown    = true;
    mMessage         = "";
    mMessageTimer    = 0.0f;

    mGameState.bgm = LoadMusicStream(mConfig.musicPath);
    SetMusicVolume(mGameState.bgm, 0.45f);
    PlayMusicStream(mGameState.bgm);

    mStepSound        = LoadSound("assets/step.wav");
    mRevealSound      = LoadSound("assets/reveal.mp3");
    mFlagSound        = LoadSound("assets/flag.wav");
    mUnflagSound      = LoadSound("assets/unflag.wav");
    mJumpSound        = LoadSound("assets/jump.wav");
    mExplosionSound   = LoadSound("assets/explosion.mp3");
    mBlockedSound     = LoadSound("assets/blocked.mp3");
    mUnlockSound      = LoadSound("assets/unlock.wav");
    mClearSound       = LoadSound("assets/level_clear.mp3");
    mHelperFlagSound  = LoadSound("assets/helper_flag.mp3");
    mHelperClearSound = LoadSound("assets/helper_clear.mp3");
    mExtraLifeSound   = LoadSound("assets/extra_life.mp3");

    int total = mConfig.columns * mConfig.rows;
    mStartCol = 0;                   mStartRow = mConfig.rows - 1;
    mExitCol  = mConfig.columns - 1; mExitRow  = 0;

    mLevelData.assign(total, T_HIDDEN);
    mIsRevealed.assign(total, false);
    mIsFlagged.assign(total, false);

    generateField();

    mPlayerCol = mTargetCol = mStartCol;
    mPlayerRow = mTargetRow = mStartRow;

    mGameState.map = new Map(
        mConfig.columns, mConfig.rows,
        mLevelData.data(),
        "assets/tiles.png",
        TILE_SIZE,
        8, 3,
        mOrigin
    );

    revealFrom(mStartCol, mStartRow);

    std::map<Direction, std::vector<int>> explorerAtlas = {
        { LEFT,  {  0,  1,  2,  3 } },
        { UP,    {  4,  5,  6,  7 } },
        { RIGHT, {  8,  9, 10, 11 } },
        { DOWN,  { 12, 13, 14, 15 } },
    };

    mGameState.player = new Entity(
        tileCentre(mStartCol, mStartRow),
        { PLAYER_SIZE, PLAYER_SIZE },
        "assets/explorer.png",
        ATLAS,
        { 4, 4 },
        explorerAtlas,
        PLAYER
    );
    mGameState.player->setColliderDimensions({ 26.0f, 32.0f });
    mGameState.player->setDirection(UP);
    mGameState.player->setFrameSpeed(10);

    mGameState.props.clear();
    spawnHelpers();
}

/*
    ----------- INPUT -----------
*/
void MineLevel::processInput(Vector2 worldMouse)
{
    if (!worldToTile(worldMouse, &mHoverCol, &mHoverRow))
        mHoverCol = mHoverRow = -1;

    bool mouseDown = IsMouseButtonDown(MOUSE_BUTTON_LEFT) || IsMouseButtonDown(MOUSE_BUTTON_RIGHT);
    bool clicked   = mouseDown && !mMouseWasDown;
    mMouseWasDown  = mouseDown;

    if (mPlayState == DYING || mPlayState == CLEARED) return;

    // flags
    if (clicked && mHoverCol != -1) toggleFlag(mHoverCol, mHoverRow);

    if (IsKeyPressed(KEY_F))
    {
        int d = mGameState.player->getDirection();
        toggleFlag(mPlayerCol + DIR_COL[d], mPlayerRow + DIR_ROW[d]);
    }

    // movement
    int direction = -1;
    if      (IsKeyPressed(KEY_A) || IsKeyPressed(KEY_LEFT))  direction = LEFT;
    else if (IsKeyPressed(KEY_D) || IsKeyPressed(KEY_RIGHT)) direction = RIGHT;
    else if (IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP))    direction = UP;
    else if (IsKeyPressed(KEY_S) || IsKeyPressed(KEY_DOWN))  direction = DOWN;

    if (direction != -1)
    {
        if (mPlayState == STANDING) tryMove(direction);
        else mQueuedDirection = direction;
    }

    if (IsKeyPressed(KEY_SPACE) && mPlayState == STANDING) tryJump();
}

void MineLevel::tryMove(int direction)
{
    mGameState.player->setDirection(static_cast<Direction>(direction));

    int col = mPlayerCol + DIR_COL[direction];
    int row = mPlayerRow + DIR_ROW[direction];

    if (!inBounds(col, row) || mIsFlagged[index(col, row)])
    {
        PlaySound(mBlockedSound);
        return;
    }

    mTargetCol = col;
    mTargetRow = row;
    mPlayState = WALKING_TO_TILE;
}

void MineLevel::tryJump()
{
    int direction = mGameState.player->getDirection();
    int col = mPlayerCol + DIR_COL[direction] * 2;
    int row = mPlayerRow + DIR_ROW[direction] * 2;

    if (mGameState.jumpsLeft <= 0 || !inBounds(col, row) || mIsFlagged[index(col, row)])
    {
        PlaySound(mBlockedSound);
        return;
    }

    mGameState.jumpsLeft--;
    mTargetCol = col;
    mTargetRow = row;
    mJumpStart = mGameState.player->getPosition();
    mPlayState = JUMPING_TO_TILE;
    PlaySound(mJumpSound);
}

void MineLevel::toggleFlag(int col, int row)
{
    if (!inBounds(col, row)) return;

    int i = index(col, row);
    if (mIsRevealed[i] || (col == mExitCol && row == mExitRow)) return;
    if (col == mTargetCol && row == mTargetRow && mPlayState != STANDING) return;

    mIsFlagged[i] = !mIsFlagged[i];
    mFlagsPlaced += mIsFlagged[i] ? 1 : -1;
    PlaySound(mIsFlagged[i] ? mFlagSound : mUnflagSound);

    refreshTiles();
}

/*
    ----------- LANDING ON A TILE -----------
*/
void MineLevel::arriveOnTile()
{
    mPlayerCol = mTargetCol;
    mPlayerRow = mTargetRow;
    mGameState.player->setPosition(tileCentre(mPlayerCol, mPlayerRow));
    mGameState.player->setScale({ PLAYER_SIZE, PLAYER_SIZE });
    mPlayState = STANDING;

    PlaySound(mStepSound);

    if (mIsMine[index(mPlayerCol, mPlayerRow)])
    {
        loseLife();
        return;
    }

    if (revealFrom(mPlayerCol, mPlayerRow) > 0) PlaySound(mRevealSound);

    if (mPlayerCol == mExitCol && mPlayerRow == mExitRow)
    {
        if (mStairsOpen)
        {
            mPlayState  = CLEARED;
            mStateTimer = 2.0f;
            PlaySound(mClearSound);
            return;
        }

        showMessage("The stairs are locked! Uncover every safe tile first.");
    }

    if (mQueuedDirection != -1)
    {
        int queued = mQueuedDirection;
        mQueuedDirection = -1;
        tryMove(queued);
    }
}

void MineLevel::loseLife()
{
    mPlayState       = DYING;
    mStateTimer      = 1.6f;
    mQueuedDirection = -1;
    mShowAllMines    = true;

    mGameState.hitFlash = 1.0f;
    mGameState.shake    = 1.0f;

    refreshTiles();
    PlaySound(mExplosionSound);
}

/*
    ----------- UPDATE -----------
*/
void MineLevel::update(float deltaTime)
{
    UpdateMusicStream(mGameState.bgm);

    mGameState.hitFlash = fmaxf(0.0f, mGameState.hitFlash - deltaTime * 1.2f);
    mGameState.shake    = fmaxf(0.0f, mGameState.shake - deltaTime * 1.5f);

    mMessageTimer   = fmaxf(0.0f, mMessageTimer - deltaTime);
    mGameState.tip  = mMessageTimer > 0.0f ? mMessage : mConfig.tip;

    Entity *player = mGameState.player;

    if (mPlayState == WALKING_TO_TILE || mPlayState == JUMPING_TO_TILE)
    {
        bool    jumping = mPlayState == JUMPING_TO_TILE;
        Vector2 target  = tileCentre(mTargetCol, mTargetRow);
        Vector2 toGo    = Vector2Subtract(target, player->getPosition());
        float   speed   = jumping ? JUMP_SPEED : WALK_SPEED;

        player->setSpeed(speed);
        player->resetMovement();

        if (GetLength(toGo) <= speed * deltaTime)
        {
            arriveOnTile();
        }
        else
        {
            Direction facing = player->getDirection();
            if      (toGo.x < -0.5f) player->moveLeft();
            else if (toGo.x >  0.5f) player->moveRight();
            if      (toGo.y < -0.5f) player->moveUp();
            else if (toGo.y >  0.5f) player->moveDown();
            player->setDirection(facing);

            // the explorer grows as they rise and shrinks as they land
            if (jumping)
            {
                float total    = Vector2Distance(mJumpStart, target);
                float progress = 1.0f - GetLength(toGo) / total;
                float lift     = sinf(progress * PI);
                player->setScale({ PLAYER_SIZE * (1.0f + 0.45f * lift),
                                   PLAYER_SIZE * (1.0f + 0.45f * lift) });
            }
        }
    }
    else player->resetMovement();

    player->update(deltaTime, nullptr, nullptr, nullptr, 0);

    for (Entity *helper : mGameState.props)
    {
        if (!helper->isActive()) continue;

        helper->update(deltaTime, player, nullptr, nullptr, 0);

        if (mPlayState != DYING && mPlayState != CLEARED && player->isColliding(helper))
            useHelper(helper);
    }

    if (mPlayState == DYING || mPlayState == CLEARED)
    {
        mStateTimer -= deltaTime;

        if (mStateTimer <= 0.0f)
        {
            if (mPlayState == DYING) mGameState.playerHit   = true;
            else                     mGameState.nextSceneID = mConfig.nextScene;
        }
    }
}

void MineLevel::render()
{
    ClearBackground(ColorFromHex(mBGColourHexCode));

    float left = mOrigin.x - mConfig.columns * TILE_SIZE / 2.0f;
    float top  = mOrigin.y - mConfig.rows * TILE_SIZE / 2.0f;
    DrawRectangle(left - 8, top - 8, mConfig.columns * TILE_SIZE + 16,
                  mConfig.rows * TILE_SIZE + 16, ColorFromHex("#2b1d14"));

    mGameState.map->render();

    if (mHoverCol != -1 && !mIsRevealed[index(mHoverCol, mHoverRow)])
    {
        Vector2 c = tileCentre(mHoverCol, mHoverRow);
        DrawRectangleLines(c.x - TILE_SIZE / 2, c.y - TILE_SIZE / 2, TILE_SIZE, TILE_SIZE, WHITE);
    }

    for (Entity *helper : mGameState.props) helper->render();

    if (!(mPlayState == DYING && mShowAllMines)) mGameState.player->render();
}

void MineLevel::shutdown()
{
    delete mGameState.player;
    mGameState.player = nullptr;

    for (Entity *helper : mGameState.props) delete helper;
    mGameState.props.clear();

    delete mGameState.map;
    mGameState.map = nullptr;

    if (mGameState.bgm.stream.buffer != nullptr)
    {
        UnloadMusicStream(mGameState.bgm);
        mGameState.bgm = {};

        UnloadSound(mStepSound);        UnloadSound(mRevealSound);      UnloadSound(mFlagSound);
        UnloadSound(mUnflagSound);      UnloadSound(mJumpSound);        UnloadSound(mExplosionSound);
        UnloadSound(mBlockedSound);     UnloadSound(mUnlockSound);      UnloadSound(mClearSound);
        UnloadSound(mHelperFlagSound);  UnloadSound(mHelperClearSound); UnloadSound(mExtraLifeSound);
    }
}
