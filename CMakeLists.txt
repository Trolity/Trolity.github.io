cmake_minimum_required(VERSION 3.22.1)
project(trollity_audio)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
    oboe
    GIT_REPOSITORY https://github.com/google/oboe
    GIT_TAG        1.9.0
)
FetchContent_MakeAvailable(oboe)

add_library(
    trollity_audio
    SHARED
    native-lib.cpp
    AudioEngine.cpp
    PitchShifter.cpp
    EffectChain.cpp
)

target_include_directories(trollity_audio PRIVATE
    ${oboe_SOURCE_DIR}/include
)

find_library(log-lib log)

target_link_libraries(
    trollity_audio
    oboe
    ${log-lib}
    android
)
