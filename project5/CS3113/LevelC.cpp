#include "LevelC.h"

LevelC::LevelC(Vector2 origin, const char *bgHexCode)
    : MineLevel{ origin, bgHexCode, LevelConfig{
          16, 10, 26,
          3,
          "assets/music_level3.ogg",
          TIP_LEVEL_3,
          WIN
      } } {}

void LevelC::spawnHelpers()
{
    addBird(3, 3, 12, 60);
    addBird(8, 6, 14, 70);
    addMole(11, 6, 3.0f, 45);
    addMole(4, 2, 3.0f, 40);
    addFairy(12.0f, 2.0f, 1.5f, -1.8f, 1.5f);
}
