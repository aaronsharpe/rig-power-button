#pragma once
#include <deque>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <string>
#include "esphome/core/component.h"
#include "esphome/components/uart/uart.h"
#include "tusb.h"
#include "class/hid/hid_device.h"

namespace esphome::usb_kvm {

// No report id: a boot keyboard has to send the plain 8-byte report.
inline constexpr uint8_t HID_REPORT_DESCRIPTOR[] = {TUD_HID_REPORT_DESC_KEYBOARD()};

// Interface 0 = keyboard, 1 + 2 = serial port.
inline constexpr uint8_t CONFIGURATION_DESCRIPTOR[] = {
    TUD_CONFIG_DESCRIPTOR(1, 3, 0, TUD_CONFIG_DESC_LEN + TUD_HID_DESC_LEN + TUD_CDC_DESC_LEN, 0, 100),
    TUD_HID_DESCRIPTOR(0, 0, HID_ITF_PROTOCOL_KEYBOARD, sizeof(HID_REPORT_DESCRIPTOR), 0x81, CFG_TUD_HID_EP_BUFSIZE,
                       10),
    TUD_CDC_DESCRIPTOR(1, 0, 0x82, 8, 0x03, 0x83, 64),
};

/// What the USB host did, in order. A host's operating system sets up the serial port; a BIOS normally doesn't.
enum class UsbEvent : uint8_t {
  RESET, UNPLUGGED, SUSPEND, RESUME, MOUNTED, UNMOUNTED, BOOT_PROTOCOL, REPORT_PROTOCOL, SET_IDLE, SERIAL_SET_UP
};
const char *usb_event_name(UsbEvent e);

class UsbKvm final : public Component, public uart::UARTDevice {
 public:
  UsbKvm();
  void setup() override;
  void loop() override;
  void dump_config() override;

  /// Tap one key (HID usage id) with a modifier bitmask.
  void tap(uint8_t key, uint8_t modifiers = 0);
  /// Type text on a US layout. '\n' is Enter; anything outside ASCII is skipped.
  void type(const std::string &text);
  /// True if a heartbeat line arrived within the last timeout_ms.
  bool alive(uint32_t timeout_ms) const;
  /// Next USB event, oldest first. False if there is none.
  bool take_event(UsbEvent &event);
  /// Next received "hb" or "bye" line, oldest first. False if there is none.
  bool take_line(std::string &line);
  /// True while a USB host has the device set up and the bus is active.
  bool linked() const { return tud_mounted() && !tud_suspended(); }

 protected:
  struct Stroke {
    uint8_t key;
    uint8_t modifiers;
  };
  void read_serial_();
  void send_keys_();
  void read_events_();
  std::deque<UsbEvent> events_;
  bool mounted_{false};
  std::deque<Stroke> queue_;
  bool key_down_{false};
  uint32_t last_sent_{0};
  std::string line_;
  std::deque<std::string> lines_;
  bool heard_{false};
  uint32_t last_heartbeat_{0};
};

}  // namespace esphome::usb_kvm
