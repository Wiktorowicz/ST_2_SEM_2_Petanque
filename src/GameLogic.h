#pragma once

#include "raylib.h"

void UpdateThrowAngle();
bool GetMouseGroundPosition(Camera3D camera, Vector3& result);
bool CalculateThrow(Vector3 start, Vector3 target, float angleDegrees, Vector3& velocity, float& flightTime);
void ThrowJack();
void ThrowBoule();
Color GetPlayerColor(int player);
int GetWinner();
void ResetGameState();
