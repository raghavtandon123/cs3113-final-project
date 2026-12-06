#include "LevelA.h"

LevelA::LevelA(Vector2 origin, const char *bgHexCode)
    : MineLevel{ origin, bgHexCode, LevelConfig{
          8, 6, 4,
          1,
          "assets/music_level1.ogg",
          TIP_LEVEL_1,
          LEVEL_B
      } } {}

void LevelA::spawnHelpers()
{
    addBird(1, 1, 6, 45);
}
