Pixy2 JNI Bridge Deploy Notes
=============================

Goal
----
Provide a native library named:
  libpixy2usbjni.so

The Java wrapper loads from either:
  /home/lvuser/deploy/pixy2/libpixy2usbjni.so
  /home/lvuser/lib/libpixy2usbjni.so

Recommended deploy location for this project:
  src/main/deploy/pixy2/libpixy2usbjni.so

Because build.gradle deploys src/main/deploy to /home/lvuser/deploy, this ends up on roboRIO at:
  /home/lvuser/deploy/pixy2/libpixy2usbjni.so

Current native source
---------------------
src/main/native/cpp/Pixy2UsbJniBridge.cpp supports real Pixy2 raw-frame capture when built with
the Pixy2 host USB sources.
If compiled without those sources, it falls back to a synthetic test pattern.

JNI methods expected by Java:
  Java_frc_robot_vision_Pixy2UsbJniBridge_nativeInitialize
  Java_frc_robot_vision_Pixy2UsbJniBridge_nativeGrabFrameBgr
  Java_frc_robot_vision_Pixy2UsbJniBridge_nativeClose

Validation after deploy
-----------------------
1. Deploy robot code.
2. In Elastic, check:
   Vision/PixyStreamMode = PIXY2_JNI
   Vision/PixyStreamStarted = true
   Vision/PixyConnected = true
3. Open camera widget from:
   /CameraPublisher/Pixy2 Driver Camera

Native build (host-side CMake)
------------------------------
Example Linux build:
  mkdir -p build-native
  cd build-native
  cmake ../src/main/native
  cmake --build . --config Release

Copy output library into:
  src/main/deploy/pixy2/libpixy2usbjni.so

Then redeploy robot code so the .so lands on:
  /home/lvuser/deploy/pixy2/libpixy2usbjni.so

One-command Windows build used in this project:
  powershell -ExecutionPolicy Bypass -File .\scripts\build-pixy2-jni.ps1
