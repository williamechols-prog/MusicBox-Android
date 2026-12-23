cmake_minimum_required(VERSION 3.18.1)
project(chiptune LANGUAGES CXX)

add_library(chiptune SHARED native_engine.cpp engine.cpp studio.cpp studio_styles.cpp)
set_target_properties(chiptune PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)
target_compile_options(chiptune PRIVATE -O2 -fno-exceptions -fno-rtti -Wno-unused-function -Wno-unused-variable)
