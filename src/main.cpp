
#include "raylib.h"

#include "PxPhysicsAPI.h"

#include "extensions/PxDefaultAllocator.h"
#include "extensions/PxDefaultErrorCallback.h"
#include "extensions/PxDefaultCpuDispatcher.h"
#include "extensions/PxDefaultSimulationFilterShader.h"
#include "extensions/PxRigidBodyExt.h"

#include <cmath>
#include <vector>

using namespace physx;

static constexpr float PHYS_GRAVITY = 9.81f;
static constexpr float PHYS_STATIC_FRICTION = 0.8f;
static constexpr float PHYS_DYNAMIC_FRICTION = 0.7f;
static constexpr float PHYS_RESTITUTION = 0.3f;

static constexpr float BOULE_RADIUS = 0.25f;
static constexpr float JACK_RADIUS = 0.13f;

static constexpr float BOULE_MASS = 1.0f;
static constexpr float JACK_MASS = 0.2f;

static constexpr float BOULE_LINEAR_DAMPING = 0.20f;
static constexpr float BOULE_ANGULAR_DAMPING = 0.70f;
static constexpr float JACK_LINEAR_DAMPING = 0.65f;
static constexpr float JACK_ANGULAR_DAMPING = 1.0f;

static constexpr float GROUND_HALF_X = 12.0f;
static constexpr float GROUND_HALF_Z = 8.0f;
static constexpr float GROUND_HALF_THICKNESS = 0.5f;
static constexpr float WALL_HALF_THICKNESS = 0.15f;
static constexpr float WALL_HALF_HEIGHT = 2.0f;
static constexpr float MIN_THROW_DISTANCE = 0.5f;
static constexpr float STOP_LINEAR_SPEED = 0.14f;
static constexpr float STOP_ANGULAR_SPEED = 0.30f;
static constexpr float STOP_CONFIRM_TIME = 0.45f;
static constexpr int MAX_THROWS_PER_PLAYER = 3;
static constexpr float INITIAL_THROW_ANGLE = 35.0f;
static constexpr float MIN_THROW_ANGLE = 10.0f;
static constexpr float MAX_THROW_ANGLE = 70.0f;
static constexpr float THROW_ANGLE_SCROLL_STEP = 2.0f;
static constexpr float BALL_START_X = 10.5f;
static constexpr float AIM_LIMIT_X = 11.5f;
static constexpr float AIM_LIMIT_Z = 7.5f;

static PxDefaultAllocator gAllocator;
static PxDefaultErrorCallback gErrorCallback;

static PxFoundation* gFoundation = nullptr;
static PxPhysics* gPhysics = nullptr;
static PxDefaultCpuDispatcher* gDispatcher = nullptr;
static PxScene* gScene = nullptr;
static PxMaterial* gMaterial = nullptr;

static PxRigidDynamic* gJack = nullptr;

struct PlayerBoule
{
    PxRigidDynamic* actor;
    int player;
};

static std::vector<PlayerBoule> boules;
static PxRigidDynamic* pendingBoule = nullptr;
static float bouleStillTime = 0.0f;
static bool waitingForBoule = false;
static bool pendingIsJack = false;

static int currentPlayer = 1;
static int player1Throws = 0;
static int player2Throws = 0;

static const int maxThrows = MAX_THROWS_PER_PLAYER;

static const float bouleRadius = BOULE_RADIUS;
static const float jackRadius = JACK_RADIUS;

static Vector3 bouleStart = {
    BALL_START_X, BOULE_RADIUS, 0.0f
};

static Vector3 jackPosition = {
    BALL_START_X, JACK_RADIUS, 0.0f
};

static const Vector3 jackStart = { BALL_START_X, JACK_RADIUS, 0.0f };
static bool jackThrown = false;

static float throwAngle = INITIAL_THROW_ANGLE;

static const float minAngle = MIN_THROW_ANGLE;
static const float maxAngle = MAX_THROW_ANGLE;

static Vector3 aimPoint = {
    -5.0f, 0.0f, 0.0f
};

static bool aimPointValid = false;

static Camera3D camera = { 0 };
static bool freeCameraEnabled = false;

