cmake_minimum_required(VERSION 3.15)
project(AMDDriverFolderDropper)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Define UNICODE and _UNICODE for wide character support
add_definitions(-DUNICODE -D_UNICODE)

# Add executable
add_executable(AMDDriverFolderDropper WIN32 main.cpp)

# Link Windows libraries
target_link_libraries(AMDDriverFolderDropper 
    user32
    gdi32
    shell32
    ole32
)

# Set subsystem to Windows (GUI application)
if(MSVC)
    set_target_properties(AMDDriverFolderDropper PROPERTIES
        LINK_FLAGS "/SUBSYSTEM:WINDOWS"
    )
endif()
