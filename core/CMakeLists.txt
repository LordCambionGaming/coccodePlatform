# lordcambioncore ridotto per Coccode: solo i file del core riscritto
# da lordcambion realmente necessari. Niente glob: elenco esplicito,
# cosi' editor/shader/combattimento non rientrano in compilazione.
# Dettagli e motivazioni in ../PULIZIA_MANIFEST.md
project(lordcambioncore)

add_library(lordcambioncore STATIC
    Game.cpp
    Game.h
    Scene.cpp
    Scene.h
    Window.cpp
    Window.h
    View.cpp
    View.h
    Object.cpp
    Object.h
    RenderableObject.cpp
    RenderableObject.h
    Sprite.cpp
    Sprite.h
    AnimatedSprite.cpp
    AnimatedSprite.h
    FilledSprite.cpp
    FilledSprite.h
    TiledSprite.cpp
    TiledSprite.h
    UIScene.cpp
    UIScene.h
    Audio.cpp
    Audio.h
    Clipper.h
    Scheduler.h
    Singleton.h
)

target_include_directories(lordcambioncore PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../utils
    ${BOX2D_INCLUDE_DIR}
)
target_compile_definitions(lordcambioncore PUBLIC BOX2D_UTILS $<$<CONFIG:Debug>:DEBUG>)

target_link_libraries(lordcambioncore PUBLIC
    SDL2::SDL2
    SDL2_image::SDL2_image
    SDL2_mixer::SDL2_mixer
)
