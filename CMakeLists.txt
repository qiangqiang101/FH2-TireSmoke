cmake_minimum_required(VERSION 3.20)
project(TireSmoke VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# The platform submodule, for its headers (fh2mod_api). The platform DLL itself isn't built here.
add_subdirectory(fh2-mod-platform EXCLUDE_FROM_ALL)

add_library(TireSmoke SHARED src/tiresmoke.cpp)
target_link_libraries(TireSmoke PRIVATE fh2mod_api)
set_target_properties(TireSmoke PROPERTIES OUTPUT_NAME TireSmoke PREFIX "")
target_compile_definitions(TireSmoke PRIVATE TIRESMOKE_VERSION="${PROJECT_VERSION}" WIN32_LEAN_AND_MEAN NOMINMAX)
if(MSVC)
    set_property(TARGET TireSmoke PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    target_compile_options(TireSmoke PRIVATE /W4 /permissive- /utf-8 /EHsc)
else()
    target_compile_options(TireSmoke PRIVATE -Wall -Wextra)
    target_link_options(TireSmoke PRIVATE -static)
endif()
