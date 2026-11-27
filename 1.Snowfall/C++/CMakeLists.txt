cmake_minimum_required(VERSION 4.5)

set(CMAKE_CXX_MODULE_STD ON)

project(SnowFall VERSION 2.0.0)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_INTERPROCEDURAL_OPTIMIZATION TRUE)


if (MSVC)
    add_compile_options(/arch:AVX2)
else ()
    add_compile_options(-mavx2)
endif ()
add_compile_options(-O3)


add_executable(snowfall)
target_sources(snowfall
    PRIVATE
        src/main.cpp
    PRIVATE FILE_SET CXX_MODULES FILES
        src/particleengine.cppm
        src/avx2prng.cppm
        src/forwardlist.cppm
        src/signalwatcher.cppm
)


install(TARGETS snowfall
    RUNTIME DESTINATION "Snowfall"
)
