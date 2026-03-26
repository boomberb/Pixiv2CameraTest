#include "libusb.h"

#include <dlfcn.h>
#include <mutex>

namespace {
std::once_flag gInitFlag;
void* gHandle = nullptr;
bool gLoaded = false;

using FnInit = int (*)(libusb_context**);
using FnExit = void (*)(libusb_context*);
using FnGetDeviceList = ssize_t (*)(libusb_context*, libusb_device***);
using FnFreeDeviceList = void (*)(libusb_device**, int);
using FnGetDeviceDescriptor = int (*)(libusb_device*, libusb_device_descriptor*);
using FnOpen = int (*)(libusb_device*, libusb_device_handle**);
using FnClose = void (*)(libusb_device_handle*);
using FnSetConfiguration = int (*)(libusb_device_handle*, int);
using FnClaimInterface = int (*)(libusb_device_handle*, int);
using FnResetDevice = int (*)(libusb_device_handle*);
using FnBulkTransfer =
    int (*)(libusb_device_handle*, unsigned char, unsigned char*, int, int*, unsigned int);
using FnClearHalt = int (*)(libusb_device_handle*, unsigned char);

FnInit pInit = nullptr;
FnExit pExit = nullptr;
FnGetDeviceList pGetDeviceList = nullptr;
FnFreeDeviceList pFreeDeviceList = nullptr;
FnGetDeviceDescriptor pGetDeviceDescriptor = nullptr;
FnOpen pOpen = nullptr;
FnClose pClose = nullptr;
FnSetConfiguration pSetConfiguration = nullptr;
FnClaimInterface pClaimInterface = nullptr;
FnResetDevice pResetDevice = nullptr;
FnBulkTransfer pBulkTransfer = nullptr;
FnClearHalt pClearHalt = nullptr;

template <typename T>
void Resolve(T& out, const char* name) {
  out = reinterpret_cast<T>(dlsym(gHandle, name));
}

void Initialize() {
  const char* candidates[] = {"libusb-1.0.so.0", "libusb-1.0.so"};
  for (const char* candidate : candidates) {
    gHandle = dlopen(candidate, RTLD_LAZY | RTLD_GLOBAL);
    if (gHandle != nullptr) {
      break;
    }
  }
  if (gHandle == nullptr) {
    return;
  }

  Resolve(pInit, "libusb_init");
  Resolve(pExit, "libusb_exit");
  Resolve(pGetDeviceList, "libusb_get_device_list");
  Resolve(pFreeDeviceList, "libusb_free_device_list");
  Resolve(pGetDeviceDescriptor, "libusb_get_device_descriptor");
  Resolve(pOpen, "libusb_open");
  Resolve(pClose, "libusb_close");
  Resolve(pSetConfiguration, "libusb_set_configuration");
  Resolve(pClaimInterface, "libusb_claim_interface");
  Resolve(pResetDevice, "libusb_reset_device");
  Resolve(pBulkTransfer, "libusb_bulk_transfer");
  Resolve(pClearHalt, "libusb_clear_halt");

  gLoaded = pInit && pExit && pGetDeviceList && pFreeDeviceList && pGetDeviceDescriptor && pOpen
      && pClose && pSetConfiguration && pClaimInterface && pResetDevice && pBulkTransfer
      && pClearHalt;

  if (!gLoaded) {
    dlclose(gHandle);
    gHandle = nullptr;
  }
}

bool EnsureLoaded() {
  std::call_once(gInitFlag, Initialize);
  return gLoaded;
}

constexpr int kErrorNoDevice = -4;
}  // namespace

extern "C" {
int libusb_init(libusb_context** ctx) {
  if (!EnsureLoaded()) {
    return kErrorNoDevice;
  }
  return pInit(ctx);
}

void libusb_exit(libusb_context* ctx) {
  if (!EnsureLoaded()) {
    return;
  }
  pExit(ctx);
}

ssize_t libusb_get_device_list(libusb_context* ctx, libusb_device*** list) {
  if (!EnsureLoaded()) {
    return kErrorNoDevice;
  }
  return pGetDeviceList(ctx, list);
}

void libusb_free_device_list(libusb_device** list, int unref_devices) {
  if (!EnsureLoaded()) {
    return;
  }
  pFreeDeviceList(list, unref_devices);
}

int libusb_get_device_descriptor(libusb_device* dev, libusb_device_descriptor* desc) {
  if (!EnsureLoaded()) {
    return kErrorNoDevice;
  }
  return pGetDeviceDescriptor(dev, desc);
}

int libusb_open(libusb_device* dev, libusb_device_handle** dev_handle) {
  if (!EnsureLoaded()) {
    return kErrorNoDevice;
  }
  return pOpen(dev, dev_handle);
}

void libusb_close(libusb_device_handle* dev_handle) {
  if (!EnsureLoaded()) {
    return;
  }
  pClose(dev_handle);
}

int libusb_set_configuration(libusb_device_handle* dev_handle, int configuration) {
  if (!EnsureLoaded()) {
    return kErrorNoDevice;
  }
  return pSetConfiguration(dev_handle, configuration);
}

int libusb_claim_interface(libusb_device_handle* dev_handle, int interface_number) {
  if (!EnsureLoaded()) {
    return kErrorNoDevice;
  }
  return pClaimInterface(dev_handle, interface_number);
}

int libusb_reset_device(libusb_device_handle* dev_handle) {
  if (!EnsureLoaded()) {
    return kErrorNoDevice;
  }
  return pResetDevice(dev_handle);
}

int libusb_bulk_transfer(libusb_device_handle* dev_handle,
                         unsigned char endpoint,
                         unsigned char* data,
                         int length,
                         int* transferred,
                         unsigned int timeout) {
  if (!EnsureLoaded()) {
    return kErrorNoDevice;
  }
  return pBulkTransfer(dev_handle, endpoint, data, length, transferred, timeout);
}

int libusb_clear_halt(libusb_device_handle* dev_handle, unsigned char endpoint) {
  if (!EnsureLoaded()) {
    return kErrorNoDevice;
  }
  return pClearHalt(dev_handle, endpoint);
}
}
