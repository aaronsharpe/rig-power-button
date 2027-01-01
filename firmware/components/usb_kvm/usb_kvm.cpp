#include "usb_kvm.h"
#include "esphome/core/hal.h"
#include "esphome/core/log.h"
#include "esphome/components/usb_cdc_acm/usb_cdc_acm.h"

namespace esphome::usb_kvm {

static const char *const TAG = "usb_kvm";
static const uint8_t ASCII_TO_KEY[128][2] = {HID_ASCII_TO_KEYCODE};
static constexpr uint32_t KEY_GAP_MS = 15;      // slower than the 10 ms poll, so no stroke is missed
static constexpr uint32_t GIVE_UP_MS = 2000;    // host not listening: drop the queue, don't type it later
static constexpr size_t MAX_QUEUE = 512;
static constexpr size_t MAX_EVENTS = 64;

// Filled by TinyUSB's task and interrupts, emptied in loop().
static QueueHandle_t event_queue = nullptr;

static void post_event(UsbEvent e, bool in_isr = false) {
  if (event_queue == nullptr)
    return;
  if (in_isr) {
    xQueueSendFromISR(event_queue, &e, nullptr);
  } else {
    xQueueSend(event_queue, &e, 0);
  }
}

const char *usb_event_name(UsbEvent e) {
  static const char *const NAMES[] = {"reset", "unplugged", "suspend", "resume", "mounted", "unmounted",
                                      "boot-protocol", "report-protocol", "set-idle", "serial"};
  return NAMES[static_cast<uint8_t>(e)];
}

UsbKvm::UsbKvm() { event_queue = xQueueCreate(MAX_EVENTS, sizeof(UsbEvent)); }

void UsbKvm::setup() {
  auto *serial = static_cast<usb_cdc_acm::USBCDCACMInstance *>(this->parent_);
  serial->set_line_coding_callback(
      [this](uint32_t, uint8_t, uint8_t, uint8_t) { this->events_.push_back(UsbEvent::SERIAL_SET_UP); });
}

void UsbKvm::read_events_() {
  UsbEvent e;
  while (xQueueReceive(event_queue, &e, 0) == pdTRUE)
    this->events_.push_back(e);
  const bool mounted = tud_mounted();
  if (mounted != this->mounted_) {
    this->mounted_ = mounted;
    this->events_.push_back(mounted ? UsbEvent::MOUNTED : UsbEvent::UNMOUNTED);
  }
  while (this->events_.size() > MAX_EVENTS)
    this->events_.pop_front();
}

bool UsbKvm::take_event(UsbEvent &event) {
  if (this->events_.empty())
    return false;
  event = this->events_.front();
  this->events_.pop_front();
  return true;
}

void UsbKvm::dump_config() { ESP_LOGCONFIG(TAG, "USB boot keyboard + serial heartbeat"); }

void UsbKvm::tap(uint8_t key, uint8_t modifiers) {
  if (!tud_mounted()) {
    ESP_LOGW(TAG, "No USB host, key dropped");
    return;
  }
  if (this->queue_.size() >= MAX_QUEUE)
    return;
  if (this->queue_.empty() && !this->key_down_)
    this->last_sent_ = millis();
  this->queue_.push_back({key, modifiers});
}

void UsbKvm::type(const std::string &text) {
  for (char c : text) {
    const auto u = static_cast<uint8_t>(c);
    if (u >= 128 || ASCII_TO_KEY[u][1] == 0)
      continue;
    this->tap(ASCII_TO_KEY[u][1], ASCII_TO_KEY[u][0] ? KEYBOARD_MODIFIER_LEFTSHIFT : 0);
  }
}

bool UsbKvm::alive(uint32_t timeout_ms) const {
  return this->heard_ && millis() - this->last_heartbeat_ < timeout_ms;
}

bool UsbKvm::take_line(std::string &line) {
  if (this->lines_.empty())
    return false;
  line = this->lines_.front();
  this->lines_.pop_front();
  return true;
}

void UsbKvm::loop() {
  this->read_events_();
  this->read_serial_();
  this->send_keys_();
}

void UsbKvm::read_serial_() {
  // Never answers: a host tty with echo on would send it straight back.
  uint8_t c;
  while (this->available() && this->read_byte(&c)) {
    if (c == '\n' || c == '\r') {
      if (this->line_ == "hb" || this->line_.rfind("hb|", 0) == 0) {
        this->heard_ = true;
        this->last_heartbeat_ = millis();
        ESP_LOGD(TAG, "Heartbeat");
        if (this->lines_.size() < 4)
          this->lines_.push_back(this->line_);
      } else if (this->line_.rfind("bye", 0) == 0 && this->lines_.size() < 4) {
        this->lines_.push_back(this->line_);
      }
      this->line_.clear();
    } else if (this->line_.size() < 64) {
      this->line_ += static_cast<char>(c);
    }
  }
}

void UsbKvm::send_keys_() {
  if (this->queue_.empty() && !this->key_down_)
    return;
  const uint32_t waited = millis() - this->last_sent_;
  if (!tud_mounted() || waited > GIVE_UP_MS) {
    ESP_LOGW(TAG, "USB host not taking keys, dropping %u", (unsigned) this->queue_.size());
    this->queue_.clear();
    this->key_down_ = false;
    return;
  }
  if (waited < KEY_GAP_MS || !tud_hid_ready())
    return;
  if (this->key_down_) {
    if (tud_hid_keyboard_report(0, 0, nullptr)) {
      this->key_down_ = false;
      this->last_sent_ = millis();
    }
    return;
  }
  const Stroke s = this->queue_.front();
  uint8_t keys[6] = {s.key};
  if (tud_hid_keyboard_report(0, s.modifiers, keys)) {
    this->queue_.pop_front();
    this->key_down_ = true;
    this->last_sent_ = millis();
  }
}

}  // namespace esphome::usb_kvm

// TinyUSB resolves these at link time when HID is enabled.
extern "C" {
const uint8_t *tud_hid_descriptor_report_cb(uint8_t) { return esphome::usb_kvm::HID_REPORT_DESCRIPTOR; }
uint16_t tud_hid_get_report_cb(uint8_t, uint8_t, hid_report_type_t, uint8_t *, uint16_t) { return 0; }
void tud_hid_set_protocol_cb(uint8_t, uint8_t protocol) {
  esphome::usb_kvm::post_event(protocol == HID_PROTOCOL_BOOT ? esphome::usb_kvm::UsbEvent::BOOT_PROTOCOL
                                                             : esphome::usb_kvm::UsbEvent::REPORT_PROTOCOL);
}
bool tud_hid_set_idle_cb(uint8_t, uint8_t) {
  esphome::usb_kvm::post_event(esphome::usb_kvm::UsbEvent::SET_IDLE);
  return true;
}
void tud_event_hook_cb(uint8_t, uint32_t id, bool in_isr) {
  using esphome::usb_kvm::UsbEvent;
  switch (id) {  // dcd_eventid_t
    case 1: esphome::usb_kvm::post_event(UsbEvent::RESET, in_isr); break;
    case 2: esphome::usb_kvm::post_event(UsbEvent::UNPLUGGED, in_isr); break;
    case 4: esphome::usb_kvm::post_event(UsbEvent::SUSPEND, in_isr); break;
    case 5: esphome::usb_kvm::post_event(UsbEvent::RESUME, in_isr); break;
    default: break;
  }
}
void tud_hid_set_report_cb(uint8_t, uint8_t, hid_report_type_t, const uint8_t *, uint16_t) {}
}
