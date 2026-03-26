// Copyright (c) FIRST and other WPILib contributors.
// Open Source Software; you can modify and/or share it under the terms of
// the WPILib BSD license file in the root directory of this project.

package frc.robot.vision;

import java.nio.file.Files;
import java.nio.file.Path;

/**
 * Java wrapper for the native Pixy2 USB JNI bridge.
 *
 * <p>The native library is expected to be named {@code pixy2usbjni}. This class is intentionally
 * defensive so robot code continues running even when the native library is missing.
 */
public final class Pixy2UsbJniBridge {
  private static final String kLibraryName = "pixy2usbjni";

  private static final boolean s_libraryLoaded;
  private static final String s_libraryLoadError;

  static {
    boolean loaded = false;
    String error = "";
    try {
      System.loadLibrary(kLibraryName);
      loaded = true;
    } catch (UnsatisfiedLinkError ex) {
      error = ex.getMessage();
      String[] fallbackPaths = {
        "/home/lvuser/deploy/pixy2/libpixy2usbjni.so",
        "/home/lvuser/lib/libpixy2usbjni.so"
      };
      for (String fallbackPath : fallbackPaths) {
        if (loaded || !Files.exists(Path.of(fallbackPath))) {
          continue;
        }
        try {
          System.load(fallbackPath);
          loaded = true;
          error = "";
        } catch (UnsatisfiedLinkError fallbackEx) {
          error = fallbackEx.getMessage();
        }
      }
    }
    s_libraryLoaded = loaded;
    s_libraryLoadError = error;
  }

  private boolean m_initialized;
  private String m_lastError = "";

  public static boolean isLibraryLoaded() {
    return s_libraryLoaded;
  }

  public static String getLibraryLoadError() {
    return s_libraryLoadError;
  }

  public boolean initialize() {
    if (!s_libraryLoaded) {
      m_lastError = "Native library not loaded: " + s_libraryLoadError;
      return false;
    }

    m_initialized = nativeInitialize();
    if (!m_initialized) {
      m_lastError = "nativeInitialize() returned false";
    } else {
      m_lastError = "";
    }
    return m_initialized;
  }

  /**
   * Grabs one BGR frame into {@code outBgr}.
   *
   * @param outBgr destination buffer sized width*height*3
   * @return bytes written, or {@code -1} if unavailable
   */
  public int grabFrameBgr(byte[] outBgr) {
    if (!m_initialized || outBgr == null) {
      return -1;
    }
    return nativeGrabFrameBgr(outBgr, outBgr.length);
  }

  public void close() {
    if (!m_initialized) {
      return;
    }
    nativeClose();
    m_initialized = false;
  }

  public String getLastError() {
    return m_lastError;
  }

  public boolean isUsingFallbackPattern() {
    if (!m_initialized) {
      return true;
    }
    return nativeUsingFallbackPattern();
  }

  private native boolean nativeInitialize();

  private native int nativeGrabFrameBgr(byte[] outBgr, int length);

  private native void nativeClose();

  private native boolean nativeUsingFallbackPattern();
}
