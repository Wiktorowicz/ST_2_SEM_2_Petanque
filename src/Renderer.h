#pragma once

#include "raylib.h"

extern Font gUIFont;
extern Shader gLightingShader;

void SetupCamera();
void DrawWalls();
void DrawJack();
void DrawBoules();
void DrawAimPoint();
void DrawTrajectory();
void DrawGameInterface();
void DrawUIFontCentered(const char* text, float centerX, float y, float fontSize, Color color);
void InitSceneLighting();
void UpdateLightingViewPosition(Vector3 position);

enum class EndGameAction {
    None,
    Restart,
    MainMenu
};

EndGameAction DrawEndGameScreen();
