
cmake_minimum_required(VERSION 3.22.1)
project("aimcore" CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(TFLITE_DIR ${CMAKE_SOURCE_DIR}/../../../build/tflite)

add_library(aimcore SHARED
    aim_core.cpp
    detector.cpp
    jni_bridge.cpp
)

target_include_directories(aimcore PRIVATE
    ${CMAKE_SOURCE_DIR}
    ${TFLITE_DIR}/include
    ${TFLITE_DIR}/include/tensorflow/lite/c
)

target_link_libraries(aimcore
    log
    android
    ${TFLITE_DIR}/lib/${ANDROID_ABI}/libtensorflowlite_c.so
)

target_compile_options(aimcore PRIVATE -O2 -fvisibility=hidden)
