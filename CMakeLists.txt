cmake_minimum_required(VERSION 3.20)

project(PhysXRaylib LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(RAYLIB_DIR "${CMAKE_SOURCE_DIR}/libraries/raylib")
set(PHYSX_DIR "${CMAKE_SOURCE_DIR}/libraries/physx")

set(PHYSX_LIB_DIR
    "${PHYSX_DIR}/bin/win.x86_64.vc143.md/release"
)

add_executable(PhysXRaylib
    src/main.cpp
    src/GameState.cpp
    src/PhysicsWorld.cpp
    src/GameLogic.cpp
    src/Renderer.cpp
    src/HingedGate.cpp
    src/KnockdownBlocks.cpp
)

target_include_directories(PhysXRaylib PRIVATE
    "${RAYLIB_DIR}/include"
    "${PHYSX_DIR}/include"
    "${CMAKE_SOURCE_DIR}/src"
)

target_link_libraries(PhysXRaylib PRIVATE
    "${RAYLIB_DIR}/lib/raylibdll.lib"

    "${PHYSX_LIB_DIR}/PhysX_64.lib"
    "${PHYSX_LIB_DIR}/PhysXCommon_64.lib"
    "${PHYSX_LIB_DIR}/PhysXFoundation_64.lib"
    "${PHYSX_LIB_DIR}/PhysXTask_static_64.lib"
    "${PHYSX_LIB_DIR}/LowLevelAABB_static_64.lib"
    "${PHYSX_LIB_DIR}/LowLevelDynamics_static_64.lib"
    "${PHYSX_LIB_DIR}/LowLevel_static_64.lib"
    "${PHYSX_LIB_DIR}/SceneQuery_static_64.lib"
    "${PHYSX_LIB_DIR}/SimulationController_static_64.lib"
    "${PHYSX_LIB_DIR}/PhysXExtensions_static_64.lib"

    winmm
    gdi32
    opengl32
    shell32
)

add_custom_command(TARGET PhysXRaylib POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
    "${RAYLIB_DIR}/lib/raylib.dll"
    "$<TARGET_FILE_DIR:PhysXRaylib>"
)

set(PHYSX_DLLS
    PhysX_64.dll
    PhysXCommon_64.dll
    PhysXFoundation_64.dll
    freeglut.dll
)

foreach(DLL ${PHYSX_DLLS})
    add_custom_command(TARGET PhysXRaylib POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${PHYSX_LIB_DIR}/${DLL}"
        "$<TARGET_FILE_DIR:PhysXRaylib>"
    )
endforeach()
