
#pragma once

#include "raylib.h"
#include "PxPhysicsAPI.h"
#include "extensions/PxDefaultCpuDispatcher.h"

#include <vector>

using namespace physx;

inline constexpr float PHYS_GRAVITY = 9.81f;
inline constexpr float PHYS_STATIC_FRICTION = 0.8f;
inline constexpr float PHYS_DYNAMIC_FRICTION = 0.7f;
inline constexpr float PHYS_RESTITUTION = 0.3f;

inline constexpr float BOULE_RADIUS = 0.25f;
inline constexpr float JACK_RADIUS = 0.13f;
inline constexpr float BOULE_MASS = 1.0f;
inline constexpr float JACK_MASS = 0.6f;

inline constexpr float BOULE_LINEAR_DAMPING = 0.20f;
inline constexpr float BOULE_ANGULAR_DAMPING = 0.70f;
inline constexpr float JACK_LINEAR_DAMPING = 0.65f;
inline constexpr float JACK_ANGULAR_DAMPING = 1.0f;

inline constexpr float GROUND_HALF_X = 12.0f;
inline constexpr float GROUND_HALF_Z = 8.0f;
inline constexpr float GROUND_HALF_THICKNESS = 0.5f;
inline constexpr float WALL_HALF_THICKNESS = 0.15f;
inline constexpr float WALL_HALF_HEIGHT = 2.0f;
inline constexpr float MIN_THROW_DISTANCE = 0.5f;
inline constexpr float STOP_LINEAR_SPEED = 0.14f;
inline constexpr float STOP_ANGULAR_SPEED = 0.30f;
inline constexpr float STOP_CONFIRM_TIME = 0.45f;
inline constexpr int MAX_THROWS_PER_PLAYER = 3;
inline constexpr float INITIAL_THROW_ANGLE = 35.0f;
inline constexpr float MIN_THROW_ANGLE = 10.0f;
inline constexpr float MAX_THROW_ANGLE = 70.0f;
inline constexpr float THROW_ANGLE_SCROLL_STEP = 2.0f;
inline constexpr float BALL_START_X = 10.5f;
inline constexpr float AIM_LIMIT_X = 11.5f;
inline constexpr float AIM_LIMIT_Z = 7.5f;

enum class GroundSurface
{
    Grass,
    Sand,
    Gravel,
    Concrete
};

struct PlayerBoule
{
    PxRigidDynamic* actor = nullptr;
    int player = 0;
};

extern PxFoundation* gFoundation;
extern PxPhysics* gPhysics;
extern PxDefaultCpuDispatcher* gDispatcher;
extern PxScene* gScene;
extern PxMaterial* gMaterial;
extern PxMaterial* gGrassMaterial;
extern PxMaterial* gSandMaterial;
extern PxMaterial* gGravelMaterial;
extern PxMaterial* gConcreteMaterial;
extern PxRigidStatic* gGround;
extern PxShape* gGroundShape;
extern GroundSurface gCurrentGroundSurface;
extern PxRigidDynamic* gJack;

extern std::vector<PlayerBoule> boules;
extern PxRigidDynamic* pendingBoule;
extern float bouleStillTime;
extern bool waitingForBoule;
extern bool pendingIsJack;

extern int currentPlayer;
extern int player1Throws;
extern int player2Throws;
inline constexpr int maxThrows = MAX_THROWS_PER_PLAYER;

inline constexpr float bouleRadius = BOULE_RADIUS;
inline constexpr float jackRadius = JACK_RADIUS;

extern Vector3 bouleStart;
extern Vector3 jackPosition;
inline constexpr Vector3 jackStart = { BALL_START_X, JACK_RADIUS, 0.0f };
extern bool jackThrown;
extern float throwAngle;
inline constexpr float minAngle = MIN_THROW_ANGLE;
inline constexpr float maxAngle = MAX_THROW_ANGLE;
extern Vector3 aimPoint;
extern bool aimPointValid;

extern Camera3D camera;
extern bool freeCameraEnabled;
