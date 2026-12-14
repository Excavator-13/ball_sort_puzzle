cmake_minimum_required(VERSION 3.21)

project(FireworksShopDemo VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets Test)
qt_standard_project_setup()

add_library(fireworks_core STATIC
    src/core/Board.cpp
    src/core/Challenge.cpp
    src/core/LevelGenerator.cpp
    src/core/Levels.cpp
    src/core/Progress.cpp
)
target_include_directories(fireworks_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

add_library(fireworks_persistence STATIC
    src/persistence/SaveStore.cpp
)
target_link_libraries(fireworks_persistence PUBLIC fireworks_core Qt6::Core)
target_include_directories(fireworks_persistence PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

add_library(fireworks_ui STATIC
    src/ui/Theme.cpp
    src/ui/MiniBoardWidget.cpp
    src/ui/FireworksPainter.cpp
    src/ui/FireworksWidget.cpp
    src/ui/SortingBoardWidget.cpp
    src/ui/OrderDeskPage.cpp
    src/ui/SortingPage.cpp
    src/ui/ShopPage.cpp
    src/ui/SettlementPage.cpp
    src/ui/MainWindow.cpp
)
qt_add_resources(fireworks_ui festival_art PREFIX "/" FILES
    assets/lantern.png assets/workshop.png assets/paper.png assets/festival.png)
target_link_libraries(fireworks_ui PUBLIC fireworks_core fireworks_persistence Qt6::Widgets)
target_include_directories(fireworks_ui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

if(APPLE)
    qt_add_executable(fireworks_shop MACOSX_BUNDLE
        src/app/main.cpp
    )
else()
    qt_add_executable(fireworks_shop
        src/app/main.cpp
    )
endif()
target_link_libraries(fireworks_shop PRIVATE fireworks_ui)

if(APPLE)
    set_target_properties(fireworks_shop PROPERTIES
        MACOSX_BUNDLE_BUNDLE_NAME "FireworksShop"
        MACOSX_BUNDLE_GUI_IDENTIFIER "com.fireworksshop.demo"
        MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
    )
endif()

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