bool InitPhysics()
{
    gFoundation = PxCreateFoundation(
        PX_PHYSICS_VERSION,
        gAllocator,
        gErrorCallback
    );

    if (!gFoundation) return false;

    gPhysics = PxCreatePhysics(
        PX_PHYSICS_VERSION,
        *gFoundation,
        PxTolerancesScale(),
        true,
        nullptr
    );

    if (!gPhysics) return false;

    gDispatcher = PxDefaultCpuDispatcherCreate(2);

    if (!gDispatcher) return false;

    PxSceneDesc sceneDesc(
        gPhysics->getTolerancesScale()
    );

    sceneDesc.gravity = PxVec3(
        0.0f, -PHYS_GRAVITY, 0.0f
    );

    sceneDesc.cpuDispatcher = gDispatcher;
    sceneDesc.filterShader =
        PxDefaultSimulationFilterShader;

    gScene = gPhysics->createScene(sceneDesc);

    if (!gScene) return false;

    gMaterial = gPhysics->createMaterial(PHYS_STATIC_FRICTION, PHYS_DYNAMIC_FRICTION, PHYS_RESTITUTION);

    if (!gMaterial) return false;

    return true;
}

void CreateWall(
    float x,
    float y,
    float z,
    float halfWidth,
    float halfHeight,
    float halfDepth
)
{
    PxRigidStatic* wall =
        gPhysics->createRigidStatic(
            PxTransform(
                PxVec3(x, y, z)
            )
        );

    if (!wall) return;

    PxShape* shape = gPhysics->createShape(
        PxBoxGeometry(
            halfWidth,
            halfHeight,
            halfDepth
        ),
        *gMaterial
    );

    if (!shape)
    {
        wall->release();
        return;
    }

    wall->attachShape(*shape);
    shape->release();

    gScene->addActor(*wall);
}

void CreateGround()
{

    PxRigidStatic* ground =
        gPhysics->createRigidStatic(
            PxTransform(
                PxVec3(0.0f, -GROUND_HALF_THICKNESS, 0.0f)
            )
        );

    if (ground)
    {
        PxShape* shape = gPhysics->createShape(
            PxBoxGeometry(GROUND_HALF_X, GROUND_HALF_THICKNESS, GROUND_HALF_Z),
            *gMaterial
        );

        if (shape)
        {
            ground->attachShape(*shape);
            shape->release();
            gScene->addActor(*ground);
        }
        else
        {
            ground->release();
        }
    }

    CreateWall(
        -GROUND_HALF_X - WALL_HALF_THICKNESS, WALL_HALF_HEIGHT, 0.0f,
        WALL_HALF_THICKNESS, WALL_HALF_HEIGHT, GROUND_HALF_Z + WALL_HALF_THICKNESS
    );

    CreateWall(
        0.0f, WALL_HALF_HEIGHT, -GROUND_HALF_Z - WALL_HALF_THICKNESS,
        GROUND_HALF_X + WALL_HALF_THICKNESS, WALL_HALF_HEIGHT, WALL_HALF_THICKNESS
    );

    CreateWall(
        0.0f, WALL_HALF_HEIGHT, GROUND_HALF_Z + WALL_HALF_THICKNESS,
        GROUND_HALF_X + WALL_HALF_THICKNESS, WALL_HALF_HEIGHT, WALL_HALF_THICKNESS
    );
}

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

