#include "Renderer.h"
#include "GameState.h"
#include "GameLogic.h"
#include "PhysicsWorld.h"

#include <cmath>

Font gUIFont = { 0 };
Shader gLightingShader = { 0 };
static int gLightDirectionLoc = -1;
static int gViewPositionLoc = -1;
static int gAmbientLoc = -1;

void DrawWalls()
{
    Color wallColor = {
        105, 85, 65, 255
    };

    DrawCube(
        Vector3{ -GROUND_HALF_X - WALL_HALF_THICKNESS, WALL_HALF_HEIGHT, 0.0f },
        WALL_HALF_THICKNESS * 2.0f, WALL_HALF_HEIGHT * 2.0f, (GROUND_HALF_Z + WALL_HALF_THICKNESS) * 2.0f,
        wallColor
    );

    DrawCube(
        Vector3{ 0.0f, WALL_HALF_HEIGHT, -GROUND_HALF_Z - WALL_HALF_THICKNESS },
        (GROUND_HALF_X + WALL_HALF_THICKNESS) * 2.0f, WALL_HALF_HEIGHT * 2.0f, WALL_HALF_THICKNESS * 2.0f,
        wallColor
    );

    DrawCube(
        Vector3{ 0.0f, WALL_HALF_HEIGHT, GROUND_HALF_Z + WALL_HALF_THICKNESS },
        (GROUND_HALF_X + WALL_HALF_THICKNESS) * 2.0f, WALL_HALF_HEIGHT * 2.0f, WALL_HALF_THICKNESS * 2.0f,
        wallColor
    );

    DrawCubeWires(
        Vector3{ -GROUND_HALF_X - WALL_HALF_THICKNESS, WALL_HALF_HEIGHT, 0.0f },
        WALL_HALF_THICKNESS * 2.0f, WALL_HALF_HEIGHT * 2.0f, (GROUND_HALF_Z + WALL_HALF_THICKNESS) * 2.0f,
        DARKBROWN
    );

    DrawCubeWires(
        Vector3{ 0.0f, WALL_HALF_HEIGHT, -GROUND_HALF_Z - WALL_HALF_THICKNESS },
        (GROUND_HALF_X + WALL_HALF_THICKNESS) * 2.0f, WALL_HALF_HEIGHT * 2.0f, WALL_HALF_THICKNESS * 2.0f,
        DARKBROWN
    );

    DrawCubeWires(
        Vector3{ 0.0f, WALL_HALF_HEIGHT, GROUND_HALF_Z + WALL_HALF_THICKNESS },
        (GROUND_HALF_X + WALL_HALF_THICKNESS) * 2.0f, WALL_HALF_HEIGHT * 2.0f, WALL_HALF_THICKNESS * 2.0f,
        DARKBROWN
    );
}

void SetupCamera()
{
    camera.position = Vector3{
        22.0f,
        7.0f,
        0.0f
    };

    camera.target = Vector3{
        0.0f,
        0.0f,
        0.0f
    };

    camera.up = Vector3{
        0.0f,
        1.0f,
        0.0f
    };

    camera.fovy = 50.0f;
    camera.projection = CAMERA_PERSPECTIVE;
}

void DrawJack()
{
    if (!gJack) return;

    PxTransform pose = gJack->getGlobalPose();
    Vector3 drawPosition = { pose.p.x, pose.p.y, pose.p.z };

    DrawSphere(drawPosition, jackRadius, YELLOW);
}

void DrawBoules()
{
    for (const PlayerBoule& boule : boules)
    {
        PxTransform pose = boule.actor->getGlobalPose();

        Vector3 position = {
            pose.p.x,
            pose.p.y,
            pose.p.z
        };

        Color color = GetPlayerColor(boule.player);

        DrawSphere(position, bouleRadius, color);
    }
}

void DrawAimPoint()
{
    if (!aimPointValid)
        return;

    DrawCylinder(
        Vector3{
            aimPoint.x,
            0.04f,
            aimPoint.z
        },
        0.12f,
        0.12f,
        0.08f,
        16,
        RED
    );

    DrawSphere(
        Vector3{
            aimPoint.x,
            0.15f,
            aimPoint.z
        },
        0.10f,
        YELLOW
    );
}

