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

void MineLevel::countAdjacentMines()
{
    mAdjacentMines.assign(mConfig.columns * mConfig.rows, 0);

    for (int row = 0; row < mConfig.rows; row++)
        for (int col = 0; col < mConfig.columns; col++)
            for (int dr = -1; dr <= 1; dr++)
                for (int dc = -1; dc <= 1; dc++)
                    if ((dr || dc) && inBounds(col + dc, row + dr) &&
                        mIsMine[index(col + dc, row + dr)])
                        mAdjacentMines[index(col, row)]++;
}

/**
 * Plays the field the way a careful player would, using only the numbers.
 * Returns true if every safe tile can be found without ever guessing.
 */
bool MineLevel::solvableWithoutGuessing() const
{
    int total = mConfig.columns * mConfig.rows;
    int exit  = index(mExitCol, mExitRow);

    std::vector<bool> open(total, false);
    std::vector<bool> mine(total, false);

    // opens a tile, plus its neighbours if it touches no mines
    auto reveal = [&](int start)
    {
        std::vector<int> stack = { start };
        while (!stack.empty())
        {
            int i = stack.back();
            stack.pop_back();
            if (open[i]) continue;

            open[i] = true;
            if (mAdjacentMines[i] != 0 || i == exit) continue;

            int c = i % mConfig.columns, r = i / mConfig.columns;
            for (int dr = -1; dr <= 1; dr++)
                for (int dc = -1; dc <= 1; dc++)
                    if ((dr || dc) && inBounds(c + dc, r + dr))
                        stack.push_back(index(c + dc, r + dr));
        }
    };

    reveal(index(mStartCol, mStartRow));
    open[exit] = true; // the stairs are always visible and always safe

    bool progress = true;
    while (progress)
    {
        progress = false;

        // for every open number: which neighbours are still unknown, and how many mines are left
        std::vector<std::vector<int>> unknown(total);
        std::vector<int>              minesLeft(total, -1);

        for (int i = 0; i < total; i++)
        {
            if (!open[i] || i == exit) continue;

            int c = i % mConfig.columns, r = i / mConfig.columns;
            int flagged = 0;

            for (int dr = -1; dr <= 1; dr++)
                for (int dc = -1; dc <= 1; dc++)
                {
                    if (!(dr || dc) || !inBounds(c + dc, r + dr)) continue;

                    int n = index(c + dc, r + dr);
                    if (mine[n]) flagged++;
                    else if (!open[n]) unknown[i].push_back(n);
                }

            if (!unknown[i].empty()) minesLeft[i] = mAdjacentMines[i] - flagged;
        }

        for (int i = 0; i < total && !progress; i++)
        {
            if (minesLeft[i] < 0) continue;

            // rule 1: all mines already found, so the rest are safe
            if (minesLeft[i] == 0)
            {
                for (int n : unknown[i]) reveal(n);
                progress = true;
            }
            // rule 2: exactly as many unknown tiles as mines left, so they're all mines
            else if (minesLeft[i] == static_cast<int>(unknown[i].size()))
            {
                for (int n : unknown[i]) mine[n] = true;
                progress = true;
            }
        }

        // rule 3: compare two nearby numbers whose unknown tiles overlap
        for (int i = 0; i < total && !progress; i++)
        {
            if (minesLeft[i] < 0) continue;

            int ci = i % mConfig.columns, ri = i / mConfig.columns;
            for (int dr = -2; dr <= 2 && !progress; dr++)
                for (int dc = -2; dc <= 2 && !progress; dc++)
                {
                    if (!(dr || dc) || !inBounds(ci + dc, ri + dr)) continue;

                    int j = index(ci + dc, ri + dr);
                    if (minesLeft[j] < 0) continue;

                    // is every unknown tile of i also an unknown tile of j?
                    bool subset = true;
                    for (int n : unknown[i])
                        if (std::find(unknown[j].begin(), unknown[j].end(), n) == unknown[j].end())
                            subset = false;
                    if (!subset) continue;

                    std::vector<int> extra;
                    for (int n : unknown[j])
                        if (std::find(unknown[i].begin(), unknown[i].end(), n) == unknown[i].end())
                            extra.push_back(n);
                    if (extra.empty()) continue;

                    int extraMines = minesLeft[j] - minesLeft[i];

                    if (extraMines == 0)
                    {
                        for (int n : extra) reveal(n);
                        progress = true;
                    }
                    else if (extraMines == static_cast<int>(extra.size()))
                    {
                        for (int n : extra) mine[n] = true;
                        progress = true;
                    }
                }
        }

        // rule 4: use the total mine count once everything else is stuck
        if (!progress)
        {
            int unknownTiles = 0, minesFound = 0;
            for (int i = 0; i < total; i++)
            {
                if (mine[i]) minesFound++;
                else if (!open[i]) unknownTiles++;
            }

            int minesRemaining = mConfig.mineCount - minesFound;
            if (unknownTiles > 0 && (minesRemaining == 0 || minesRemaining == unknownTiles))
            {
                for (int i = 0; i < total; i++)
                {
                    if (mine[i] || open[i]) continue;
                    if (minesRemaining == 0) reveal(i);
                    else mine[i] = true;
                }
                progress = true;
            }
        }
    }

    for (int i = 0; i < total; i++)
        if (!mIsMine[i] && !open[i]) return false;

    return true;
}