void CreateJack()
{
    gJack = gPhysics->createRigidDynamic(
        PxTransform(PxVec3(jackStart.x, jackStart.y, jackStart.z))
    );
    if (!gJack) return;

    PxShape* shape = gPhysics->createShape(
        PxSphereGeometry(jackRadius), *gMaterial
    );
    if (!shape)
    {
        gJack->release();
        gJack = nullptr;
        return;
    }

    gJack->attachShape(*shape);
    shape->release();

    PxRigidBodyExt::updateMassAndInertia(*gJack, JACK_MASS);
    gJack->setLinearDamping(JACK_LINEAR_DAMPING);
    gJack->setAngularDamping(JACK_ANGULAR_DAMPING);
    gScene->addActor(*gJack);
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

void UpdateThrowAngle()
{
    float wheel = GetMouseWheelMove();

    throwAngle += wheel * THROW_ANGLE_SCROLL_STEP;

    if (throwAngle < minAngle)
        throwAngle = minAngle;

    if (throwAngle > maxAngle)
        throwAngle = maxAngle;
}

bool GetMouseGroundPosition(
    Camera3D camera,
    Vector3& result
)
{
    Ray ray = GetScreenToWorldRay(
        GetMousePosition(),
        camera
    );

    if (fabsf(ray.direction.y) < 0.0001f)
        return false;

    float distance =
        -ray.position.y / ray.direction.y;

    if (distance < 0.0f)
        return false;

    result = Vector3{
        ray.position.x + ray.direction.x * distance,
        0.0f,
        ray.position.z + ray.direction.z * distance
    };

    if (result.x < -AIM_LIMIT_X || result.x > AIM_LIMIT_X)
        return false;

    if (result.z < -AIM_LIMIT_Z || result.z > AIM_LIMIT_Z)
        return false;

    return true;
}

bool CalculateThrow(
    Vector3 start,
    Vector3 target,
    float angleDegrees,
    Vector3& velocity,
    float& flightTime
)
{
    float dx = target.x - start.x;
    float dz = target.z - start.z;

    float distance = sqrtf(
        dx * dx + dz * dz
    );

    if (distance < MIN_THROW_DISTANCE)
        return false;

    float angle = angleDegrees * DEG2RAD;

    const float gravity = PHYS_GRAVITY;

    float sinDoubleAngle =
        sinf(2.0f * angle);

    if (sinDoubleAngle <= 0.001f)
        return false;

    float speed = sqrtf(
        distance * gravity / sinDoubleAngle
    );

    float horizontalSpeed =
        speed * cosf(angle);

    float verticalSpeed =
        speed * sinf(angle);

    flightTime = distance / horizontalSpeed;

    velocity = Vector3{
        (dx / distance) * horizontalSpeed,
        verticalSpeed,
        (dz / distance) * horizontalSpeed
    };

    return true;
}

void ThrowJack()
{
    if (!aimPointValid || jackThrown) return;

    Vector3 velocity;
    float flightTime;

    if (!CalculateThrow(jackStart, aimPoint, throwAngle, velocity, flightTime))
        return;

    CreateJack();
    if (!gJack) return;

    gJack->setLinearVelocity(PxVec3(velocity.x, velocity.y, velocity.z));

    jackThrown = true;
    jackPosition = jackStart;

    pendingBoule = gJack;
    bouleStillTime = 0.0f;
    waitingForBoule = true;
    pendingIsJack = true;
}

Color GetPlayerColor(int player)
{
    if (player == 1)
        return SKYBLUE;

    return ORANGE;
}

void ThrowBoule()
{
    if (!aimPointValid || waitingForBoule)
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

    PxRigidDynamic* boule =
        gPhysics->createRigidDynamic(
            PxTransform(
                PxVec3(
                    bouleStart.x,
                    bouleStart.y,
                    bouleStart.z
                )
            )
        );

    if (!boule)
        return;

    PxShape* shape = gPhysics->createShape(
        PxSphereGeometry(bouleRadius),
        *gMaterial
    );

    if (!shape)
    {
        boule->release();
        return;
    }

    boule->attachShape(*shape);
    shape->release();

    PxRigidBodyExt::updateMassAndInertia(
        *boule,
        BOULE_MASS
    );

    boule->setLinearVelocity(
        PxVec3(
            velocity.x,
            velocity.y,
            velocity.z
        )
    );

    boule->setAngularDamping(BOULE_ANGULAR_DAMPING);
    boule->setLinearDamping(BOULE_LINEAR_DAMPING);

    gScene->addActor(*boule);

    boules.push_back({
        boule,
        currentPlayer
        });

    if (currentPlayer == 1)
        player1Throws++;
    else
        player2Throws++;

    pendingBoule = boule;
    bouleStillTime = 0.0f;
    waitingForBoule = true;
    pendingIsJack = false;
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

int GetWinner()
{
    if (!gJack) return 0;
    PxTransform jackPose = gJack->getGlobalPose();
    jackPosition = Vector3{ jackPose.p.x, jackPose.p.y, jackPose.p.z };

    float bestDistance[3] = { 1.0e30f, 1.0e30f, 1.0e30f };

    for (const PlayerBoule& boule : boules)
    {
        if (!boule.actor) continue;

        PxTransform pose = boule.actor->getGlobalPose();
        float dx = pose.p.x - jackPosition.x;
        float dz = pose.p.z - jackPosition.z;
        float distance = sqrtf(dx * dx + dz * dz);

        if (distance < bestDistance[boule.player])
            bestDistance[boule.player] = distance;
    }

    if (fabsf(bestDistance[1] - bestDistance[2]) < 0.01f)
        return 0;

    return (bestDistance[1] < bestDistance[2]) ? 1 : 2;
}

static Font gUIFont = { 0 };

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

static void DrawUIFontCentered(const char* text, float centerX, float y, float fontSize, Color color)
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

void ShutdownPhysics()
{
    for (PlayerBoule& boule : boules)
    {
        if (boule.actor)
        {
            gScene->removeActor(*boule.actor);
            boule.actor->release();
        }
    }

    boules.clear();

    if (gJack)
    {
        gScene->removeActor(*gJack);
        gJack->release();
        gJack = nullptr;
    }

    if (gScene)
    {
        gScene->release();
        gScene = nullptr;
    }

    if (gMaterial)
    {
        gMaterial->release();
        gMaterial = nullptr;
    }

    if (gDispatcher)
    {
        gDispatcher->release();
        gDispatcher = nullptr;
    }

    if (gPhysics)
    {
        gPhysics->release();
        gPhysics = nullptr;
    }

    if (gFoundation)
    {
        gFoundation->release();
        gFoundation = nullptr;
    }
}

static Shader gLightingShader = { 0 };
static int gLightDirectionLoc = -1;
static int gViewPositionLoc = -1;
static int gAmbientLoc = -1;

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

void ResetGameState()
{
    for (PlayerBoule& boule : boules)
    {
        if (boule.actor)
        {
            gScene->removeActor(*boule.actor);
            boule.actor->release();
        }
    }
    boules.clear();

    if (gJack)
    {
        gScene->removeActor(*gJack);
        gJack->release();
        gJack = nullptr;
    }

    pendingBoule = nullptr;
    bouleStillTime = 0.0f;
    waitingForBoule = false;
    pendingIsJack = false;
    currentPlayer = 1;
    player1Throws = 0;
    player2Throws = 0;
    jackThrown = false;
    jackPosition = jackStart;
    aimPoint = Vector3{ -5.0f, 0.0f, 0.0f };
    aimPointValid = false;
    throwAngle = INITIAL_THROW_ANGLE;
    freeCameraEnabled = false;
    EnableCursor();
    SetupCamera();
}

int main()
{
    const int screenWidth = 1200;
    const int screenHeight = 800;

    InitWindow(
        screenWidth,
        screenHeight,
        "BULE"
    );

    SetExitKey(KEY_NULL);

    gUIFont = LoadFontEx("C:/Windows/Fonts/arialbd.ttf", 48, nullptr, 0);
    if (gUIFont.texture.id != 0)
        SetTextureFilter(gUIFont.texture, TEXTURE_FILTER_BILINEAR);

    InitSceneLighting();

    SetTargetFPS(60);

    if (!InitPhysics())
    {
        TraceLog(
            LOG_ERROR,
            "Blad inicjalizacji PhysX"
        );

        ShutdownPhysics();
        if (IsShaderValid(gLightingShader))
            UnloadShader(gLightingShader);

        if (gUIFont.texture.id != 0)
            UnloadFont(gUIFont);
        CloseWindow();

        return 1;
    }

    CreateGround();

    SetupCamera();

    bool paused = false;
    bool mainMenu = true;
    bool gameStarted = false;
    bool exitRequested = false;

    while (!WindowShouldClose() && !exitRequested)
    {
        float dt = GetFrameTime();

        if (gameStarted && !mainMenu && IsKeyPressed(KEY_ESCAPE))
            paused = !paused;

        bool gameFinished =
            player1Throws + player2Throws >= maxThrows * 2;

        if (gameStarted && !mainMenu && !paused)
        {

            if (dt > 1.0f / 30.0f)
                dt = 1.0f / 30.0f;

            if (IsKeyPressed(KEY_SPACE))
            {
                freeCameraEnabled = !freeCameraEnabled;

                if (freeCameraEnabled)
                {
                    DisableCursor();
                }
                else
                {
                    EnableCursor();
                    SetupCamera();
                }
            }

            if (freeCameraEnabled)
            {

                UpdateCamera(&camera, CAMERA_FREE);
            }
            else
            {

                UpdateThrowAngle();
            }

            Vector2 mouse = GetMousePosition();

            bool mouseOverPanel =
                mouse.x >= 900 &&
                mouse.x <= 1200 &&
                mouse.y >= 10 &&
                mouse.y <= 175;

            if (!freeCameraEnabled && !gameFinished && !mouseOverPanel)
            {
                Vector3 mousePoint;

                if (GetMouseGroundPosition(camera, mousePoint))
                {
                    aimPoint = mousePoint;
                    aimPointValid = true;
                }
                else
                {
                    aimPointValid = false;
                }
            }

            if (!freeCameraEnabled &&
                !gameFinished &&
                !waitingForBoule &&
                aimPointValid &&
                !mouseOverPanel &&
                IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            {
                if (!jackThrown)
                    ThrowJack();
                else
                    ThrowBoule();
            }

            gScene->simulate(dt);
            gScene->fetchResults(true);

            if (gJack)
            {
                PxTransform jackPose = gJack->getGlobalPose();
                jackPosition = Vector3{ jackPose.p.x, jackPose.p.y, jackPose.p.z };
            }

            if (waitingForBoule && pendingBoule)
            {
                PxVec3 linearVelocity = pendingBoule->getLinearVelocity();
                PxVec3 angularVelocity = pendingBoule->getAngularVelocity();

                float linearSpeed = linearVelocity.magnitude();
                float angularSpeed = angularVelocity.magnitude();

                if (linearSpeed < STOP_LINEAR_SPEED && angularSpeed < STOP_ANGULAR_SPEED)
                {
                    bouleStillTime += dt;

                    if (bouleStillTime >= STOP_CONFIRM_TIME)
                    {
                        pendingBoule->setLinearVelocity(PxVec3(0.0f));
                        pendingBoule->setAngularVelocity(PxVec3(0.0f));
                        pendingBoule->putToSleep();

                        waitingForBoule = false;
                        pendingBoule = nullptr;
                        bouleStillTime = 0.0f;

                        if (!pendingIsJack &&
                            player1Throws + player2Throws < maxThrows * 2)
                        {
                            currentPlayer = (currentPlayer == 1) ? 2 : 1;
                        }

                        pendingIsJack = false;
                    }
                }
                else
                {
                    bouleStillTime = 0.0f;
                }
            }

        }

        BeginDrawing();

        ClearBackground(
            Color{ 35, 38, 45, 255 }
        );

        if (gameStarted && !mainMenu)
        {
            BeginMode3D(camera);

            if (IsShaderValid(gLightingShader))
            {
                SetShaderValue(gLightingShader, gViewPositionLoc,
                    &camera.position, SHADER_UNIFORM_VEC3);
                BeginShaderMode(gLightingShader);
            }

            DrawCube(
                Vector3{ 0.0f, -GROUND_HALF_THICKNESS, 0.0f },
                GROUND_HALF_X * 2.0f,
                GROUND_HALF_THICKNESS * 2.0f,
                GROUND_HALF_Z * 2.0f,
                Color{ 160, 135, 100, 255 }
            );

            DrawCubeWires(
                Vector3{ 0.0f, -GROUND_HALF_THICKNESS, 0.0f },
                GROUND_HALF_X * 2.0f,
                GROUND_HALF_THICKNESS * 2.0f,
                GROUND_HALF_Z * 2.0f,
                DARKBROWN
            );

            DrawWalls();

            DrawJack();

            DrawBoules();

            if (aimPointValid && !gameFinished)
            {
                DrawAimPoint();
                DrawTrajectory();
            }

            if (IsShaderValid(gLightingShader))
                EndShaderMode();

            EndMode3D();

            DrawGameInterface();

        }
        else
        {

            const char* menuTitle = "BULE";
            DrawUIFontCentered(menuTitle, GetScreenWidth() / 2.0f, 190.0f, 58.0f, RAYWHITE);

            Rectangle playButton = { 450, 360, 300, 65 };
            Rectangle quitButton = { 450, 445, 300, 65 };
            Vector2 menuMouse = GetMousePosition();
            bool playHover = CheckCollisionPointRec(menuMouse, playButton);
            bool quitHover = CheckCollisionPointRec(menuMouse, quitButton);

            DrawRectangleRec(playButton, playHover ? DARKGREEN : GREEN);
            DrawRectangleRec(quitButton, quitHover ? MAROON : RED);
            DrawRectangleLinesEx(playButton, 2.0f, RAYWHITE);
            DrawRectangleLinesEx(quitButton, 2.0f, RAYWHITE);
            const char* playText = "GRAJ";
            const char* quitText = "WYJDZ Z GRY";
            DrawUIFontCentered(playText, playButton.x + playButton.width / 2.0f, 378.0f, 28.0f, RAYWHITE);
            DrawUIFontCentered(quitText, quitButton.x + quitButton.width / 2.0f, 463.0f, 28.0f, RAYWHITE);

            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            {
                if (playHover)
                {
                    ResetGameState();
                    gameStarted = true;
                    mainMenu = false;
                    paused = false;
                }
                else if (quitHover)
                    exitRequested = true;
            }
        }

        if (paused)
        {
            DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.68f));

            const char* pauseTitle = "PAUZA";
            DrawUIFontCentered(pauseTitle, GetScreenWidth() / 2.0f, 220.0f, 48.0f, RAYWHITE);

            Rectangle resumeButton = { 450, 315, 300, 60 };
            Rectangle menuButton = { 450, 390, 300, 60 };
            Rectangle exitButton = { 450, 465, 300, 60 };
            Vector2 pauseMouse = GetMousePosition();
            bool resumeHover = CheckCollisionPointRec(pauseMouse, resumeButton);
            bool menuHover = CheckCollisionPointRec(pauseMouse, menuButton);
            bool exitHover = CheckCollisionPointRec(pauseMouse, exitButton);

            DrawRectangleRec(resumeButton, resumeHover ? DARKGREEN : GREEN);
            DrawRectangleRec(menuButton, menuHover ? DARKBLUE : BLUE);
            DrawRectangleRec(exitButton, exitHover ? MAROON : RED);
            DrawRectangleLinesEx(resumeButton, 2.0f, RAYWHITE);
            DrawRectangleLinesEx(menuButton, 2.0f, RAYWHITE);
            DrawRectangleLinesEx(exitButton, 2.0f, RAYWHITE);

            const char* resumeText = "WZNOW";
            const char* menuText = "MENU GLOWNE";
            const char* exitText = "WYJDZ Z GRY";
            DrawUIFontCentered(resumeText, resumeButton.x + resumeButton.width / 2.0f, 331.0f, 28.0f, RAYWHITE);
            DrawUIFontCentered(menuText, menuButton.x + menuButton.width / 2.0f, 406.0f, 28.0f, RAYWHITE);
            DrawUIFontCentered(exitText, exitButton.x + exitButton.width / 2.0f, 481.0f, 28.0f, RAYWHITE);

            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            {
                if (resumeHover)
                    paused = false;
                else if (menuHover)
                {
                    paused = false;
                    mainMenu = true;
                    gameStarted = false;
                    freeCameraEnabled = false;
                    EnableCursor();
                }
                else if (exitHover)
                    exitRequested = true;
            }
        }

        EndDrawing();
    }

    if (freeCameraEnabled)
        EnableCursor();

    ShutdownPhysics();

    if (IsShaderValid(gLightingShader))
        UnloadShader(gLightingShader);

    if (gUIFont.texture.id != 0)
        UnloadFont(gUIFont);

    CloseWindow();

    return 0;
}