void DrawTrajectory()
{
    if (!aimPointValid)
        return;

    Vector3 velocity;
    float flightTime;

    if (!CalculateThrow(
        bouleStart,
        aimPoint,
        throwAngle,
        velocity,
        flightTime
    ))
        return;

    const float gravity = PHYS_GRAVITY;

    Vector3 previous = bouleStart;

    const int segments = 40;

    for (int i = 1; i <= segments; i++)
    {
        float t =
            flightTime * i / segments;

        Vector3 current = {
            bouleStart.x + velocity.x * t,
            bouleStart.y + velocity.y * t
                - 0.5f * gravity * t * t,
            bouleStart.z + velocity.z * t
        };

        DrawLine3D(
            previous,
            current,
            YELLOW
        );

        previous = current;
    }
}

static float MeasureUIFontWidth(const char* text, float fontSize)
{
    if (gUIFont.texture.id != 0)
        return MeasureTextEx(gUIFont, text, fontSize, 1.0f).x;

    return (float)MeasureText(text, (int)fontSize);
}

static void DrawUIFont(const char* text, float x, float y, float fontSize, Color color)
{
    if (gUIFont.texture.id != 0)
        DrawTextEx(gUIFont, text, Vector2{ x, y }, fontSize, 1.0f, color);
    else
        DrawText(text, (int)x, (int)y, (int)fontSize, color);
}

void DrawUIFontCentered(const char* text, float centerX, float y, float fontSize, Color color)
{
    float textWidth = MeasureUIFontWidth(text, fontSize);
    DrawUIFont(text, centerX - textWidth / 2.0f, y, fontSize, color);
}


void DrawGameInterface()
{
    auto DrawUI = [](const char* text, float x, float y, float size, Color color)
        {
            if (gUIFont.texture.id != 0)
                DrawTextEx(gUIFont, text, Vector2{ x, y }, size, 1.0f, color);
            else
                DrawText(text, (int)x, (int)y, (int)size, color);
        };

    DrawUI("GRACZ 1 - NIEBIESKI", 25, 25, 18, SKYBLUE);
    DrawUI(TextFormat("Rzuty: %i / 3", player1Throws), 285, 25, 18, RAYWHITE);

    DrawUI("GRACZ 2 - POMARANCZOWY", 25, 53, 18, ORANGE);
    DrawUI(TextFormat("Rzuty: %i / 3", player2Throws), 285, 53, 18, RAYWHITE);

    bool gameFinished = jackThrown && player1Throws + player2Throws >= maxThrows * 2;

    if (!jackThrown)
    {
        DrawUI("TERAZ GRA: GRACZ 1", 25, 94, 24, SKYBLUE);
    }
    else if (waitingForBoule)
    {
        DrawUI("CZEKAJ - KULA JESZCZE SIE TOCZY", 25, 94, 18, YELLOW);
    }
    else if (!gameFinished)
    {
        Color turnColor = (currentPlayer == 1) ? SKYBLUE : ORANGE;
        DrawUI(TextFormat("TERAZ GRA: GRACZ %i", currentPlayer), 25, 94, 24, turnColor);
    }

    DrawUI("STEROWANIE", 910, 20, 24, RAYWHITE);
    DrawUI("MYSZ: WYBOR MIEJSCA", 910, 58, 17, LIGHTGRAY);
    DrawUI("LEWY KLIK: RZUT JACK / BULI", 910, 84, 17, LIGHTGRAY);
    DrawUI("SCROLL: ZMIANA KATA", 910, 110, 17, LIGHTGRAY);
    DrawUI("SPACJA: FREECAM ON/OFF", 910, 136, 17, LIGHTGRAY);
    DrawUI("FREECAM: WASD + MYSZ, Q/E", 910, 162, 15, LIGHTGRAY);

    DrawUI(TextFormat("NAWIERZCHNIA: %s", GetGroundSurfaceName()), 910, 205, 18, YELLOW);
    DrawUI("1 - TRAWA", 910, 235, 17, LIGHTGRAY);
    DrawUI("2 - PIASEK", 910, 261, 17, LIGHTGRAY);
    DrawUI("3 - ZWIR", 910, 287, 17, LIGHTGRAY);
    DrawUI("4 - BETON", 910, 313, 17, LIGHTGRAY);

    const char* angleText = TextFormat("KAT RZUTU: %.0f stopni", throwAngle);
    int angleWidth = MeasureTextEx(gUIFont, angleText, 22.0f, 1.0f).x;

    if (gUIFont.texture.id != 0)
        DrawTextEx(gUIFont, angleText, Vector2{ (GetScreenWidth() - angleWidth) / 2.0f, (float)GetScreenHeight() - 48.0f }, 22.0f, 1.0f, YELLOW);
    else
        DrawText(angleText, (GetScreenWidth() - MeasureText(angleText, 22)) / 2, GetScreenHeight() - 48, 22, YELLOW);
}


