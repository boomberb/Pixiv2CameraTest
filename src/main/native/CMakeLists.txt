cmake_minimum_required(VERSION 3.16)
project(pixy2usbjni LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(JNI REQUIRED)

add_library(pixy2usbjni SHARED cpp/Pixy2UsbJniBridge.cpp)
target_include_directories(pixy2usbjni PRIVATE ${JNI_INCLUDE_DIRS})
target_link_libraries(pixy2usbjni PRIVATE ${JNI_LIBRARIES})

# Optional real Pixy2 USB support through libpixyusb2.
# If not found, the bridge falls back to an internal test pattern.
find_path(PIXY2USB2_INCLUDE_DIR libpixyusb2.h)
find_library(PIXY2USB2_LIBRARY NAMES pixyusb2)
find_library(USB1_LIBRARY NAMES usb-1.0 usb)

if(PIXY2USB2_INCLUDE_DIR AND PIXY2USB2_LIBRARY)
  target_include_directories(pixy2usbjni PRIVATE ${PIXY2USB2_INCLUDE_DIR})
  target_link_libraries(pixy2usbjni PRIVATE ${PIXY2USB2_LIBRARY})
  if(USB1_LIBRARY)
    target_link_libraries(pixy2usbjni PRIVATE ${USB1_LIBRARY})
  endif()
endif()
