#ifndef CS3113_H
#define CS3113_H

#include "raylib.h"
#include "rlgl.h"
#include "raymath.h"
#include <iostream>
#include <math.h>
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <map>
#include <vector>
#include <string>
#include <algorithm>

#define LOG(argument) std::cout << argument << '\n'

enum AppStatus   { TERMINATED, RUNNING                  };
enum TextureType { SINGLE, ATLAS                        };
enum SceneID     { NO_SCENE = -1, LEVEL_A, LEVEL_B, LEVEL_C, MENU, LOSE, WIN, TUTORIAL };

Color     ColorFromHex(const char *hex);
void      Normalise(Vector2 *vector);
float     GetLength(const Vector2 vector);
Rectangle getUVRectangle(const Texture2D *texture, int index, int rows, int cols);
void      panCamera(Camera2D *camera, const Vector2 *targetPosition);
void      drawCentredText(const char *text, float centreX, float y, int fontSize, Color colour);
void      drawShadowText(const char *text, float centreX, float y, int fontSize, Color colour);

#endif // CS3113_H
