cmake_minimum_required(VERSION 3.22.1)
project(streetfreedom C)

set(NATIVE_APP_GLUE_DIR "${ANDROID_NDK}/sources/android/native_app_glue")

add_library(streetfreedom SHARED
    ../../../../main.c
    "${NATIVE_APP_GLUE_DIR}/android_native_app_glue.c"
)

target_include_directories(streetfreedom PRIVATE "${NATIVE_APP_GLUE_DIR}")
target_link_libraries(streetfreedom android log EGL GLESv2 m)
