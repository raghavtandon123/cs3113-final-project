#include "Entity.h"

Entity::Entity() :
    mPosition{ 0.0f, 0.0f }, mMovement{ 0.0f, 0.0f },
    mVelocity{ 0.0f, 0.0f }, mAcceleration{ 0.0f, 0.0f },
    mScale{ DEFAULT_SIZE, DEFAULT_SIZE },
    mColliderDimensions{ DEFAULT_SIZE, DEFAULT_SIZE },
    mTexture{}, mTextureType{ SINGLE }, mSpriteSheetDimensions{},
    mAnimationAtlas{}, mAnimationIndices{}, mDirection{ RIGHT },
    mFrameSpeed{ 0 }, mSpeed{ DEFAULT_SPEED }, mAngle{ 0.0f },
    mEntityType{ NONE }, mAIType{ WANDERER }, mAIState{ IDLE } {}

Entity::Entity(
    Vector2     position,
    Vector2     scale,
    const char *textureFilepath,
    EntityType  entityType
) :
    mPosition{ position }, mMovement{ 0.0f, 0.0f },
    mVelocity{ 0.0f, 0.0f }, mAcceleration{ 0.0f, 0.0f },
    mScale{ scale }, mColliderDimensions{ scale },
    mTexture{ LoadTexture(textureFilepath) }, mTextureType{ SINGLE },
    mSpriteSheetDimensions{}, mAnimationAtlas{}, mAnimationIndices{},
    mDirection{ RIGHT }, mFrameSpeed{ 0 }, mSpeed{ DEFAULT_SPEED },
    mAngle{ 0.0f }, mEntityType{ entityType }, mAIType{ WANDERER },
    mAIState{ IDLE } {}

Entity::Entity(
    Vector2                               position,
    Vector2                               scale,
    const char                           *textureFilepath,
    TextureType                           textureType,
    Vector2                               spriteSheetDimensions,
    std::map<Direction, std::vector<int>> animationAtlas,
    EntityType                            entityType
) :
    mPosition{ position }, mMovement{ 0.0f, 0.0f },
    mVelocity{ 0.0f, 0.0f }, mAcceleration{ 0.0f, 0.0f },
    mScale{ scale }, mColliderDimensions{ scale },
    mTexture{ LoadTexture(textureFilepath) }, mTextureType{ textureType },
    mSpriteSheetDimensions{ spriteSheetDimensions },
    mAnimationAtlas{ animationAtlas },
    mAnimationIndices{ animationAtlas.at(RIGHT) }, mDirection{ RIGHT },
    mFrameSpeed{ DEFAULT_FRAME_SPEED }, mSpeed{ DEFAULT_SPEED },
    mAngle{ 0.0f }, mEntityType{ entityType }, mAIType{ WANDERER },
    mAIState{ IDLE } {}

Entity::~Entity() { UnloadTexture(mTexture); }

void Entity::checkCollisionY(Entity *collidableEntities, int collisionCheckCount)
{
    for (int i = 0; i < collisionCheckCount; i++)
    {
        Entity *collidableEntity = &collidableEntities[i];

        if (isColliding(collidableEntity))
        {
            float yDistance = fabs(mPosition.y - collidableEntity->mPosition.y);
            float yOverlap  = fabs(yDistance - (mColliderDimensions.y / 2.0f) -
                                   (collidableEntity->mColliderDimensions.y / 2.0f));

            if (mVelocity.y > 0)      { mPosition.y -= yOverlap; mVelocity.y = 0; mIsCollidingBottom = true; }
            else if (mVelocity.y < 0) { mPosition.y += yOverlap; mVelocity.y = 0; mIsCollidingTop    = true; }
        }
    }
}

void Entity::checkCollisionX(Entity *collidableEntities, int collisionCheckCount)
{
    for (int i = 0; i < collisionCheckCount; i++)
    {
        Entity *collidableEntity = &collidableEntities[i];

        if (isColliding(collidableEntity))
        {
            float xDistance = fabs(mPosition.x - collidableEntity->mPosition.x);
            float xOverlap  = fabs(xDistance - (mColliderDimensions.x / 2.0f) -
                                   (collidableEntity->mColliderDimensions.x / 2.0f));

            if (mVelocity.x > 0)      { mPosition.x -= xOverlap; mVelocity.x = 0; mIsCollidingRight = true; }
            else if (mVelocity.x < 0) { mPosition.x += xOverlap; mVelocity.x = 0; mIsCollidingLeft  = true; }
        }
    }
}

void Entity::checkCollisionY(Map *map)
{
    if (map == nullptr) return;

    Vector2 top    = { mPosition.x, mPosition.y - (mColliderDimensions.y / 2.0f) };
    Vector2 bottom = { mPosition.x, mPosition.y + (mColliderDimensions.y / 2.0f) };

    float xOverlap = 0.0f, yOverlap = 0.0f;

    if (map->isSolidTileAt(top, &xOverlap, &yOverlap) && mVelocity.y < 0.0f)
    {
        mPosition.y += yOverlap; mVelocity.y = 0.0f; mIsCollidingTop = true;
    }
    if (map->isSolidTileAt(bottom, &xOverlap, &yOverlap) && mVelocity.y > 0.0f)
    {
        mPosition.y -= yOverlap; mVelocity.y = 0.0f; mIsCollidingBottom = true;
    }
}

