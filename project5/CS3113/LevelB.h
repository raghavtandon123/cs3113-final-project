#ifndef LEVELB_H
#define LEVELB_H

#include "MineLevel.h"

class LevelB : public MineLevel
{
protected:
    void spawnHelpers() override;

public:
    LevelB(Vector2 origin, const char *bgHexCode);
};

#endif // LEVELB_H