void MineLevel::generateField()
{
    int total = mConfig.columns * mConfig.rows;

    // keep making fields until one can be cleared without guessing
    while (true)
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

        if (!allSafeTilesConnected()) continue;

        countAdjacentMines();
        if (solvableWithoutGuessing()) break;
    }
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
    mGameState.hitFlash     = 0.0f;
    mGameState.shake        = 0.0f;

    mPlayState       = PLAYING;
    mStateTimer      = 0.0f;
    mShowAllMines    = false;
    mStairsOpen      = false;
    mFlagsPlaced     = 0;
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

    mPlayerCol = mStartCol;
    mPlayerRow = mStartRow;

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

    if (mPlayState != PLAYING) return;

    if (clicked && mHoverCol != -1) toggleFlag(mHoverCol, mHoverRow);
}

bool MineLevel::isBlocked(Vector2 position) const
{
    // keep the explorer's feet inside the field
    float half = FOOT_SIZE / 2.0f;
    Vector2 corners[4] = {
        { position.x - half, position.y - half }, { position.x + half, position.y - half },
        { position.x - half, position.y + half }, { position.x + half, position.y + half }
    };

    for (Vector2 corner : corners)
    {
        int col, row;
        if (!worldToTile(corner, &col, &row)) return true;
    }
    return false;
}

bool MineLevel::onMineHitbox(int col, int row) const
{
    // a mine only goes off when the explorer's centre is inside the middle of its tile
    Vector2 position = mGameState.player->getPosition();
    Vector2 centre   = tileCentre(col, row);
    float   reach    = MINE_HITBOX_SIZE / 2.0f;

    return fabs(position.x - centre.x) < reach && fabs(position.y - centre.y) < reach;
}

void MineLevel::toggleFlag(int col, int row)
{
    if (!inBounds(col, row)) return;

    int i = index(col, row);
    if (mIsRevealed[i] || (col == mExitCol && row == mExitRow)) return;
    if (col == mPlayerCol && row == mPlayerRow) return;

    mIsFlagged[i] = !mIsFlagged[i];
    mFlagsPlaced += mIsFlagged[i] ? 1 : -1;
    PlaySound(mIsFlagged[i] ? mFlagSound : mUnflagSound);

    refreshTiles();
}

/*
    ----------- STEPPING ON A TILE -----------
*/
void MineLevel::enterTile(int col, int row)
{
    mPlayerCol = col;
    mPlayerRow = row;

    // flagged tiles are safe to walk on, and mines are handled by their hitbox
    if (mIsFlagged[index(col, row)] || mIsMine[index(col, row)]) return;

    if (revealFrom(col, row) > 0) PlaySound(mRevealSound);

    if (col == mExitCol && row == mExitRow)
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
}

void MineLevel::loseLife()
{
    mPlayState    = DYING;
    mStateTimer   = 1.6f;
    mShowAllMines = true;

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

    mMessageTimer  = fmaxf(0.0f, mMessageTimer - deltaTime);
    mGameState.tip = mMessageTimer > 0.0f ? mMessage : mConfig.tip;

    Entity *player = mGameState.player;

    if (mPlayState != PLAYING) player->resetMovement();

    player->setSpeed(WALK_SPEED);

    // move, then undo each axis that would walk off the field
    Vector2 before = player->getPosition();
    player->update(deltaTime, nullptr, nullptr, nullptr, 0);
    Vector2 after = player->getPosition();

    Vector2 position = { after.x, before.y };
    if (isBlocked(position)) position.x = before.x;
    position.y = after.y;
    if (isBlocked(position)) position.y = before.y;
    player->setPosition(position);

    // the tile under the explorer's centre is the one they are standing on
    int col, row;
    if (mPlayState == PLAYING && worldToTile(position, &col, &row) &&
        (col != mPlayerCol || row != mPlayerRow))
    {
        PlaySound(mStepSound);
        enterTile(col, row);
    }

    int i = index(mPlayerCol, mPlayerRow);
    if (mPlayState == PLAYING && mIsMine[i] && !mIsFlagged[i] && onMineHitbox(mPlayerCol, mPlayerRow))
        loseLife();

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
        UnloadSound(mUnflagSound);      UnloadSound(mExplosionSound);
        UnloadSound(mBlockedSound);     UnloadSound(mUnlockSound);      UnloadSound(mClearSound);
        UnloadSound(mHelperFlagSound);  UnloadSound(mHelperClearSound); UnloadSound(mExtraLifeSound);
    }
}
