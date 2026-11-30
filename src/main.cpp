#include "GameState.h"
#include "PhysicsWorld.h"
#include "GameLogic.h"
#include "Renderer.h"
#include "HingedGate.h"
#include "KnockdownBlocks.h"



#include <cmath>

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
    CreateHingedGate();
    CreateKnockdownBlocks();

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

        bool gameFinished = jackThrown && player1Throws + player2Throws >= maxThrows * 2;

        if (gameStarted && !mainMenu && !paused)
        {

            if (dt > 1.0f / 30.0f)
                dt = 1.0f / 30.0f;


            if (IsKeyPressed(KEY_ONE))
                SetGroundSurface(GroundSurface::Grass);

            if (IsKeyPressed(KEY_TWO))
                SetGroundSurface(GroundSurface::Sand);

            if (IsKeyPressed(KEY_THREE))
                SetGroundSurface(GroundSurface::Gravel);

            if (IsKeyPressed(KEY_FOUR))
                SetGroundSurface(GroundSurface::Concrete);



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

            ApplyRollingResistance(dt);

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
                UpdateLightingViewPosition(camera.position);
                BeginShaderMode(gLightingShader);
            }

            const float groundSegmentDepth = (GROUND_HALF_Z * 2.0f) / 3.0f;
            const float groundSegmentOffset = groundSegmentDepth;


            DrawCube(
                Vector3{ 0.0f, -GROUND_HALF_THICKNESS, 0.0f },
                GROUND_HALF_X * 2.0f,
                GROUND_HALF_THICKNESS * 2.0f,
                GROUND_HALF_Z * 2.0f,
                GetGroundSurfaceColor()
            );

            DrawCubeWires(
                Vector3{ 0.0f, -GROUND_HALF_THICKNESS, 0.0f },
                GROUND_HALF_X * 2.0f,
                GROUND_HALF_THICKNESS * 2.0f,
                GROUND_HALF_Z * 2.0f,
                DARKBROWN
            );


            DrawWalls();

            DrawHingedGate();

            DrawKnockdownBlocks();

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

            if (gameFinished && !waitingForBoule) {
                EndGameAction endGameAction = DrawEndGameScreen();

                if (endGameAction == EndGameAction::Restart) {
                    ResetGameState();
                    ResetHingedGate();
                    ResetKnockdownBlocks();

                    gameStarted = true;
                    mainMenu = false;
                    paused = false;
                }
                else if (endGameAction == EndGameAction::MainMenu) {
                    ResetGameState();
                    ResetHingedGate();
                    ResetKnockdownBlocks();

                    gameStarted = false;
                    mainMenu = true;
                    paused = false;
                    freeCameraEnabled = false;
                    EnableCursor();
                }
            }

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
                if (playHover) {
                    ResetGameState();
                    ResetHingedGate();
                    ResetKnockdownBlocks();

                    gameStarted = true;
                    mainMenu = false;
                    paused = false;
                }
                else if (quitHover)
                    exitRequested = true;
            }
        }

        if (paused) {
            DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.68f));

            DrawUIFontCentered("PAUZA", GetScreenWidth() / 2.0f, 220.0f, 48.0f, RAYWHITE);

            Rectangle resumeButton = { 450, 295, 300, 55 };
            Rectangle restartButton = { 450, 360, 300, 55 };
            Rectangle menuButton = { 450, 425, 300, 55 };
            Rectangle exitButton = { 450, 490, 300, 55 };

            Vector2 pauseMouse = GetMousePosition();

            bool resumeHover = CheckCollisionPointRec(pauseMouse, resumeButton);
            bool restartHover = CheckCollisionPointRec(pauseMouse, restartButton);
            bool menuHover = CheckCollisionPointRec(pauseMouse, menuButton);
            bool exitHover = CheckCollisionPointRec(pauseMouse, exitButton);

            DrawRectangleRec(resumeButton, resumeHover ? DARKGREEN : GREEN);
            DrawRectangleRec(restartButton, restartHover ? DARKGRAY : GRAY);
            DrawRectangleRec(menuButton, menuHover ? DARKBLUE : BLUE);
            DrawRectangleRec(exitButton, exitHover ? MAROON : RED);

            DrawRectangleLinesEx(resumeButton, 2.0f, RAYWHITE);
            DrawRectangleLinesEx(restartButton, 2.0f, RAYWHITE);
            DrawRectangleLinesEx(menuButton, 2.0f, RAYWHITE);
            DrawRectangleLinesEx(exitButton, 2.0f, RAYWHITE);

            DrawUIFontCentered("WZNOW", resumeButton.x + resumeButton.width / 2.0f, resumeButton.y + 13.0f, 26.0f, RAYWHITE);
            DrawUIFontCentered("RESTART", restartButton.x + restartButton.width / 2.0f, restartButton.y + 13.0f, 26.0f, RAYWHITE);
            DrawUIFontCentered("MENU GLOWNE", menuButton.x + menuButton.width / 2.0f, menuButton.y + 13.0f, 26.0f, RAYWHITE);
            DrawUIFontCentered("WYJDZ Z GRY", exitButton.x + exitButton.width / 2.0f, exitButton.y + 13.0f, 26.0f, RAYWHITE);

            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                if (resumeHover) {
                    paused = false;
                }
                else if (restartHover) {
                    ResetGameState();
                    ResetHingedGate();
                    ResetKnockdownBlocks();

                    gameStarted = true;
                    mainMenu = false;
                    paused = false;
                    freeCameraEnabled = false;
                    EnableCursor();
                }
                else if (menuHover) {
                    ResetGameState();
                    ResetHingedGate();
                    ResetKnockdownBlocks();

                    paused = false;
                    mainMenu = true;
                    gameStarted = false;
                    freeCameraEnabled = false;
                    EnableCursor();
                }
                else if (exitHover) {
                    exitRequested = true;
                }
            }
        }

        EndDrawing();
    }

    if (freeCameraEnabled)
        EnableCursor();

    DestroyKnockdownBlocks();
    DestroyHingedGate();
    ShutdownPhysics();

    if (IsShaderValid(gLightingShader))
        UnloadShader(gLightingShader);

    if (gUIFont.texture.id != 0)
        UnloadFont(gUIFont);

    CloseWindow();

    return 0;
}
