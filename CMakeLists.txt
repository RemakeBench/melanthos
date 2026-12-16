cmake_minimum_required(VERSION 3.22)
if(NOT DEFINED CMAKE_CUDA_COMPILER AND NOT DEFINED ENV{CUDACXX} AND EXISTS "/usr/local/cuda/bin/nvcc")
    set(CMAKE_CUDA_COMPILER "/usr/local/cuda/bin/nvcc")
endif()
set(CMAKE_CUDA_ARCHITECTURES 86 CACHE STRING "CUDA architectures")
project(polis LANGUAGES CXX CUDA)
# CMake 3.22 may propagate CXX_STANDARD to CUDA while lacking nvcc's
# C++20 flag. Specify the standard explicitly for both compilers.
add_compile_options("$<$<COMPILE_LANGUAGE:CXX>:-std=c++20;-Wall;-Wextra>")

add_library(scene STATIC src/scene.cpp)
target_include_directories(scene PUBLIC src)
add_library(images STATIC src/image.cpp)
target_include_directories(images PUBLIC src)
add_executable(analyze src/analysis.cpp)
target_link_libraries(analyze PRIVATE images)
add_executable(sequence src/sequence.cpp src/sequence_mp4.cpp)
target_link_libraries(sequence PRIVATE images)
add_executable(score src/score/main.cpp src/score/cut.cpp src/score/instruments.cpp
                     src/score/mix.cpp src/score/measure.cpp)

# Stills and the film share one CUDA build and one camera edit. Keep the
# world registrars linked directly into render so none are discarded.
add_library(pipeline STATIC src/render.cu src/world/cameras.cpp)
target_compile_options(pipeline PRIVATE "$<$<COMPILE_LANGUAGE:CUDA>:--std=c++20;--use_fast_math;-lineinfo>")
target_link_libraries(pipeline PUBLIC scene images)
file(GLOB WORLD_MODULES CONFIGURE_DEPENDS src/world/*.cpp)
list(REMOVE_ITEM WORLD_MODULES "${CMAKE_CURRENT_SOURCE_DIR}/src/world/cameras.cpp")
add_executable(render src/main.cpp src/calibration.cpp src/world.cpp ${WORLD_MODULES})
target_link_libraries(render PRIVATE pipeline)
add_executable(film src/film.cpp)
target_link_libraries(film PRIVATE pipeline)

enable_testing()
add_executable(bvh_test tests/bvh.cpp)
target_link_libraries(bvh_test PRIVATE scene)
add_test(NAME bvh COMMAND bvh_test)
add_executable(image_test tests/image.cpp)
target_link_libraries(image_test PRIVATE images)
add_test(NAME image COMMAND image_test "${CMAKE_CURRENT_SOURCE_DIR}/refs")
add_library(test_kits STATIC src/world/geom.cpp src/world/architecture.cpp src/world/props.cpp)
target_link_libraries(test_kits PUBLIC scene)
foreach(kit geom architecture props)
    add_executable(${kit}_test tests/${kit}.cpp)
    target_link_libraries(${kit}_test PRIVATE test_kits)
    add_test(NAME ${kit} COMMAND ${kit}_test)
endforeach()
# This standalone probe requires a matching agora,market cache.
add_executable(market_check tests/market.cpp)
target_link_libraries(market_check PRIVATE scene)
# Checks the current camera registration and clearance against a full cache.
add_executable(director_check tests/director.cpp)
target_link_libraries(director_check PRIVATE pipeline)
# Invoke separately with a city cache for the theatre and market sightlines.
add_executable(sight_check tests/sight.cpp)
target_link_libraries(sight_check PRIVATE pipeline)
add_executable(acropolis_check tests/acropolis.cpp)
target_link_libraries(acropolis_check PRIVATE pipeline)
# Sample clearance between people and equipment around the working quay.
add_executable(quay_check tests/quay.cpp)
target_link_libraries(quay_check PRIVATE scene)
# Compare plant contacts against the same assembled cache as the moving eye.
foreach(site foot court lanes shade spur)
    add_executable(vegetation_${site} tests/vegetation_${site}.cpp)
    target_link_libraries(vegetation_${site} PRIVATE pipeline)
endforeach()
