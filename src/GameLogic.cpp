#include "GameLogic.h"
#include "GameState.h"
#include "PhysicsWorld.h"
#include "Renderer.h"

#include <cmath>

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
