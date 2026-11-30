
#include "HingedGate.h"
#include "GameState.h"
#include "rlgl.h"

#include "extensions/PxRevoluteJoint.h"
#include "extensions/PxRigidBodyExt.h"
#include <cmath>

static PxRigidStatic* gGateAnchor = nullptr;
static PxRigidDynamic* gGateActor = nullptr;
static PxRevoluteJoint* gGateJoint = nullptr;

static constexpr float gateX = 0.0f;
static constexpr float gateY = 0.30f;
static constexpr float gateZ = 0.0f;

static constexpr float gateHalfLength = 2.0f;
static constexpr float gateHalfThickness = 0.12f;
static constexpr float gateMass = 1.0f;
static constexpr float gateLimitAngle = 180.0f * DEG2RAD;
static constexpr float gateHingeZ = -gateHalfLength;

void CreateHingedGate()
{
    if (!gPhysics || !gScene || !gMaterial)
        return;

    PxVec3 gatePosition(gateX, gateY, gateZ);
    PxVec3 hingePosition(gateX, gateY, gateZ + gateHingeZ);

    gGateAnchor = gPhysics->createRigidStatic(PxTransform(hingePosition));

    if (!gGateAnchor)
        return;

    gGateActor = gPhysics->createRigidDynamic(PxTransform(gatePosition));

    if (!gGateActor)
    {
        gGateAnchor->release();
        gGateAnchor = nullptr;
        return;
    }

    PxShape* gateShape = gPhysics->createShape(
        PxBoxGeometry(gateHalfThickness, gateHalfThickness, gateHalfLength),
        *gMaterial
    );

    if (!gateShape)
    {
        gGateActor->release();
        gGateActor = nullptr;

        gGateAnchor->release();
        gGateAnchor = nullptr;

        return;
    }

    gGateActor->attachShape(*gateShape);
    gateShape->release();

    PxRigidBodyExt::updateMassAndInertia(*gGateActor, gateMass);

    gGateActor->setLinearDamping(0.3f);
    gGateActor->setAngularDamping(1.2f);

    gGateActor->setSolverIterationCounts(12, 8);

    gScene->addActor(*gGateAnchor);
    gScene->addActor(*gGateActor);

    PxQuat hingeRotation(PxPi / 2.0f, PxVec3(0.0f, 0.0f, 1.0f));

    PxTransform anchorFrame(PxVec3(0.0f), hingeRotation);
    PxTransform gateFrame(PxVec3(0.0f, 0.0f, gateHingeZ), hingeRotation);

    gGateJoint = PxRevoluteJointCreate(
        *gPhysics,
        gGateAnchor,
        anchorFrame,
        gGateActor,
        gateFrame
    );

    if (!gGateJoint)
    {
        gScene->removeActor(*gGateActor);
        gScene->removeActor(*gGateAnchor);

        gGateActor->release();
        gGateActor = nullptr;

        gGateAnchor->release();
        gGateAnchor = nullptr;

        return;
    }

    gGateJoint->setLimit(PxJointAngularLimitPair(-gateLimitAngle, gateLimitAngle));
    gGateJoint->setRevoluteJointFlag(PxRevoluteJointFlag::eLIMIT_ENABLED, true);
    gGateJoint->setRevoluteJointFlag(PxRevoluteJointFlag::eDRIVE_ENABLED, false);
    gGateJoint->setConstraintFlag(PxConstraintFlag::eVISUALIZATION, true);
}

void DrawHingedGate() {
    if (!gGateActor) return;

    PxTransform pose = gGateActor->getGlobalPose();
    PxQuat rotation = pose.q;

    float angle = 2.0f * acosf(fmaxf(-1.0f, fminf(1.0f, rotation.w)));
    float sinHalfAngle = sqrtf(fmaxf(0.0f, 1.0f - rotation.w * rotation.w));

    Vector3 rotationAxis = { 0.0f, 1.0f, 0.0f };

    if (sinHalfAngle > 0.0001f) {
        rotationAxis = { rotation.x / sinHalfAngle, rotation.y / sinHalfAngle, rotation.z / sinHalfAngle };
    }

    Vector3 position = { pose.p.x, pose.p.y, pose.p.z };

    rlPushMatrix();
    rlTranslatef(position.x, position.y, position.z);
    rlRotatef(angle * RAD2DEG, rotationAxis.x, rotationAxis.y, rotationAxis.z);
    DrawCube(Vector3{ 0.0f, 0.0f, 0.0f }, gateHalfThickness * 2.0f, gateHalfThickness * 2.0f, gateHalfLength * 2.0f, Color{ 120, 75, 35, 255 });
    rlPopMatrix();

    DrawSphere(Vector3{ gateX, gateY, gateZ + gateHingeZ }, 0.25f, DARKGRAY);
}

void DestroyHingedGate()
{
    if (gGateJoint)
    {
        gGateJoint->release();
        gGateJoint = nullptr;
    }

    if (gGateActor)
    {
        gScene->removeActor(*gGateActor);
        gGateActor->release();
        gGateActor = nullptr;
    }

    if (gGateAnchor)
    {
        gScene->removeActor(*gGateAnchor);
        gGateAnchor->release();
        gGateAnchor = nullptr;
    }
}

void ResetHingedGate() {
    if (!gGateActor) return;

    gGateActor->setGlobalPose(PxTransform(PxVec3(gateX, gateY, gateZ)));
    gGateActor->setLinearVelocity(PxVec3(0.0f));
    gGateActor->setAngularVelocity(PxVec3(0.0f));
    gGateActor->clearForce();
    gGateActor->clearTorque();
    gGateActor->wakeUp();
}
