#ifndef ENTITY_H
#define ENTITY_H

#include "Map.h"

enum Direction    { LEFT, UP, RIGHT, DOWN              };
enum EntityStatus { ACTIVE, INACTIVE                   };
enum EntityType   { PLAYER, BLOCK, PLATFORM, NPC, NONE };
enum AIType       { WANDERER, FOLLOWER, ORBITER        };
enum AIState      { WALKING, IDLE, FOLLOWING           };

class Entity
{
private:
    Vector2 mPosition;
    Vector2 mMovement;
    Vector2 mVelocity;
    Vector2 mAcceleration;

    Vector2 mScale;
    Vector2 mColliderDimensions;

    Texture2D   mTexture;
    TextureType mTextureType;
    Vector2     mSpriteSheetDimensions;

    std::map<Direction, std::vector<int>> mAnimationAtlas;
    std::vector<int>                      mAnimationIndices;
    Direction                             mDirection;
    int                                   mFrameSpeed;

    int   mCurrentFrameIndex = 0;
    float mAnimationTime     = 0.0f;
    bool  mAlwaysAnimate     = false;

    int   mSpeed;
    float mAngle;
    Color mTint = WHITE;

    bool mIsCollidingTop    = false;
    bool mIsCollidingBottom = false;
    bool mIsCollidingRight  = false;
    bool mIsCollidingLeft   = false;

    EntityStatus mEntityStatus = ACTIVE;
    EntityType   mEntityType;

    AIType  mAIType;
    AIState mAIState;

    float   mPatrolMinX     = 0.0f;
    float   mPatrolMaxX     = 0.0f;
    float   mDetectionRange = 0.0f;
    Vector2 mAnchor         = {};
    float   mOrbitRadius    = 0.0f;
    float   mOrbitAngle     = 0.0f;
    float   mOrbitSpeed     = 0.0f;

    void checkCollisionY(Entity *collidableEntities, int collisionCheckCount);
    void checkCollisionY(Map *map);

    void checkCollisionX(Entity *collidableEntities, int collisionCheckCount);
    void checkCollisionX(Map *map);

    void resetColliderFlags()
    {
        mIsCollidingTop    = false;
        mIsCollidingBottom = false;
        mIsCollidingRight  = false;
        mIsCollidingLeft   = false;
    }

    void animate(float deltaTime);
    void AIActivate(Entity *target, float deltaTime);
    void AIWander();
    void AIFollow(Entity *target);
    void AIOrbit(float deltaTime);

public:
    static constexpr int DEFAULT_SIZE        = 250;
    static constexpr int DEFAULT_SPEED       = 200;
    static constexpr int DEFAULT_FRAME_SPEED = 8;

    Entity();
    Entity(
        Vector2     position,
        Vector2     scale,
        const char *textureFilepath,
        EntityType  entityType
    );
    Entity(
        Vector2                               position,
        Vector2                               scale,
        const char                           *textureFilepath,
        TextureType                           textureType,
        Vector2                               spriteSheetDimensions,
        std::map<Direction, std::vector<int>> animationAtlas,
        EntityType                            entityType
    );
    ~Entity();

    void update(
        float   deltaTime,
        Entity *player,
        Map    *map,
        Entity *collidableEntities,
        int     collisionCheckCount
    );
    void render();
    bool isColliding(Entity *other) const;
    void normaliseMovement() { Normalise(&mMovement); }

    void activate()   { mEntityStatus = ACTIVE;    }
    void deactivate() { mEntityStatus = INACTIVE;  }
    void displayCollider();

    bool isActive() const { return mEntityStatus == ACTIVE; }

    void moveUp()    { mMovement.y = -1; mDirection = UP;    }
    void moveDown()  { mMovement.y =  1; mDirection = DOWN;  }
    void moveLeft()  { mMovement.x = -1; mDirection = LEFT;  }
    void moveRight() { mMovement.x =  1; mDirection = RIGHT; }

    void resetMovement() { mMovement = { 0.0f, 0.0f }; }

    Vector2     getPosition()              const { return mPosition;              }
    Vector2     getMovement()              const { return mMovement;              }
    Vector2     getVelocity()              const { return mVelocity;              }
    Vector2     getScale()                 const { return mScale;                 }
    Vector2     getColliderDimensions()    const { return mColliderDimensions;    }
    Direction   getDirection()             const { return mDirection;             }
    int         getSpeed()                 const { return mSpeed;                 }
    float       getAngle()                 const { return mAngle;                 }
    EntityType  getEntityType()            const { return mEntityType;            }
    AIType      getAIType()                const { return mAIType;                }
    AIState     getAIState()               const { return mAIState;               }

    void setPosition(Vector2 newPosition)          { mPosition = newPosition;             }
    void setMovement(Vector2 newMovement)          { mMovement = newMovement;             }
    void setAcceleration(Vector2 newAcceleration)  { mAcceleration = newAcceleration;     }
    void setScale(Vector2 newScale)                { mScale = newScale;                   }
    void setColliderDimensions(Vector2 dimensions) { mColliderDimensions = dimensions;    }
    void setSpeed(int newSpeed)                    { mSpeed = newSpeed;                   }
    void setFrameSpeed(int newSpeed)               { mFrameSpeed = newSpeed;              }
    void setAngle(float newAngle)                  { mAngle = newAngle;                   }
    void setTint(Color tint)                       { mTint = tint;                        }
    void setAlwaysAnimate(bool value)              { mAlwaysAnimate = value;              }
    void setEntityType(EntityType entityType)      { mEntityType = entityType;            }
    void setAIState(AIState newState)              { mAIState = newState;                 }
    void setAIType(AIType newType)                 { mAIType = newType;                   }
    void setPatrol(float minX, float maxX)         { mPatrolMinX = minX; mPatrolMaxX = maxX; }
    void setDetectionRange(float range)            { mDetectionRange = range;             }
    void setOrbit(Vector2 anchor, float radius, float speed, float startAngle)
    {
        mAnchor      = anchor;
        mOrbitRadius = radius;
        mOrbitSpeed  = speed;
        mOrbitAngle  = startAngle;
    }
    void setDirection(Direction newDirection)
    {
        mDirection = newDirection;

        if (mTextureType == ATLAS)
            mAnimationIndices = mAnimationAtlas.at(mDirection);
    }
};

#endif // ENTITY_H
