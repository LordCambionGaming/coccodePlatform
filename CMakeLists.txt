cmake_minimum_required(VERSION 3.16)
project(Coccode)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Percorsi sul pc di lordcambion: Box2D in C:/Box2d, SDL in C:/SDL.
# Da Visual Studio si possono cambiare in CMakeSettings.json.
set(BOX2D_INCLUDE_DIR "C:/Box2d/box2d-main/include" CACHE PATH "Cartella include di Box2D (contiene box2d/box2d.h)")
set(BOX2D_LIB_RELEASE "C:/Box2d/build/src/Release/box2d.lib" CACHE FILEPATH "File box2d.lib Release")
set(BOX2D_LIB_DEBUG "C:/Box2d/build/src/Debug/box2d.lib" CACHE FILEPATH "File box2d.lib Debug (se vuoto usa Release)")

# Se i percorsi sopra non esistono, cerco io dentro C:/Box2d:
# prima la cartella con box2d/box2d.h, poi i file .lib di Box2D.
if(NOT EXISTS "${BOX2D_INCLUDE_DIR}/box2d/box2d.h")
    foreach(candidata "C:/Box2d/box2d-main/include" "C:/Box2d/include" "C:/Box2d")
        if(EXISTS "${candidata}/box2d/box2d.h")
            set(BOX2D_INCLUDE_DIR "${candidata}")
        endif()
    endforeach()
endif()
if(NOT EXISTS "${BOX2D_LIB_RELEASE}" OR NOT EXISTS "${BOX2D_LIB_DEBUG}")
    file(GLOB_RECURSE box2d_libs "C:/Box2d/*.lib")
    foreach(lib ${box2d_libs})
        string(TOLOWER "${lib}" lib_bassa)
        if(lib_bassa MATCHES "box2d" AND lib_bassa MATCHES "debug")
            set(BOX2D_LIB_DEBUG "${lib}")
        elseif(lib_bassa MATCHES "box2d")
            set(BOX2D_LIB_RELEASE "${lib}")
        endif()
    endforeach()
endif()
if(NOT EXISTS "${BOX2D_LIB_DEBUG}")
    set(BOX2D_LIB_DEBUG ${BOX2D_LIB_RELEASE})
endif()
message(STATUS "Box2D include: ${BOX2D_INCLUDE_DIR}")
message(STATUS "Box2D lib Debug: ${BOX2D_LIB_DEBUG}")
message(STATUS "Box2D lib Release: ${BOX2D_LIB_RELEASE}")

# SDL sta in C:/SDL, con le sottocartelle solite se ci sono.
list(APPEND CMAKE_PREFIX_PATH
    "C:/SDL" "C:/SDL/SDL2" "C:/SDL/SDL2_image" "C:/SDL/SDL2_mixer")

find_package(SDL2 REQUIRED)
find_package(SDL2_image REQUIRED)
find_package(SDL2_mixer REQUIRED)

# lordcambioncore ridotto ai soli file necessari (vedi PULIZIA_MANIFEST.md)
add_subdirectory(core)

# Taccuino del giocatore: modello e input (senza finestra) e disegno.
set(NOTEBOOK_SOURCES
    Coccode/Notebook/Notebook.cpp
    Coccode/Notebook/NotebookSerializer.cpp
    Coccode/Notebook/TextCursor.cpp
    Coccode/Notebook/DrawingTools.cpp
    Coccode/Notebook/NotebookController.cpp
)

