#ifndef LEVELA_H
#define LEVELA_H

#include "MineLevel.h"

class LevelA : public MineLevel
{
protected:
    void spawnHelpers() override;

public:
    LevelA(Vector2 origin, const char *bgHexCode);
};

#endif // LEVELA_H
