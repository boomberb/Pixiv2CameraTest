param(
  [string]$PixyRoot = "C:\Users\Scorps\Downloads\pixy2",
  [string]$ToolchainBin = "C:\Users\Public\wpilib\2026\roborio\bin",
  [string]$JdkInclude = "C:\Users\Public\wpilib\2026\jdk\include"
)

$ErrorActionPreference = "Stop"

if (-not (Test-Path $PixyRoot)) {
  throw "Pixy repo not found: $PixyRoot"
}

$gpp = Join-Path $ToolchainBin "arm-frc2025-linux-gnueabi-g++.exe"
if (-not (Test-Path $gpp)) {
  throw "roboRIO cross-compiler not found: $gpp"
}

$projectRoot = Resolve-Path (Join-Path $PSScriptRoot "..")
$outDir = Join-Path $projectRoot "src/main/deploy/pixy2"
New-Item -ItemType Directory -Force $outDir | Out-Null

$sources = @(
  (Join-Path $projectRoot "src/main/native/cpp/Pixy2UsbJniBridge.cpp")
  (Join-Path $projectRoot "src/main/native/thirdparty/libusb/libusb_shim.cpp")
  (Join-Path $PixyRoot "src/host/libpixyusb2/src/libpixyusb2.cpp")
  (Join-Path $PixyRoot "src/host/libpixyusb2/src/usblink.cpp")
  (Join-Path $PixyRoot "src/host/libpixyusb2/src/util.cpp")
  (Join-Path $PixyRoot "src/common/src/chirp.cpp")
  (Join-Path $PixyRoot "src/common/src/qqueue.cpp")
)

$includeArgs = @(
  "-I$(Join-Path $projectRoot 'src/main/native/jni/linux')"
  "-I$JdkInclude"
  "-I$(Join-Path $projectRoot 'src/main/native/thirdparty/libusb')"
  "-I$(Join-Path $PixyRoot 'src/host/libpixyusb2/include')"
  "-I$(Join-Path $PixyRoot 'src/common/inc')"
  "-I$(Join-Path $PixyRoot 'src/host/arduino/libraries/Pixy2')"
  "-I$(Join-Path $PixyRoot 'src/device/common/inc')"
)

$outLib = Join-Path $outDir "libpixy2usbjni.so"

& $gpp `
  -shared -fPIC -std=c++17 -O2 -D__LINUX__ `
  -include time.h `
  @includeArgs `
  @sources `
  -o $outLib

Write-Host "Built: $outLib"
