
cmake_minimum_required(VERSION 3.28)

project(GalaxyExpress LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

FetchContent_Declare(
    SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG 3.1.0
    GIT_SHALLOW ON
)

FetchContent_MakeAvailable(SFML)

add_executable(GalaxyExpress
    src/main.cpp
    src/interface.cpp
    src/accounts.cpp
    src/data.cpp
    src/booking.cpp
    src/utilities.cpp
)

target_include_directories(GalaxyExpress PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)

target_link_libraries(GalaxyExpress PRIVATE
    SFML::Graphics
    SFML::Audio
)

# Assets are copied next to the exe. The data folder is NOT copied:
# the program finds the project's real data folder by itself.
add_custom_command(TARGET GalaxyExpress POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_SOURCE_DIR}/assets"
    "$<TARGET_FILE_DIR:GalaxyExpress>/assets"
)