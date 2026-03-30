cmake_minimum_required(VERSION 3.16)
project(TokenIDE VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# pugixml (bundled)
add_library(pugixml STATIC third_party/pugixml/pugixml.cpp)
target_include_directories(pugixml PUBLIC third_party/pugixml)

# Core library
add_library(tokenide_core STATIC
    src/hex_helper.cpp
    src/token_data.cpp
    src/var8x.cpp
    src/prog8x.cpp
    src/appvar8x.cpp
    src/pic8x.cpp
    src/real_data.cpp
    src/real_list.cpp
    src/preprocessor.cpp
    src/sprite.cpp
    src/bit_stream.cpp
    src/project.cpp
)
target_include_directories(tokenide_core PUBLIC include)
target_link_libraries(tokenide_core PUBLIC pugixml)

# CLI executable
add_executable(tokenide src/main.cpp)
target_link_libraries(tokenide PRIVATE tokenide_core)

# Install
install(TARGETS tokenide RUNTIME DESTINATION bin)
install(DIRECTORY tokens/ DESTINATION share/tokenide/tokens)
