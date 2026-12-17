cmake_minimum_required(VERSION 3.20)
project(theming_tui)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(ftxui
    GIT_REPOSITORY https://github.com/ArthurSonzogni/ftxui
    GIT_TAG v6.1.9
)
FetchContent_MakeAvailable(ftxui)

add_executable(program src/main.cpp)

target_link_libraries(program PRIVATE
    # Use the umbrella target (recommended)
    ftxui::screen
    ftxui::dom
    ftxui::component
)
