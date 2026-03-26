// Copyright (c) FIRST and other WPILib contributors.
// Open Source Software; you can modify and/or share it under the terms of
// the WPILib BSD license file in the root directory of this project.

package frc.robot.subsystems;

import edu.wpi.first.cameraserver.CameraServer;
import edu.wpi.first.cscore.CvSource;
import edu.wpi.first.cscore.HttpCamera;
import edu.wpi.first.cscore.HttpCamera.HttpCameraKind;
import edu.wpi.first.cscore.UsbCamera;
import edu.wpi.first.cscore.VideoSource.ConnectionStrategy;
import edu.wpi.first.wpilibj.smartdashboard.SmartDashboard;
import edu.wpi.first.wpilibj2.command.SubsystemBase;
import frc.robot.vision.Pixy2UsbJniBridge;
import java.util.concurrent.atomic.AtomicBoolean;
import org.opencv.core.CvType;
import org.opencv.core.Mat;

public class Camera extends SubsystemBase {
  private enum StreamMode {
    PIXY2_JNI,
    USB_UVC,
    HTTP_MJPEG
  }

  // Default to JNI bridge mode: Pixy2 USB -> JNI -> CameraServer/Elastic.
  private static final StreamMode kStreamMode = StreamMode.PIXY2_JNI;

  private static final int kPixyUsbPort = 0;
  private static final String kCameraName = "Pixy2 Driver Camera";
  private static final String kPixyMjpegUrl = "http://10.0.0.11:5800/stream.mjpg";
  private static final int kPixyFrameWidth = 316;
  private static final int kPixyFrameHeight = 208;
  private static final int kPixyFrameRate = 20;

  private UsbCamera m_pixyCamera;
  private HttpCamera m_pixyHttpCamera;
  private CvSource m_pixyCvSource;
  private Pixy2UsbJniBridge m_pixyJniBridge;
  private Thread m_streamThread;
  private final AtomicBoolean m_stopStreamThread = new AtomicBoolean(false);
  private boolean m_streamStarted;
  private volatile boolean m_connected;
  private volatile boolean m_usingFallbackPattern = true;
  private volatile String m_status = "not_started";
  private String m_cameraTopicPath = "";

  public Camera() {
    startDriverStream();
  }

  /** Starts the configured driver stream for Elastic Dashboard. */
  public synchronized void startDriverStream() {
    if (m_streamStarted) {
      return;
    }

    boolean started;
    switch (kStreamMode) {
      case PIXY2_JNI:
        started = startPixy2JniStream();
        break;
      case HTTP_MJPEG:
        started = startHttpMjpegStream();
        break;
      case USB_UVC:
        started = startUsbUvcStream();
        break;
      default:
        started = false;
        m_status = "Unknown stream mode";
        break;
    }

    m_streamStarted = started;
    if (started && m_cameraTopicPath.isEmpty()) {
      m_cameraTopicPath = "/CameraPublisher/" + kCameraName;
    }
  }

  private boolean startPixy2JniStream() {
    if (!Pixy2UsbJniBridge.isLibraryLoaded()) {
      m_status = "pixy2usbjni not loaded: " + Pixy2UsbJniBridge.getLibraryLoadError();
      return false;
    }

    m_pixyJniBridge = new Pixy2UsbJniBridge();
    if (!m_pixyJniBridge.initialize()) {
      m_status = "JNI init failed: " + m_pixyJniBridge.getLastError();
      return false;
    }

    m_pixyCvSource = CameraServer.putVideo(kCameraName, kPixyFrameWidth, kPixyFrameHeight);
    m_cameraTopicPath = "/CameraPublisher/" + m_pixyCvSource.getName();
    m_usingFallbackPattern = m_pixyJniBridge.isUsingFallbackPattern();
    m_status = m_usingFallbackPattern ? "PIXY2_JNI running (fallback pattern)" : "PIXY2_JNI running";
    m_connected = true;

    m_stopStreamThread.set(false);
    m_streamThread = new Thread(this::runPixy2JniLoop, "Pixy2JniStream");
    m_streamThread.setDaemon(true);
    m_streamThread.start();
    return true;
  }

  private void runPixy2JniLoop() {
    byte[] bgrFrame = new byte[kPixyFrameWidth * kPixyFrameHeight * 3];
    Mat frameMat = new Mat(kPixyFrameHeight, kPixyFrameWidth, CvType.CV_8UC3);
    long sleepMillis = Math.max(1, 1000L / Math.max(1, kPixyFrameRate));

    while (!m_stopStreamThread.get()) {
      int bytes = m_pixyJniBridge.grabFrameBgr(bgrFrame);
      if (bytes == bgrFrame.length) {
        frameMat.put(0, 0, bgrFrame);
        m_pixyCvSource.putFrame(frameMat);
        m_connected = true;
      } else {
        m_connected = false;
        try {
          Thread.sleep(sleepMillis);
        } catch (InterruptedException ex) {
          Thread.currentThread().interrupt();
          break;
        }
      }
    }

    frameMat.release();
    m_connected = false;
    if (m_pixyJniBridge != null) {
      m_pixyJniBridge.close();
    }
  }

  private boolean startHttpMjpegStream() {
    m_pixyHttpCamera = new HttpCamera(kCameraName, kPixyMjpegUrl, HttpCameraKind.kMJPGStreamer);
    CameraServer.addCamera(m_pixyHttpCamera);
    CameraServer.startAutomaticCapture(m_pixyHttpCamera);
    m_cameraTopicPath = "/CameraPublisher/" + m_pixyHttpCamera.getName();
    m_status = "HTTP_MJPEG running";
    SmartDashboard.putString("Vision/PixyMjpegUrl", kPixyMjpegUrl);
    return true;
  }

  private boolean startUsbUvcStream() {
    m_pixyCamera = CameraServer.startAutomaticCapture(kCameraName, kPixyUsbPort);
    m_pixyCamera.setConnectionStrategy(ConnectionStrategy.kKeepOpen);
    m_cameraTopicPath = "/CameraPublisher/" + m_pixyCamera.getName();
    m_status = "USB_UVC running";
    return true;
  }

  public synchronized void stopDriverStream() {
    if (!m_streamStarted) {
      return;
    }

    m_stopStreamThread.set(true);
    if (m_streamThread != null) {
      m_streamThread.interrupt();
    }
    if (m_pixyJniBridge != null) {
      m_pixyJniBridge.close();
    }
    m_connected = false;
    m_usingFallbackPattern = true;
    m_streamStarted = false;
    m_status = "stopped";
  }

  public String getCameraTopicPath() {
    return m_cameraTopicPath;
  }

  @Override
  public void periodic() {
    SmartDashboard.putBoolean("Vision/PixyStreamStarted", m_streamStarted);
    boolean connected = m_connected;
    if (kStreamMode == StreamMode.USB_UVC && m_pixyCamera != null) {
      connected = m_pixyCamera.isConnected();
    } else if (kStreamMode == StreamMode.HTTP_MJPEG && m_pixyHttpCamera != null) {
      connected = m_pixyHttpCamera.isConnected();
    }
    SmartDashboard.putBoolean("Vision/PixyConnected", m_streamStarted && connected);
    SmartDashboard.putString("Vision/PixyStatus", m_status);
    SmartDashboard.putBoolean("Vision/PixyUsingFallbackPattern", m_usingFallbackPattern);
    SmartDashboard.putString("Vision/PixyStreamMode", kStreamMode.name());
    SmartDashboard.putString("Vision/PixyTopicPath", m_cameraTopicPath);
  }
}
