#include "LevelA.h"

LevelA::LevelA(Vector2 origin, const char *bgHexCode)
    : MineLevel{ origin, bgHexCode, LevelConfig{
          8, 6, 4, 4,
          "LEVEL 1 - THE MEADOW",
          "assets/music_level1.ogg",
          "Tip: a number = how many mines touch that tile (diagonals too!). Click a tile to flag it.",
          LEVEL_B
      } } {}

void LevelA::spawnHelpers()
{
    addBird(1, 1, 6, 45);
}
