#include "LevelB.h"

LevelB::LevelB(Vector2 origin, const char *bgHexCode)
    : MineLevel{ origin, bgHexCode, LevelConfig{
          12, 9, 14,
          2,
          "assets/music_level2.ogg",
          TIP_LEVEL_2,
          LEVEL_C
      } } {}

void LevelB::spawnHelpers()
{
    addBird(2, 3, 10, 55);
    addMole(8, 6, 3.0f, 40);
    addFairy(6.0f, 2.0f, 1.2f, 1.5f, 0.0f);
}
