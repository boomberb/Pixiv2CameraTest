// Copyright (c) FIRST and other WPILib contributors.
// Open Source Software; you can modify and/or share it under the terms of
// the WPILib BSD license file in the root directory of this project.

#include <jni.h>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <mutex>

#if __has_include("libpixyusb2.h")
#include "libpixyusb2.h"
#define PIXY2JNI_HAVE_LIBPIXYUSB2 1
#else
#define PIXY2JNI_HAVE_LIBPIXYUSB2 0
#endif

namespace {
#if PIXY2JNI_HAVE_LIBPIXYUSB2
constexpr int kWidth = PIXY2_RAW_FRAME_WIDTH;
constexpr int kHeight = PIXY2_RAW_FRAME_HEIGHT;
#else
constexpr int kWidth = 316;
constexpr int kHeight = 208;
#endif
constexpr int kChannels = 3;
constexpr int kFrameSize = kWidth * kHeight * kChannels;

std::mutex gMutex;
bool gInitialized = false;
uint32_t gFrameCounter = 0;
#if PIXY2JNI_HAVE_LIBPIXYUSB2
bool gPixyStreamingStopped = false;
Pixy2 gPixy;
#endif

// Test pattern fallback for environments where libpixyusb2 is unavailable.
void WriteTestPattern(uint8_t* out) {
  const uint8_t offset = static_cast<uint8_t>(gFrameCounter % 255);
  for (int y = 0; y < kHeight; ++y) {
    for (int x = 0; x < kWidth; ++x) {
      const int index = (y * kWidth + x) * kChannels;
      out[index + 0] = static_cast<uint8_t>((x + offset) % 255);
      out[index + 1] = static_cast<uint8_t>((2 * y + offset) % 255);
      out[index + 2] = static_cast<uint8_t>((x + y + offset) % 255);
    }
  }
  ++gFrameCounter;
}

#if PIXY2JNI_HAVE_LIBPIXYUSB2
inline int ClampIndex(int value, int minValue, int maxValue) {
  return std::max(minValue, std::min(value, maxValue));
}

// Convert Pixy2 BGGR Bayer frame (1 byte/pixel) to packed BGR for OpenCV.
void DemosaicBayerBggrToBgr(const uint8_t* bayer, uint8_t* bgrOut) {
  for (int y = 0; y < kHeight; ++y) {
    for (int x = 0; x < kWidth; ++x) {
      const int xm1 = ClampIndex(x - 1, 0, kWidth - 1);
      const int xp1 = ClampIndex(x + 1, 0, kWidth - 1);
      const int ym1 = ClampIndex(y - 1, 0, kHeight - 1);
      const int yp1 = ClampIndex(y + 1, 0, kHeight - 1);

      const uint8_t p = bayer[y * kWidth + x];
      const uint8_t left = bayer[y * kWidth + xm1];
      const uint8_t right = bayer[y * kWidth + xp1];
      const uint8_t up = bayer[ym1 * kWidth + x];
      const uint8_t down = bayer[yp1 * kWidth + x];
      const uint8_t upLeft = bayer[ym1 * kWidth + xm1];
      const uint8_t upRight = bayer[ym1 * kWidth + xp1];
      const uint8_t downLeft = bayer[yp1 * kWidth + xm1];
      const uint8_t downRight = bayer[yp1 * kWidth + xp1];

      uint8_t b = 0;
      uint8_t g = 0;
      uint8_t r = 0;

      const bool yEven = (y % 2) == 0;
      const bool xEven = (x % 2) == 0;

      if (yEven && xEven) {
        // Blue pixel
        b = p;
        g = static_cast<uint8_t>((left + right + up + down) / 4);
        r = static_cast<uint8_t>((upLeft + upRight + downLeft + downRight) / 4);
      } else if (yEven && !xEven) {
        // Green pixel on blue row
        b = static_cast<uint8_t>((left + right) / 2);
        g = p;
        r = static_cast<uint8_t>((up + down) / 2);
      } else if (!yEven && xEven) {
        // Green pixel on red row
        b = static_cast<uint8_t>((up + down) / 2);
        g = p;
        r = static_cast<uint8_t>((left + right) / 2);
      } else {
        // Red pixel
        b = static_cast<uint8_t>((upLeft + upRight + downLeft + downRight) / 4);
        g = static_cast<uint8_t>((left + right + up + down) / 4);
        r = p;
      }

      const int outIndex = (y * kWidth + x) * kChannels;
      bgrOut[outIndex + 0] = b;
      bgrOut[outIndex + 1] = g;
      bgrOut[outIndex + 2] = r;
    }
  }
}

bool GrabPixyFrameBgr(uint8_t* bgrOut) {
  uint8_t* bayerFrame = nullptr;
  gPixy.m_link.getRawFrame(&bayerFrame);
  if (bayerFrame == nullptr) {
    return false;
  }

  DemosaicBayerBggrToBgr(bayerFrame, bgrOut);
  return true;
}
#endif
}  // namespace

extern "C" {

JNIEXPORT jboolean JNICALL
Java_frc_robot_vision_Pixy2UsbJniBridge_nativeInitialize(JNIEnv*, jobject) {
  std::scoped_lock lock(gMutex);
#if PIXY2JNI_HAVE_LIBPIXYUSB2
  if (gInitialized) {
    return JNI_TRUE;
  }

  int initResult = gPixy.init();
  if (initResult < 0) {
    gInitialized = false;
    return JNI_FALSE;
  }

  gPixy.m_link.stop();
  gPixyStreamingStopped = true;
#endif
  gInitialized = true;
  return JNI_TRUE;
}

JNIEXPORT jint JNICALL
Java_frc_robot_vision_Pixy2UsbJniBridge_nativeGrabFrameBgr(
    JNIEnv* env, jobject, jbyteArray outBgr, jint length) {
  std::scoped_lock lock(gMutex);
  if (!gInitialized || outBgr == nullptr || length < kFrameSize) {
    return -1;
  }

  if (env->GetArrayLength(outBgr) < kFrameSize) {
    return -1;
  }

  jboolean isCopy = JNI_FALSE;
  jbyte* buffer = env->GetByteArrayElements(outBgr, &isCopy);
  if (buffer == nullptr) {
    return -1;
  }

  uint8_t* out = reinterpret_cast<uint8_t*>(buffer);
#if PIXY2JNI_HAVE_LIBPIXYUSB2
  if (!GrabPixyFrameBgr(out)) {
    env->ReleaseByteArrayElements(outBgr, buffer, JNI_ABORT);
    return -1;
  }
#else
  WriteTestPattern(out);
#endif
  env->ReleaseByteArrayElements(outBgr, buffer, 0);
  return kFrameSize;
}

JNIEXPORT void JNICALL
Java_frc_robot_vision_Pixy2UsbJniBridge_nativeClose(JNIEnv*, jobject) {
  std::scoped_lock lock(gMutex);
#if PIXY2JNI_HAVE_LIBPIXYUSB2
  if (gPixyStreamingStopped) {
    gPixy.m_link.resume();
    gPixyStreamingStopped = false;
  }
#endif
  gInitialized = false;
}

JNIEXPORT jboolean JNICALL
Java_frc_robot_vision_Pixy2UsbJniBridge_nativeUsingFallbackPattern(JNIEnv*, jobject) {
#if PIXY2JNI_HAVE_LIBPIXYUSB2
  return JNI_FALSE;
#else
  return JNI_TRUE;
#endif
}

}  // extern "C"
