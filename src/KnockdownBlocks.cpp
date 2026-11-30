
#include "KnockdownBlocks.h"
#include "GameState.h"
#include "rlgl.h"

#include <vector>
#include <cmath>

struct KnockdownBlock {
    PxRigidDynamic* actor = nullptr;
    Vector3 size = { 0.0f, 0.0f, 0.0f };
    PxTransform initialPose = PxTransform(PxIdentity);
};

static std::vector<KnockdownBlock> gBlocks;

static constexpr float blockHalfWidth = 0.40f;
static constexpr float blockHalfHeight = 0.35f;
static constexpr float blockHalfDepth = 0.35f;
static constexpr float blockMass = 0.05f;

static constexpr float blockBaseX = 3.0f;
static constexpr float blockBaseZ = 3.0f;
static constexpr float blockBaseY = blockHalfHeight;

static void CreateBlock(float x, float y, float z) {
    PxTransform initialPose(PxVec3(x, y, z));

    PxRigidDynamic* actor = gPhysics->createRigidDynamic(initialPose);
    if (!actor) return;

    PxShape* shape = gPhysics->createShape(PxBoxGeometry(blockHalfWidth, blockHalfHeight, blockHalfDepth), *gMaterial);
    if (!shape) {
        actor->release();
        return;
    }

    actor->attachShape(*shape);
    shape->release();

    PxRigidBodyExt::updateMassAndInertia(*actor, blockMass);
    actor->setLinearDamping(0.1f);
    actor->setAngularDamping(0.15f);
    actor->setSolverIterationCounts(12, 8);

    gScene->addActor(*actor);

    gBlocks.push_back({ actor, Vector3{ blockHalfWidth * 2.0f, blockHalfHeight * 2.0f, blockHalfDepth * 2.0f }, initialPose });
}

void CreateKnockdownBlocks() {
    if (!gPhysics || !gScene || !gMaterial) return;

    gBlocks.clear();

    float spacing = blockHalfDepth * 2.0f + 0.05f;

    CreateBlock(blockBaseX, blockBaseY, blockBaseZ - spacing);
    CreateBlock(blockBaseX, blockBaseY, blockBaseZ);
    CreateBlock(blockBaseX, blockBaseY, blockBaseZ + spacing);

    CreateBlock(blockBaseX, blockBaseY + blockHalfHeight * 2.0f + 0.05f, blockBaseZ - spacing * 0.5f);
    CreateBlock(blockBaseX, blockBaseY + blockHalfHeight * 2.0f + 0.05f, blockBaseZ + spacing * 0.5f);

    CreateBlock(blockBaseX, blockBaseY + blockHalfHeight * 4.0f + 0.10f, blockBaseZ);
}

void DrawKnockdownBlocks() {
    for (const KnockdownBlock& block : gBlocks) {
        if (!block.actor) continue;

        PxTransform pose = block.actor->getGlobalPose();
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
        DrawCube(Vector3{ 0.0f, 0.0f, 0.0f }, block.size.x, block.size.y, block.size.z, Color{ 135, 85, 45, 255 });
        DrawCubeWires(Vector3{ 0.0f, 0.0f, 0.0f }, block.size.x, block.size.y, block.size.z, DARKBROWN);
        rlPopMatrix();
    }
}

void ResetKnockdownBlocks() {
    for (KnockdownBlock& block : gBlocks) {
        if (!block.actor) continue;

        block.actor->setGlobalPose(block.initialPose);
        block.actor->setLinearVelocity(PxVec3(0.0f));
        block.actor->setAngularVelocity(PxVec3(0.0f));
        block.actor->clearForce();
        block.actor->clearTorque();
        block.actor->wakeUp();
    }
}

void DestroyKnockdownBlocks() {
    for (KnockdownBlock& block : gBlocks) {
        if (block.actor) {
            gScene->removeActor(*block.actor);
            block.actor->release();
            block.actor = nullptr;
        }
    }

    gBlocks.clear();
}
