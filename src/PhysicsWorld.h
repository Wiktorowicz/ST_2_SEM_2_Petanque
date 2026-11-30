#pragma once

#include "GameState.h"

bool InitPhysics();
void CreateGround();
void CreateJack();
void SetGroundSurface(GroundSurface surface);
const char* GetGroundSurfaceName();
Color GetGroundSurfaceColor();
void ApplyRollingResistance(float dt);
void ShutdownPhysics();