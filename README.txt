STREET FREEDOM — C / Android NDK starter game

This is a small top-down open-city mobile game prototype written in C with OpenGL ES 2.0 and Android NativeActivity. It includes a scrolling city grid, roads, buildings, traffic cars, a player marker, and touch movement controls. It is an original GTA-inspired starter prototype, not a full commercial-scale GTA game.

BUILD APK

GitHub Actions builds a debug APK on every push and pull request, and can also
be started manually from the Actions tab. Download the `streetfreedom-debug-apk`
artifact from the completed workflow run.

To build locally, install Android SDK Platform 35, Android SDK Build-Tools
35.0.0, Android NDK 27.2.12479018, CMake 3.22.1, and Gradle 8.9, then run:

    gradle assembleDebug

The APK is written to app/build/outputs/apk/debug/app-debug.apk.