void Entity::checkCollisionX(Map *map)
{
    if (map == nullptr) return;

    Vector2 left  = { mPosition.x - (mColliderDimensions.x / 2.0f), mPosition.y };
    Vector2 right = { mPosition.x + (mColliderDimensions.x / 2.0f), mPosition.y };

    float xOverlap = 0.0f, yOverlap = 0.0f;

    if (map->isSolidTileAt(right, &xOverlap, &yOverlap) && mVelocity.x > 0.0f)
    {
        mPosition.x -= xOverlap * 1.01f; mVelocity.x = 0.0f; mIsCollidingRight = true;
    }
    if (map->isSolidTileAt(left, &xOverlap, &yOverlap) && mVelocity.x < 0.0f)
    {
        mPosition.x += xOverlap * 1.01f; mVelocity.x = 0.0f; mIsCollidingLeft = true;
    }
}

bool Entity::isColliding(Entity *other) const
{
    if (!other->isActive() || other == this) return false;

    float xDistance = fabs(mPosition.x - other->getPosition().x) -
        ((mColliderDimensions.x + other->getColliderDimensions().x) / 2.0f);
    float yDistance = fabs(mPosition.y - other->getPosition().y) -
        ((mColliderDimensions.y + other->getColliderDimensions().y) / 2.0f);

    return xDistance < 0.0f && yDistance < 0.0f;
}

void Entity::animate(float deltaTime)
{
    mAnimationIndices = mAnimationAtlas.at(mDirection);

    mAnimationTime += deltaTime;
    float secondsPerFrame = 1.0f / mFrameSpeed;

    if (mAnimationTime >= secondsPerFrame)
    {
        mAnimationTime = 0.0f;

        mCurrentFrameIndex++;
        mCurrentFrameIndex %= mAnimationIndices.size();
    }
}

void Entity::displayCollider()
{
    DrawRectangleLines(
        mPosition.x - mColliderDimensions.x / 2.0f,
        mPosition.y - mColliderDimensions.y / 2.0f,
        mColliderDimensions.x,
        mColliderDimensions.y,
        GREEN
    );
}

/*
    ----------- AI -----------
*/

void Entity::AIWander()
{
    if (mDirection == LEFT && mPosition.x <= mPatrolMinX) moveRight();
    else if (mDirection == RIGHT && mPosition.x >= mPatrolMaxX) moveLeft();
    else if (mDirection == LEFT) moveLeft();
    else moveRight();
}

void Entity::AIFollow(Entity *target)
{
    switch (mAIState)
    {
    case IDLE:
        if (Vector2Distance(mPosition, target->getPosition()) < mDetectionRange)
            mAIState = FOLLOWING;
        break;

    case FOLLOWING:
    {
        Vector2 toTarget = Vector2Subtract(target->getPosition(), mPosition);

        if (GetLength(toTarget) > mDetectionRange * 2.5f)
        {
            mAIState = IDLE;
            break;
        }

        if (fabs(toTarget.x) > 2.0f)
        {
            if (toTarget.x < 0) moveLeft();
            else moveRight();
        }
        if (fabs(toTarget.y) > 2.0f)
        {
            mMovement.y = toTarget.y < 0 ? -1.0f : 1.0f;
        }
        break;
    }

    default:
        break;
    }
}

void Entity::AIOrbit(float deltaTime)
{
    mOrbitAngle += mOrbitSpeed * deltaTime;

    mPosition = {
        mAnchor.x + cosf(mOrbitAngle) * mOrbitRadius,
        mAnchor.y + sinf(mOrbitAngle) * mOrbitRadius
    };

}

void Entity::AIActivate(Entity *target, float deltaTime)
{
    switch (mAIType)
    {
    case WANDERER: AIWander();         break;
    case FOLLOWER: AIFollow(target);   break;
    case ORBITER:  AIOrbit(deltaTime); break;
    default: break;
    }
}

/*
    ----------- UPDATE / RENDER -----------
*/
void Entity::update(
    float   deltaTime,
    Entity *player,
    Map    *map,
    Entity *collidableEntities,
    int     collisionCheckCount
)
{
    if (mEntityStatus == INACTIVE) return;

    if (mEntityType == NPC)
    {
        if (mAIType != ORBITER) resetMovement();
        AIActivate(player, deltaTime);
    }

    resetColliderFlags();

    if (GetLength(mMovement) > 1.0f) Normalise(&mMovement);

    mVelocity.x = mMovement.x * mSpeed + mAcceleration.x * deltaTime;
    mVelocity.y = mMovement.y * mSpeed + mAcceleration.y * deltaTime;

    mPosition.y += mVelocity.y * deltaTime;
    checkCollisionY(collidableEntities, collisionCheckCount);
    checkCollisionY(map);

    mPosition.x += mVelocity.x * deltaTime;
    checkCollisionX(collidableEntities, collisionCheckCount);
    checkCollisionX(map);

    if (mTextureType == ATLAS && (GetLength(mMovement) != 0 || mAlwaysAnimate))
        animate(deltaTime);
}

void Entity::render()
{
    if (mEntityStatus == INACTIVE) return;

    Rectangle textureArea;

    switch (mTextureType)
    {
    case SINGLE:
        textureArea = {
            0.0f, 0.0f,
            static_cast<float>(mTexture.width),
            static_cast<float>(mTexture.height)
        };
        break;
    case ATLAS:
        textureArea = getUVRectangle(
            &mTexture,
            mAnimationIndices[mCurrentFrameIndex],
            mSpriteSheetDimensions.x,
            mSpriteSheetDimensions.y
        );
        break;
    default:
        break;
    }

    Rectangle destinationArea = {
        mPosition.x,
        mPosition.y,
        static_cast<float>(mScale.x),
        static_cast<float>(mScale.y)
    };

    Vector2 originOffset = {
        static_cast<float>(mScale.x) / 2.0f,
        static_cast<float>(mScale.y) / 2.0f
    };

    DrawTexturePro(mTexture, textureArea, destinationArea, originOffset, mAngle, mTint);
}
