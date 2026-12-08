cmake_minimum_required(VERSION 3.28)
project(MySFMLProject LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Point CMake to your extracted SFML folder (not needed if installed via brew/apt)
set(SFML_DIR "C:/SFML/lib/cmake/SFML")

find_package(SFML 3 COMPONENTS Graphics Window System REQUIRED)

add_executable(main main.cpp)
target_link_libraries(main PRIVATE SFML::Graphics SFML::Window SFML::System)

# Automatically copy SFML DLLs to the output folder on Windows
if(WIN32)
    add_custom_command(
        TARGET main POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_RUNTIME_DLLS:main>
        $<TARGET_FILE_DIR:main>
        COMMAND_EXPAND_LISTS
    )
endif()
