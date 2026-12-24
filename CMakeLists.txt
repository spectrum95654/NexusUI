cmake_minimum_required(VERSION 3.21)
project(NexusUI VERSION 0.1.0 LANGUAGES CXX)
if(NOT TARGET GDIEngine)
  include(FetchContent)
  FetchContent_Declare(GDIEngine
    GIT_REPOSITORY https://github.com/spectrum95654/GDIEngine.git
    GIT_TAG da4b610bf692352a4e0da130d04a2352de0a4666) # v0.9.24
  set(GDI_ENGINE_MODULES "toast" CACHE STRING "")
  FetchContent_MakeAvailable(GDIEngine)
endif()
add_library(nexus_ui STATIC src/battery_osd.cpp)
add_library(NexusUI::Shared ALIAS nexus_ui)
target_include_directories(nexus_ui PUBLIC include)
target_compile_features(nexus_ui PUBLIC cxx_std_17)
target_link_libraries(nexus_ui PUBLIC GDIEngine)
if(MSVC)
  target_compile_options(nexus_ui PRIVATE /W4 /permissive- /utf-8)
endif()
