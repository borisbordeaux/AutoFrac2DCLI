cmake_minimum_required(VERSION 3.22)
project(AutoFrac2DCLI)

set(CMAKE_CXX_STANDARD 17)

file(GLOB_RECURSE LIB_SRC
        "src/fractal/*.cpp"
        "src/utils/*.cpp"
)

add_library(AutoFrac2DLib STATIC ${LIB_SRC})

target_include_directories(AutoFrac2DLib PUBLIC include)

target_compile_options(AutoFrac2DLib PRIVATE -Wall -Wextra -Werror)

add_executable(AutoFrac2DCLI src/main.cpp)

target_link_libraries(AutoFrac2DCLI PRIVATE AutoFrac2DLib)

target_include_directories(AutoFrac2DCLI PRIVATE include)

target_compile_options(AutoFrac2DCLI PRIVATE -Wall -Wextra -Werror)
