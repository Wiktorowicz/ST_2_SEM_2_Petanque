#include "Renderer.h"
#include "GameState.h"
#include "GameLogic.h"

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

    DrawSphere(
        drawPosition,
        jackRadius,
        YELLOW
    );

    DrawSphereWires(
        drawPosition,
        jackRadius,
        12,
        12,
        ORANGE
    );
}

void DrawBoules()
{
    for (const PlayerBoule& boule : boules)
    {
        PxTransform pose =
            boule.actor->getGlobalPose();

        Vector3 position = {
            pose.p.x,
            pose.p.y,
            pose.p.z
        };

        Color color = GetPlayerColor(
            boule.player
        );

        DrawSphere(
            position,
            bouleRadius,
            color
        );

        DrawSphereWires(
            position,
            bouleRadius,
            12,
            12,
            DARKGRAY
        );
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

    bool gameFinished =
        jackThrown &&
        player1Throws + player2Throws >= maxThrows * 2;

    if (!jackThrown)
    {
        DrawUI("TERAZ GRA: GRACZ 1", 25, 94, 24, SKYBLUE);
    }
    else if (gameFinished)
    {
        int winner = GetWinner();

        if (winner == 1)
            DrawUI("WYGRYWA GRACZ 1!", 25, 94, 24, SKYBLUE);
        else if (winner == 2)
            DrawUI("WYGRYWA GRACZ 2!", 25, 94, 24, ORANGE);
        else
            DrawUI("REMIS!", 25, 94, 24, YELLOW);
    }
    else if (waitingForBoule)
    {
        DrawUI("CZEKAJ - KULA JESZCZE SIE TOCZY", 25, 94, 18, YELLOW);
    }
    else
    {
        Color turnColor = (currentPlayer == 1) ? SKYBLUE : ORANGE;
        DrawUI(TextFormat("TERAZ GRA: GRACZ %i", currentPlayer),
            25, 94, 24, turnColor);
    }

    DrawUI("STEROWANIE", 910, 20, 24, RAYWHITE);
    DrawUI("MYSZ: WYBOR MIEJSCA", 910, 58, 17, LIGHTGRAY);
    DrawUI("LEWY KLIK: RZUT SWINKI / BULI", 910, 84, 17, LIGHTGRAY);
    DrawUI("SCROLL: ZMIANA KATA", 910, 110, 17, LIGHTGRAY);
    DrawUI("SPACJA: FREECAM ON/OFF", 910, 136, 17, LIGHTGRAY);
    DrawUI("FREECAM: WASD + MYSZ, Q/E", 910, 162, 15, LIGHTGRAY);

    const char* angleText = TextFormat("KAT RZUTU: %.0f stopni", throwAngle);
    int angleWidth = MeasureTextEx(gUIFont, angleText, 22.0f, 1.0f).x;
    if (gUIFont.texture.id != 0)
        DrawTextEx(gUIFont, angleText,
            Vector2{ (GetScreenWidth() - angleWidth) / 2.0f, (float)GetScreenHeight() - 48.0f },
            22.0f, 1.0f, YELLOW);
    else
        DrawText(angleText, (GetScreenWidth() - MeasureText(angleText, 22)) / 2,
            GetScreenHeight() - 48, 22, YELLOW);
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
