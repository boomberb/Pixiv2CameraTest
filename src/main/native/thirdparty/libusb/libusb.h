#ifndef LIBUSB_H
#define LIBUSB_H

#include <stdint.h>
#include <sys/types.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct libusb_context libusb_context;
typedef struct libusb_device libusb_device;
typedef struct libusb_device_handle libusb_device_handle;

struct libusb_device_descriptor {
  uint8_t bLength;
  uint8_t bDescriptorType;
  uint16_t bcdUSB;
  uint8_t bDeviceClass;
  uint8_t bDeviceSubClass;
  uint8_t bDeviceProtocol;
  uint8_t bMaxPacketSize0;
  uint16_t idVendor;
  uint16_t idProduct;
  uint16_t bcdDevice;
  uint8_t iManufacturer;
  uint8_t iProduct;
  uint8_t iSerialNumber;
  uint8_t bNumConfigurations;
};

int libusb_init(libusb_context** ctx);
void libusb_exit(libusb_context* ctx);
ssize_t libusb_get_device_list(libusb_context* ctx, libusb_device*** list);
void libusb_free_device_list(libusb_device** list, int unref_devices);
int libusb_get_device_descriptor(libusb_device* dev, struct libusb_device_descriptor* desc);
int libusb_open(libusb_device* dev, libusb_device_handle** dev_handle);
void libusb_close(libusb_device_handle* dev_handle);
int libusb_set_configuration(libusb_device_handle* dev_handle, int configuration);
int libusb_claim_interface(libusb_device_handle* dev_handle, int interface_number);
int libusb_reset_device(libusb_device_handle* dev_handle);
int libusb_bulk_transfer(libusb_device_handle* dev_handle,
                         unsigned char endpoint,
                         unsigned char* data,
                         int length,
                         int* transferred,
                         unsigned int timeout);
int libusb_clear_halt(libusb_device_handle* dev_handle, unsigned char endpoint);

#ifdef __cplusplus
}
#endif

#endif
