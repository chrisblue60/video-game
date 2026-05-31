cmake_minimum_required(VERSION 3.20)
project(engine_prototype LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

enable_testing()

set(SDL_LINKED OFF)
set(SDL_RUNTIME_TARGET "")
set(SDL_TARGETS "")
set(SDL_VERSION_DEFINITION "")

find_package(SDL2 QUIET CONFIG)
if(NOT SDL2_FOUND)
  find_package(SDL2 QUIET)
endif()

if(SDL2_FOUND)
  if(TARGET SDL2::SDL2)
    list(APPEND SDL_TARGETS SDL2::SDL2)
    set(SDL_RUNTIME_TARGET SDL2::SDL2)
  endif()
  if(TARGET SDL2::SDL2main)
    list(APPEND SDL_TARGETS SDL2::SDL2main)
  endif()
  set(SDL_VERSION_DEFINITION ENGINE_USE_SDL2=1)
  set(SDL_LINKED ON)
endif()

if(NOT SDL_LINKED)
  find_package(SDL3 QUIET CONFIG)
  if(SDL3_FOUND AND TARGET SDL3::SDL3)
    list(APPEND SDL_TARGETS SDL3::SDL3)
    set(SDL_RUNTIME_TARGET SDL3::SDL3)
    set(SDL_VERSION_DEFINITION ENGINE_USE_SDL3=1)
    set(SDL_LINKED ON)
  endif()
endif()

set(ENGINE_CORE_SOURCES
    src/core/Engine.cpp
    src/core/GameLoop.cpp
    src/core/EngineConfigLoader.cpp
    src/core/WorldClock.cpp
    src/core/SubsystemPipeline.cpp
    src/core/EntityManager.cpp
    src/core/ObjectPermanence.cpp
    src/core/TransformStore.cpp
    src/core/VelocityStore.cpp
    src/core/GravityStore.cpp
    src/core/ColliderStore.cpp
    src/core/World.cpp
    src/core/PhysicsRules.cpp
    src/subsystems/Renderer.cpp
    src/subsystems/Physics.cpp
    src/subsystems/WorldSim.cpp)

add_library(engine_core STATIC ${ENGINE_CORE_SOURCES})
target_include_directories(engine_core PUBLIC src)

set(ENGINE_RENDERING_SOURCES
    src/rendering/BitmapFont.cpp
    src/rendering/GltfMeshLoader.cpp
    src/rendering/NullRenderBackend.cpp)
if(SDL_LINKED)
  list(APPEND ENGINE_RENDERING_SOURCES src/rendering/OpenGLRenderBackend.cpp)
endif()

add_library(engine_rendering STATIC ${ENGINE_RENDERING_SOURCES})
target_include_directories(engine_rendering PUBLIC src)
if(WIN32)
  target_link_libraries(engine_rendering PUBLIC opengl32)
endif()
if(SDL_LINKED)
  target_link_libraries(engine_rendering PUBLIC ${SDL_TARGETS})
  target_compile_definitions(engine_rendering PUBLIC ENGINE_ENABLE_OPENGL=1)
  if(SDL_VERSION_DEFINITION)
    target_compile_definitions(engine_rendering PUBLIC ${SDL_VERSION_DEFINITION})
  endif()
endif()

set(ENGINE_SIMULATION_SOURCES
    src/simulation/MaterialWorld.cpp
    src/simulation/MaterialCrafting.cpp
    src/simulation/LegacyMaterialBridge.cpp)

add_library(engine_simulation STATIC ${ENGINE_SIMULATION_SOURCES})
target_include_directories(engine_simulation PUBLIC src)

set(ENGINE_CONTENT_SOURCES
    src/content/AssetCatalog.cpp
    src/content/AssetManifest.cpp
    src/content/SliceContent.cpp)

add_library(engine_content STATIC ${ENGINE_CONTENT_SOURCES})
target_include_directories(engine_content PUBLIC src)
target_link_libraries(engine_content PUBLIC engine_simulation)

set(VERTICAL_SLICE_SOURCES
    src/playtest/PlaytestSimulation.cpp
    src/playtest/ActionRules.cpp
    src/playtest/BulletRules.cpp
    src/playtest/EnemyRules.cpp
    src/playtest/PropInteractionRules.cpp
    src/playtest/RenderStyleLibrary.cpp
    src/playtest/VisualRules.cpp)

add_library(vertical_slice STATIC ${VERTICAL_SLICE_SOURCES})
target_include_directories(vertical_slice PUBLIC src)
target_link_libraries(vertical_slice PUBLIC engine_core engine_content engine_simulation)

add_executable(engine_prototype src/main.cpp)
target_link_libraries(engine_prototype PRIVATE engine_core)

function(add_engine_test target link_library)
  add_executable(${target} ${ARGN})
  target_link_libraries(${target} PRIVATE ${link_library})
  add_test(NAME ${target} COMMAND ${target})
  set_tests_properties(${target} PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
endfunction()

add_engine_test(world_clock_tests engine_core tests/WorldClockTests.cpp)
add_engine_test(engine_config_loader_tests engine_core tests/EngineConfigLoaderTests.cpp)
add_engine_test(subsystem_pipeline_tests engine_core tests/SubsystemPipelineTests.cpp)
add_engine_test(world_tests engine_core tests/WorldTests.cpp)
add_engine_test(physics_rules_tests engine_core tests/PhysicsRulesTests.cpp)
add_engine_test(object_permanence_tests engine_core tests/ObjectPermanenceTests.cpp)
add_engine_test(material_world_tests engine_simulation tests/MaterialWorldTests.cpp)
add_engine_test(playtest_simulation_tests vertical_slice tests/PlaytestSimulationTests.cpp)
add_engine_test(asset_catalog_tests engine_content tests/AssetCatalogTests.cpp)
add_engine_test(asset_manifest_tests engine_content tests/AssetManifestTests.cpp)
add_engine_test(gltf_mesh_loader_tests engine_rendering tests/GltfMeshLoaderTests.cpp)
add_engine_test(render_backend_tests engine_rendering tests/RenderBackendTests.cpp)
add_engine_test(bitmap_font_tests engine_rendering tests/BitmapFontTests.cpp)

option(ENABLE_PLAYTEST_SDL "Build SDL playtest executable" ON)
if(ENABLE_PLAYTEST_SDL)
  if(NOT SDL_LINKED)
    message(FATAL_ERROR "ENABLE_PLAYTEST_SDL requires SDL2 or SDL3. Install SDL or use the vcpkg manifest dependency.")
  endif()

  add_executable(engine_playtest
      src/playtest/main_playtest.cpp
      src/playtest/PlaytestApp.cpp
      src/playtest/PlaytestInput.cpp
      src/playtest/SdlDebugRenderer.cpp
      src/audio/SdlAudioBackend.cpp)
  target_link_libraries(engine_playtest PRIVATE vertical_slice engine_rendering)
  if(SDL_VERSION_DEFINITION)
    target_compile_definitions(engine_playtest PRIVATE ${SDL_VERSION_DEFINITION})
  endif()

  if(WIN32)
    target_compile_definitions(engine_playtest PRIVATE NOMINMAX)
  endif()

  if(SDL_RUNTIME_TARGET)
    add_custom_command(TARGET engine_playtest POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "$<TARGET_FILE:${SDL_RUNTIME_TARGET}>"
                "$<TARGET_FILE_DIR:engine_playtest>")
  endif()
endif()
