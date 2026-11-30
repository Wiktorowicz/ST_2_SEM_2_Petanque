
#include "GameState.h"

PxFoundation* gFoundation = nullptr;
PxPhysics* gPhysics = nullptr;
PxDefaultCpuDispatcher* gDispatcher = nullptr;
PxScene* gScene = nullptr;

PxMaterial* gMaterial = nullptr;
PxMaterial* gGrassMaterial = nullptr;
PxMaterial* gSandMaterial = nullptr;
PxMaterial* gGravelMaterial = nullptr;
PxMaterial* gConcreteMaterial = nullptr;

PxRigidStatic* gGround = nullptr;
PxShape* gGroundShape = nullptr;
GroundSurface gCurrentGroundSurface = GroundSurface::Concrete;

PxRigidDynamic* gJack = nullptr;

std::vector<PlayerBoule> boules;
PxRigidDynamic* pendingBoule = nullptr;
float bouleStillTime = 0.0f;
bool waitingForBoule = false;
bool pendingIsJack = false;

int currentPlayer = 1;
int player1Throws = 0;
int player2Throws = 0;

Vector3 bouleStart = { BALL_START_X, BOULE_RADIUS, 0.0f };
Vector3 jackPosition = { BALL_START_X, JACK_RADIUS, 0.0f };
bool jackThrown = false;
float throwAngle = INITIAL_THROW_ANGLE;
Vector3 aimPoint = { -5.0f, 0.0f, 0.0f };
bool aimPointValid = false;

Camera3D camera = { 0 };
bool freeCameraEnabled = false;
