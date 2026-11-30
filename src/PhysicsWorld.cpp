
#include "PhysicsWorld.h"
#include "GameState.h"
#include <cmath>

#include "extensions/PxDefaultAllocator.h"
#include "extensions/PxDefaultErrorCallback.h"
#include "extensions/PxDefaultCpuDispatcher.h"
#include "extensions/PxDefaultSimulationFilterShader.h"
#include "extensions/PxRigidBodyExt.h"

static PxDefaultAllocator gAllocator;
static PxDefaultErrorCallback gErrorCallback;

bool InitPhysics()
{
    gFoundation = PxCreateFoundation(PX_PHYSICS_VERSION, gAllocator, gErrorCallback);

    if (!gFoundation) return false;

    gPhysics = PxCreatePhysics(PX_PHYSICS_VERSION, *gFoundation, PxTolerancesScale(), true, nullptr);

    if (!gPhysics) return false;

    gDispatcher = PxDefaultCpuDispatcherCreate(2);

    if (!gDispatcher) return false;

    PxSceneDesc sceneDesc(gPhysics->getTolerancesScale());

    sceneDesc.gravity = PxVec3(0.0f, -PHYS_GRAVITY, 0.0f);
    sceneDesc.cpuDispatcher = gDispatcher;
    sceneDesc.filterShader = PxDefaultSimulationFilterShader;

    gScene = gPhysics->createScene(sceneDesc);

    if (!gScene) return false;

    gMaterial = gPhysics->createMaterial(PHYS_STATIC_FRICTION, PHYS_DYNAMIC_FRICTION, PHYS_RESTITUTION);
    gGrassMaterial = gPhysics->createMaterial(1.0f, 0.9f, 0.10f);
    gSandMaterial = gPhysics->createMaterial(1.3f, 1.1f, 0.03f);
    gGravelMaterial = gPhysics->createMaterial(0.55f, 0.45f, 0.20f);
    gConcreteMaterial = gPhysics->createMaterial(0.65f, 0.50f, 0.35f);

    if (!gMaterial || !gGrassMaterial || !gSandMaterial || !gGravelMaterial || !gConcreteMaterial)
        return false;

    return true;
}

void CreateWall(float x, float y, float z, float halfWidth, float halfHeight, float halfDepth)
{
    PxRigidStatic* wall = gPhysics->createRigidStatic(PxTransform(PxVec3(x, y, z)));

    if (!wall) return;

    PxShape* shape = gPhysics->createShape(PxBoxGeometry(halfWidth, halfHeight, halfDepth), *gMaterial);

    if (!shape)
    {
        wall->release();
        return;
    }

    wall->setActorFlag(PxActorFlag::eDISABLE_SIMULATION, false);
    wall->attachShape(*shape);
    shape->release();
    gScene->addActor(*wall);
}

void CreateGround()
{
    gGround = gPhysics->createRigidStatic(PxTransform(PxVec3(0.0f, -GROUND_HALF_THICKNESS, 0.0f)));

    if (!gGround) return;

    gGroundShape = gPhysics->createShape(
        PxBoxGeometry(GROUND_HALF_X, GROUND_HALF_THICKNESS, GROUND_HALF_Z),
        *gConcreteMaterial
    );

    if (!gGroundShape)
    {
        gGround->release();
        gGround = nullptr;
        return;
    }

    gGround->attachShape(*gGroundShape);
    gGroundShape->release();
    gScene->addActor(*gGround);

    SetGroundSurface(GroundSurface::Concrete);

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

void SetGroundSurface(GroundSurface surface)
{
    if (!gGroundShape) return;

    PxMaterial* selectedMaterial = gConcreteMaterial;

    switch (surface)
    {
    case GroundSurface::Grass:
        selectedMaterial = gGrassMaterial;
        break;

    case GroundSurface::Sand:
        selectedMaterial = gSandMaterial;
        break;

    case GroundSurface::Gravel:
        selectedMaterial = gGravelMaterial;
        break;

    case GroundSurface::Concrete:
        selectedMaterial = gConcreteMaterial;
        break;
    }

    if (!selectedMaterial) return;

    gGroundShape->setMaterials(&selectedMaterial, 1);
    gCurrentGroundSurface = surface;
}

const char* GetGroundSurfaceName()
{
    switch (gCurrentGroundSurface)
    {
    case GroundSurface::Grass:
        return "TRAWA";

    case GroundSurface::Sand:
        return "PIASEK";

    case GroundSurface::Gravel:
        return "ZWIR";

    case GroundSurface::Concrete:
        return "BETON";
    }

    return "BETON";
}

Color GetGroundSurfaceColor()
{
    switch (gCurrentGroundSurface)
    {
    case GroundSurface::Grass:
        return Color{ 75, 135, 65, 255 };

    case GroundSurface::Sand:
        return Color{ 190, 160, 115, 255 };

    case GroundSurface::Gravel:
        return Color{ 115, 110, 100, 255 };

    case GroundSurface::Concrete:
        return Color{ 105, 110, 115, 255 };
    }

    return Color{ 105, 110, 115, 255 };
}

void CreateJack()
{
    gJack = gPhysics->createRigidDynamic(PxTransform(PxVec3(jackStart.x, jackStart.y, jackStart.z)));

    if (!gJack) return;

    PxShape* shape = gPhysics->createShape(PxSphereGeometry(jackRadius), *gMaterial);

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


void ApplyRollingResistanceToActor(PxRigidDynamic* actor, float radius, float resistance, float dt)
{
    if (!actor || actor->isSleeping() || dt <= 0.0f) return;

    PxVec3 velocity = actor->getLinearVelocity();
    PxVec3 position = actor->getGlobalPose().p;

    if (position.y > radius + 0.04f || fabsf(velocity.y) > 0.25f) return;

    PxVec3 horizontalVelocity(velocity.x, 0.0f, velocity.z);
    float speed = horizontalVelocity.magnitude();

    if (speed < 0.05f) return;

    PxVec3 direction = horizontalVelocity.getNormalized();

    float mass = actor->getMass();
    float resistanceForce = mass * PHYS_GRAVITY * resistance;

    float maxForce = mass * speed / dt;

    if (resistanceForce > maxForce)
        resistanceForce = maxForce;

    actor->addForce(-direction * resistanceForce, PxForceMode::eFORCE);
}

void ApplyRollingResistance(float dt)
{
    float resistance = 0.04f;

    switch (gCurrentGroundSurface)
    {
    case GroundSurface::Grass:
        resistance = 0.20f;
        break;

    case GroundSurface::Sand:
        resistance = 0.45f;
        break;

    case GroundSurface::Gravel:
        resistance = 0.12f;
        break;

    case GroundSurface::Concrete:
        resistance = 0.04f;
        break;
    }

    for (PlayerBoule& boule : boules)
    {
        ApplyRollingResistanceToActor(boule.actor, BOULE_RADIUS, resistance, dt);
    }

    ApplyRollingResistanceToActor(gJack, JACK_RADIUS, resistance, dt);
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

    if (gGround)
    {
        gScene->removeActor(*gGround);
        gGround->release();
        gGround = nullptr;
        gGroundShape = nullptr;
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

    if (gGrassMaterial)
    {
        gGrassMaterial->release();
        gGrassMaterial = nullptr;
    }

    if (gSandMaterial)
    {
        gSandMaterial->release();
        gSandMaterial = nullptr;
    }

    if (gGravelMaterial)
    {
        gGravelMaterial->release();
        gGravelMaterial = nullptr;
    }

    if (gConcreteMaterial)
    {
        gConcreteMaterial->release();
        gConcreteMaterial = nullptr;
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
