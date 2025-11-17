cmake_minimum_required(VERSION 3.22)
project(AutoFrac-CLI)

set(CMAKE_CXX_STANDARD 17)

file(GLOB_RECURSE FILES "src/*.cpp")
file(GLOB_RECURSE MSS "vendor/MassSpringSystem/src/*.cpp")

add_executable(AutoFrac-CLI ${FILES} ${MSS})

target_include_directories(AutoFrac-CLI PUBLIC "include/autofrac-cli" "vendor/MassSpringSystem/include")

target_compile_options(AutoFrac-CLI PRIVATE -Wall -Wextra -Werror)