add_executable(Coccode
    ${NOTEBOOK_SOURCES}
    Coccode/Notebook/NotebookAssets.cpp
    Coccode/Notebook/NotebookFont.cpp
    Coccode/Notebook/NotebookRenderer.cpp
    Coccode/Notebook/NotebookScene.cpp
    Coccode/InventoryScene.cpp
    Coccode/main.cpp
    Coccode/CoccodeGame.cpp
    Coccode/CoccodeGame.h
    Coccode/MenuScene.cpp
    Coccode/MenuScene.h
    Coccode/HubScene.cpp
    Coccode/PorcileScene.cpp
    Coccode/PorcileScene.h
    Coccode/PigPuzzle.h
    Coccode/PuzzleUI.cpp
    Coccode/PuzzleUI.h
    Coccode/GameHUDScene.cpp
    Coccode/GameHUDScene.h
    Coccode/HubScene.h
    Coccode/WorldMapScene.cpp
    Coccode/WorldMapScene.h
    Coccode/LevelData.cpp
    Coccode/LevelObject.cpp
    Coccode/LevelData.h
    Coccode/LevelObject.h
    Coccode/LevelObjectData.cpp
    Coccode/LevelObjectData.h
    Coccode/OutlinedTextStyle.cpp
    Coccode/OutlinedTextStyle.h
    Coccode/PlatformLevelScene.cpp
    Coccode/PlatformLevelScene.h
    Coccode/Draw.h
    Coccode/CoccodeActor.h
    Coccode/SpriteFactory.cpp
    Coccode/SpriteFactory.h
    Coccode/Inventory.h
    Coccode/DebugMacros.h
    Coccode/Controllers/InputManager.cpp
    Coccode/Controllers/InputManager.h
    Coccode/Controllers/PlatformController.cpp
    Coccode/Physics/PlatformPhysics.cpp
    Coccode/Physics/PlatformPhysics.h
    Coccode/Physics/PlatformDebugDraw.h
    Coccode/Controllers/PlatformController.h
    Coccode/Controllers/RoleplayController.cpp
    Coccode/Controllers/RoleplayController.h
)

target_include_directories(Coccode PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/Coccode
    ${CMAKE_CURRENT_SOURCE_DIR}/core
    ${CMAKE_CURRENT_SOURCE_DIR}/utils
    ${BOX2D_INCLUDE_DIR}
)
target_compile_definitions(Coccode PRIVATE BOX2D_UTILS $<$<CONFIG:Debug>:DEBUG>)

# Test del taccuino (facoltativi): -DCOCCODE_BUILD_TESTS=ON poi ctest.
option(COCCODE_BUILD_TESTS "Compila i test del taccuino" OFF)
if(COCCODE_BUILD_TESTS)
    enable_testing()
    add_executable(NotebookTests tests/NotebookTests.cpp ${NOTEBOOK_SOURCES})
    target_include_directories(NotebookTests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Coccode)
    target_link_libraries(NotebookTests PRIVATE lordcambioncore)
    add_test(NAME NotebookTests COMMAND NotebookTests)

    # Carica tutte le texture e disegna ogni schermata con un renderer software.
    add_executable(NotebookRenderTests tests/NotebookRenderTests.cpp ${NOTEBOOK_SOURCES}
        Coccode/Notebook/NotebookAssets.cpp
        Coccode/Notebook/NotebookFont.cpp
        Coccode/Notebook/NotebookRenderer.cpp)
    target_include_directories(NotebookRenderTests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Coccode)
    target_link_libraries(NotebookRenderTests PRIVATE lordcambioncore)
    add_test(NAME NotebookRenderTests COMMAND NotebookRenderTests
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
endif()

# I fogli sprite (Coccode e animali) devono stare vicino all'eseguibile
add_custom_command(TARGET Coccode POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/assets $<TARGET_FILE_DIR:Coccode>/assets)

target_link_libraries(Coccode PRIVATE
    lordcambioncore
    SDL2::SDL2main
    SDL2::SDL2
    SDL2_image::SDL2_image
    SDL2_mixer::SDL2_mixer
)
# Collego Box2D solo se i file .lib esistono davvero, altrimenti
# CMake si rompe con un errore poco chiaro su debug/optimized.
if(EXISTS "${BOX2D_LIB_DEBUG}" AND EXISTS "${BOX2D_LIB_RELEASE}")
    target_link_libraries(Coccode PRIVATE
        debug ${BOX2D_LIB_DEBUG}
        optimized ${BOX2D_LIB_RELEASE}
    )
elseif(EXISTS "${BOX2D_LIB_RELEASE}")
    target_link_libraries(Coccode PRIVATE ${BOX2D_LIB_RELEASE})
elseif(EXISTS "${BOX2D_LIB_DEBUG}")
    target_link_libraries(Coccode PRIVATE ${BOX2D_LIB_DEBUG})
else()
    message(FATAL_ERROR
        "Box2D non trovato in C:/Box2d: controlla che ci siano "
        "include/box2d/box2d.h e il file box2d.lib, poi rigenera CMake.")
endif()

# Comodita' per Visual Studio: Coccode parte da solo con F5 e la
# cartella di lavoro e' quella dell'eseguibile, dove stanno gli asset.
set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    PROPERTY VS_STARTUP_PROJECT Coccode)
set_target_properties(Coccode PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:Coccode>")
