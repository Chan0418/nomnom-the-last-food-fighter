cmake_minimum_required(VERSION 3.20)
project(NomnomTheLastFoodFighter LANGUAGES CXX)
set(NOMNOM_DATA
  src/app/gameData.cpp
  src/render/screens/mainMenu.cpp
  src/render/screens/winScreen.cpp
  src/gameplay/levels/tutorial.cpp
  src/gameplay/levels/levelOne.cpp
  src/gameplay/levels/levelTwo.cpp
  src/render/screens/loseScreen.cpp
  src/render/screens/settings.cpp
  src/render/screens/pauseMenu.cpp
  src/render/screens/intro.cpp
)

add_executable(Nomnom
  src/main.cpp
  src/app/gameApp.cpp
  src/app/game.cpp
  src/app/introVideo.cpp
  src/app/progress.cpp
  src/assets/gameAssets.cpp
  src/audio/gameAudio.cpp
  src/gameplay/collision.cpp
  src/gameplay/eventRules.cpp
  src/gameplay/playerGameplay.cpp
  src/gameplay/enemyGameplay.cpp
  src/gameplay/hazards.cpp
  src/gameplay/gameWorld.cpp
  src/input/gameInput.cpp
  src/render/gameRender.cpp
  src/render/foodHud.cpp
  ${NOMNOM_DATA}
)
target_include_directories(Nomnom PRIVATE src/app)
target_compile_features(Nomnom PRIVATE cxx_std_17)
target_compile_definitions(Nomnom PRIVATE NOMINMAX UNICODE _UNICODE)
if(MSVC)
  # Use a standard main() without opening a console window.
  set_property(TARGET Nomnom PROPERTY WIN32_EXECUTABLE TRUE)
  target_link_options(Nomnom PRIVATE /ENTRY:mainCRTStartup)
  target_compile_options(Nomnom PRIVATE /utf-8 /bigobj)
  set_property(TARGET Nomnom PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
  set_source_files_properties(${NOMNOM_DATA} PROPERTIES COMPILE_OPTIONS /Od)
endif()
target_link_libraries(Nomnom PRIVATE gdiplus winmm mfplay ole32 d2d1 dwrite)
set_target_properties(Nomnom PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/bin"
  VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
