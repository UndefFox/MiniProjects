cmake_minimum_required(VERSION 3.24.1)

project(StochasticModel VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_INTERPROCEDURAL_OPTIMIZATION TRUE)



# ----- Packages required -----

find_package(Vulkan REQUIRED COMPONENTS glslc)



# ----- Additional commands -----

function(compile_shaders target_name)
    foreach(shader ${ARGN})
        get_filename_component(name ${shader} NAME)
        set(output "${CMAKE_CURRENT_BINARY_DIR}/CMakeFiles/${target_name}.dir/${shader}.spv")

        add_custom_command(OUTPUT ${output}
            COMMAND Vulkan::glslc -O "${CMAKE_CURRENT_SOURCE_DIR}/${shader}" -o ${output}
            DEPENDS ${shader})
        list(APPEND outputs ${output})
    endforeach()

    add_custom_target(${target_name} DEPENDS ${outputs} SOURCES ${ARGN})
    install(FILES ${outputs} DESTINATION "data/shaders")
endfunction()



# ----- Sources -----

add_library(globals)
target_sources(globals
    PRIVATE
        src/globals/globals.cpp src/globals/globals.h
)
target_include_directories(globals
    PUBLIC
        src
)

add_library(parser)
target_sources(parser
    PRIVATE
        src/parser/raiiwrapper.cpp src/parser/raiiwrapper.h
        src/parser/binary.hpp
)
target_include_directories(parser
    PUBLIC
        src
)

compile_shaders(shaders
    src/compute/shaders/model.comp
)

add_library(compute)
target_sources(compute
    PRIVATE
        src/compute/computepass.cpp src/compute/computepass.h
        src/compute/instance.cpp src/compute/instance.h
        src/compute/storage.cpp src/compute/storage.h
        src/compute/device.cpp src/compute/device.h
        src/compute/types.h
        src/compute/params.h
)
target_link_libraries(compute
    PRIVATE
        Vulkan::Vulkan
        globals
        parser
         ${CMAKE_DL_LIBS}
)
add_dependencies(compute
    shaders
)
target_include_directories(compute
    PUBLIC
        src
)

add_executable(stochasticmodel)
target_sources(stochasticmodel
    PRIVATE
        src/main.cpp
        src/rawimage.cpp src/rawimage.h
        src/estimator.cpp src/estimator.h
)
target_link_libraries(stochasticmodel
    PRIVATE
        compute
)


install(TARGETS stochasticmodel)
