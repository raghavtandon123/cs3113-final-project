#ifndef LEVELC_H
#define LEVELC_H

#include "MineLevel.h"

class LevelC : public MineLevel
{
protected:
    void spawnHelpers() override;

public:
    LevelC(Vector2 origin, const char *bgHexCode);
};

#endif // LEVELC_H
