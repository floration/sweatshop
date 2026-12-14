cmake_minimum_required(VERSION 3.20)
project(UniverseBox LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

if(MSVC)
  # C4244/C4305: the shared core relies on GLSL-style implicit double->float literals
  add_compile_options(/W4 /permissive- /utf-8 /wd4244 /wd4305)
  add_compile_definitions(_CRT_SECURE_NO_WARNINGS NOMINMAX WIN32_LEAN_AND_MEAN)
else()
  add_compile_options(-Wall -Wextra -Wno-missing-field-initializers -O2)
endif()

# ---- portable core + host library (no dependencies) -------------------------
add_library(ubx STATIC src/config.cpp src/image.cpp src/bake.cpp)
target_include_directories(ubx PUBLIC include)
find_package(Threads REQUIRED)
target_link_libraries(ubx PUBLIC Threads::Threads)

add_executable(ubx_bake tools/ubx_bake.cpp)
target_link_libraries(ubx_bake PRIVATE ubx)

# ---- GPU path (Vulkan SDK / loader + glslc) ---------------------------------
find_package(Vulkan COMPONENTS glslc)
option(UBX_BUILD_GPU "Build the Vulkan GPU baker (and viewer on Windows)" ${Vulkan_FOUND})
if(UBX_BUILD_GPU)
  if(NOT Vulkan_FOUND OR NOT TARGET Vulkan::glslc)
    message(FATAL_ERROR "UBX_BUILD_GPU needs the Vulkan SDK (loader + glslc). Install it or pass -DUBX_BUILD_GPU=OFF.")
  endif()
  set(SHADER_SRC ${CMAKE_CURRENT_SOURCE_DIR}/viewer/shaders/sky.comp)
  set(SHADER_SPV ${CMAKE_CURRENT_BINARY_DIR}/shaders/sky.comp.spv)
  file(GLOB CORE_HEADERS ${CMAKE_CURRENT_SOURCE_DIR}/include/ubx/core/*.h)
  add_custom_command(
    OUTPUT ${SHADER_SPV}
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_BINARY_DIR}/shaders
    COMMAND Vulkan::glslc --target-env=vulkan1.2 -O -I ${CMAKE_CURRENT_SOURCE_DIR}/include
            -o ${SHADER_SPV} ${SHADER_SRC}
    DEPENDS ${SHADER_SRC} ${CORE_HEADERS}
    COMMENT "Compiling sky.comp -> SPIR-V")
  add_custom_target(ubx_shaders DEPENDS ${SHADER_SPV})

  add_executable(ubx_gpubake tools/ubx_gpubake.cpp)
  target_link_libraries(ubx_gpubake PRIVATE ubx Vulkan::Vulkan)
  add_dependencies(ubx_gpubake ubx_shaders)
  add_custom_command(TARGET ubx_gpubake POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${SHADER_SPV} $<TARGET_FILE_DIR:ubx_gpubake>/sky.comp.spv)

  if(WIN32)
    # console subsystem on purpose: the viewer logs bakes and comparisons to stdout
    add_executable(ubx_viewer viewer/main.cpp)
    target_link_libraries(ubx_viewer PRIVATE ubx Vulkan::Vulkan)
    target_compile_definitions(ubx_viewer PRIVATE VK_USE_PLATFORM_WIN32_KHR)
    add_dependencies(ubx_viewer ubx_shaders)
    add_custom_command(TARGET ubx_viewer POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E copy_if_different ${SHADER_SPV} $<TARGET_FILE_DIR:ubx_viewer>/sky.comp.spv)
  endif()
endif()
