#include "PhysicsWorld.h"
#include "GameState.h"

#include "extensions/PxDefaultAllocator.h"
#include "extensions/PxDefaultErrorCallback.h"
#include "extensions/PxDefaultCpuDispatcher.h"
#include "extensions/PxDefaultSimulationFilterShader.h"
#include "extensions/PxRigidBodyExt.h"

static PxDefaultAllocator gAllocator;
static PxDefaultErrorCallback gErrorCallback;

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