EndGameAction DrawEndGameScreen() {
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.78f));

    int winner = GetWinner();

    const char* resultText = "REMIS!";
    Color resultColor = YELLOW;

    if (winner == 1) {
        resultText = "WYGRYWA GRACZ 1!";
        resultColor = SKYBLUE;
    }
    else if (winner == 2) {
        resultText = "WYGRYWA GRACZ 2!";
        resultColor = ORANGE;
    }

    DrawUIFontCentered("KONIEC MECZU", GetScreenWidth() / 2.0f, 190.0f, 48.0f, RAYWHITE);
    DrawUIFontCentered(resultText, GetScreenWidth() / 2.0f, 270.0f, 36.0f, resultColor);

    Rectangle restartButton = { GetScreenWidth() / 2.0f - 150.0f, 370.0f, 300.0f, 60.0f };
    Rectangle menuButton = { GetScreenWidth() / 2.0f - 150.0f, 450.0f, 300.0f, 60.0f };

    Vector2 mouse = GetMousePosition();

    bool restartHover = CheckCollisionPointRec(mouse, restartButton);
    bool menuHover = CheckCollisionPointRec(mouse, menuButton);

    DrawRectangleRec(restartButton, restartHover ? DARKGREEN : GREEN);
    DrawRectangleRec(menuButton, menuHover ? DARKBLUE : BLUE);

    DrawRectangleLinesEx(restartButton, 2.0f, RAYWHITE);
    DrawRectangleLinesEx(menuButton, 2.0f, RAYWHITE);

    DrawUIFontCentered("ZAGRAJ PONOWNIE", restartButton.x + restartButton.width / 2.0f, restartButton.y + 16.0f, 24.0f, RAYWHITE);
    DrawUIFontCentered("MENU GLOWNE", menuButton.x + menuButton.width / 2.0f, menuButton.y + 16.0f, 24.0f, RAYWHITE);

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        if (restartHover)
            return EndGameAction::Restart;

        if (menuHover)
            return EndGameAction::MainMenu;
    }

    return EndGameAction::None;
}


void UpdateLightingViewPosition(Vector3 position)
{
    if (IsShaderValid(gLightingShader) && gViewPositionLoc >= 0)
    {
        SetShaderValue(gLightingShader, gViewPositionLoc,
            &position, SHADER_UNIFORM_VEC3);
    }
}

void InitSceneLighting()
{
    const char* vertexShader = R"(
#version 330
in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec3 vertexNormal;
in vec4 vertexColor;

uniform mat4 mvp;

out vec3 fragPosition;
out vec3 fragNormal;
out vec4 fragColor;

void main()
{
    fragPosition = vertexPosition;
    fragNormal = normalize(vertexNormal);
    fragColor = vertexColor;
    gl_Position = mvp * vec4(vertexPosition, 1.0);
}
)";

    const char* fragmentShader = R"(
#version 330
in vec3 fragPosition;
in vec3 fragNormal;
in vec4 fragColor;

uniform vec3 lightDirection;
uniform vec3 viewPosition;
uniform float ambientStrength;

out vec4 finalColor;

void main()
{
    vec3 normal = normalize(fragNormal);
    vec3 lightDir = normalize(lightDirection);
    vec3 viewDir = normalize(viewPosition - fragPosition);
    vec3 halfDir = normalize(lightDir + viewDir);

    float diffuse = max(dot(normal, lightDir), 0.0);
    float specular = pow(max(dot(normal, halfDir), 0.0), 36.0) * 0.28;

    vec3 lighting = vec3(ambientStrength) + vec3(diffuse * 0.82);
    vec3 result = fragColor.rgb * lighting + vec3(specular);

    finalColor = vec4(result, fragColor.a);
}
)";

    gLightingShader = LoadShaderFromMemory(vertexShader, fragmentShader);

    if (IsShaderValid(gLightingShader))
    {
        gLightDirectionLoc = GetShaderLocation(gLightingShader, "lightDirection");
        gViewPositionLoc = GetShaderLocation(gLightingShader, "viewPosition");
        gAmbientLoc = GetShaderLocation(gLightingShader, "ambientStrength");

        Vector3 lightDirection = { -0.45f, 0.85f, 0.35f };
        float ambientStrength = 0.38f;

        SetShaderValue(gLightingShader, gLightDirectionLoc,
            &lightDirection, SHADER_UNIFORM_VEC3);
        SetShaderValue(gLightingShader, gAmbientLoc,
            &ambientStrength, SHADER_UNIFORM_FLOAT);
    }
    else
    {
        TraceLog(LOG_WARNING, "Nie udalo sie wlaczyc oswietlenia - uzywam zwyklego renderowania.");
    }
}
