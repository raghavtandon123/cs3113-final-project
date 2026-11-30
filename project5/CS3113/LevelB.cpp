#include "LevelB.h"

LevelB::LevelB(Vector2 origin, const char *bgHexCode)
    : MineLevel{ origin, bgHexCode, LevelConfig{
          12, 9, 14, 3,
          "LEVEL 2 - THE FOREST",
          "assets/music_level2.ogg",
          "Uncover every safe tile to unlock the stairs. Catch the helpers if you can!",
          LEVEL_C
      } } {}

void LevelB::spawnHelpers()
{
    addBird(2, 3, 10, 55);
    addMole(8, 6, 3.0f, 40);
    addFairy(6.0f, 2.0f, 1.2f, 1.5f, 0.0f);
}
