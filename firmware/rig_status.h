#pragma once
// What the e-ink screen says about the rig and the network. Plain C++ (no ESPHome), so it can be tested on a PC.
// Lines from the rig:
//   hb|<array text>|<array C>|<mutt C>|<ssd C>   once a minute ("-" = unknown)
//   bye|shutdown   or   bye|reboot               at the start of a clean stop
// Boot stages come from the USB link: a BIOS sets up the keyboard, and only an operating system sets up the serial port.
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <string>
#include <vector>

namespace rig {

inline std::string upper(std::string s) {
  for (auto &c : s)
    if (c >= 'a' && c <= 'z')
      c -= 'a' - 'A';
  return s;
}

enum class State {
  OFF, ON, STARTING, BIOS, BOOTING, ONLINE, SHUTTING_DOWN, REBOOTING, NO_RESPONSE, USB_UNPLUGGED
};
enum class Usb { RESET, MOUNTED, SERIAL_SET_UP };
enum class Net { UNKNOWN, OK, DOWN };

struct Row {
  std::string left, right;  // right empty = centered
  bool alert{false};
};

static constexpr uint32_t TIMEOUT_MS = 5 * 60 * 1000;
static constexpr uint32_t REPLUG_MS = 5000;       // a running OS sets up the serial port this soon after a USB reset
static constexpr uint32_t REPLUG_HB_MS = 90000;   // ... and its last heartbeat is no older than this

class Status {
 public:
  bool hb_ever{false};    // a heartbeat has been set up (kept in flash); until then just ON/OFF
  bool usb_linked{true};
  bool wifi{false};
  std::string box_ip, public_ip;
  Net net{Net::UNKNOWN};

  // t = clock time, 0 if the clock isn't set yet
  void set_power(bool on, uint32_t ms, time_t t) {
    if (this->power_known_ && on == this->power_)
      return;
    const bool first = !this->power_known_;  // the box just started: we don't know since when
    this->was_up_ = !on && !first && (this->hb_session_ || this->stage_ != Stage::NONE);
    this->clean_stop_ = !on && this->bye_;
    this->power_known_ = true;
    this->power_ = on;
    this->new_boot_(ms, first ? 0 : t, Stage::NONE);
    this->boot_seen_ = !first;
    this->restarted_ = false;
  }

  void usb_event(Usb e, uint32_t ms, time_t t) {
    if (!this->power_)
      return;
    if (e == Usb::RESET) {
      this->reset_pending_ = true;
      this->mounted_ = false;
      this->reset_ms_ = ms;
      this->reset_time_ = t;
    } else if (e == Usb::MOUNTED) {
      this->mounted_ = true;
      if (!this->hb_session_)
        this->reach_(Stage::BIOS, ms);
    } else {
      const bool was_pending = this->reset_pending_;
      this->reset_pending_ = false;
      if (this->bye_ || (was_pending && this->hb_session_ && ms - this->hb_ms_ > REPLUG_HB_MS))
        this->restart_(this->reset_ms_, this->reset_time_);
      if (!this->hb_session_)
        this->reach_(Stage::OS, ms);
    }
  }

  // Call about once a second: a USB reset that the OS doesn't follow up on is a reboot, not a replugged cable.
  void tick(uint32_t ms) {
    if (!this->reset_pending_ || !this->mounted_ || ms - this->reset_ms_ < REPLUG_MS)
      return;
    this->reset_pending_ = false;
    if (this->hb_session_ || this->bye_) {
      this->restart_(this->reset_ms_, this->reset_time_);
      this->reach_(Stage::BIOS, ms);
    }
  }

  bool bye(const std::string &line, uint32_t ms, time_t t) {
    if (line != "bye" && line.rfind("bye|", 0) != 0)
      return false;
    this->bye_ = true;
    this->bye_reboot_ = line == "bye|reboot";
    this->bye_ms_ = ms;
    this->bye_time_ = t;
    return true;
  }

  bool heartbeat(const std::string &line, uint32_t ms, time_t t) {
    if (line != "hb" && line.rfind("hb|", 0) != 0)
      return false;
    if (this->bye_ && ms - this->bye_ms_ < TIMEOUT_MS)
      return false;  // cron still runs for a while during a shutdown
    this->bye_ = false;
    std::vector<std::string> f;
    size_t start = 0, bar;
    while ((bar = line.find('|', start)) != std::string::npos) {
      f.push_back(line.substr(start, bar - start));
      start = bar + 1;
    }
    f.push_back(line.substr(start));
    this->array_ = f.size() > 1 ? clean_(f[1], 14) : "";
    for (size_t i = 0; i < 3; i++)
      this->temps_[i] = f.size() > i + 2 ? clean_(f[i + 2], 3) : "";
    this->hb_ever = this->hb_session_ = true;
    this->hb_ms_ = ms;
    this->hb_time_ = t;
    return true;
  }

  // Two failures in a row count as down, so one lost request doesn't flash the screen.
  void net_result(bool ok, const std::string &ip) {
    if (ok) {
      this->fails_ = 0;
      this->net = Net::OK;
      this->public_ip = clean_(ip, 39);
      return;
    }
    if (this->fails_ < 2)
      this->fails_++;
    if (this->fails_ >= 2)
      this->net = Net::DOWN;
  }
  bool net_recheck() const { return this->fails_ == 1; }

  State state(uint32_t ms) const {
    if (!this->power_)
      return State::OFF;
    if (!this->hb_ever)
      return State::ON;
    if (this->bye_) {
      if (ms - this->bye_ms_ >= TIMEOUT_MS)
        return State::NO_RESPONSE;
      return this->bye_reboot_ ? State::REBOOTING : State::SHUTTING_DOWN;
    }
    if (!this->hb_session_) {
      if (ms - this->progress_ms_ >= TIMEOUT_MS)
        return State::NO_RESPONSE;
      if (!this->boot_seen_ || this->stage_ == Stage::NONE)
        return State::STARTING;
      return this->stage_ == Stage::BIOS ? State::BIOS : State::BOOTING;
    }
    if (ms - this->hb_ms_ < TIMEOUT_MS)
      return State::ONLINE;
    return this->usb_linked ? State::NO_RESPONSE : State::USB_UNPLUGGED;
  }

  static const char *name(State s) {
    switch (s) {
      case State::OFF: return "OFF";
      case State::ON: return "ON";
      case State::STARTING: return "STARTING";
      case State::BIOS: return "BIOS";
      case State::BOOTING: return "BOOTING";
      case State::ONLINE: return "ONLINE";
      case State::SHUTTING_DOWN: return "SHUTTING DOWN";
      case State::REBOOTING: return "REBOOTING";
      case State::NO_RESPONSE: return "NO RESPONSE";
      default: return "USB UNPLUGGED";
    }
  }

  std::string array(uint32_t ms) const {
    if (this->state(ms) != State::ONLINE)
      return "unknown";
    return this->array_.empty() || this->array_ == "-" ? "unknown" : this->array_;
  }

  std::vector<Row> rig_rows(uint32_t ms, time_t now) const {
    std::vector<Row> r;
    switch (this->state(ms)) {
      case State::ONLINE:
        r.push_back({"Heartbeat", clock_(this->hb_time_, now)});
        r.push_back({"Array", this->array(ms), this->array_ == "DISK FAILED"});
        break;
      case State::STARTING:
      case State::BIOS:
      case State::BOOTING:
        this->add_start_(r, now);
        r.push_back({"No heartbeat yet", ""});
        break;
      case State::SHUTTING_DOWN:
      case State::REBOOTING:
        add_time_(r, "Since", this->bye_time_, now);
        break;
      case State::NO_RESPONSE:
        if (this->bye_) {
          add_time_(r, "Since", this->bye_time_, now);
          r.push_back({"Stuck stopping", ""});
        } else if (this->hb_session_) {
          r.push_back({"Last seen", clock_(this->hb_time_, now)});
          r.push_back({"Array", "unknown"});
        } else {
          this->add_start_(r, now);
          const bool known = this->boot_seen_ && this->stage_ != Stage::NONE;
          r.push_back({!known ? "No heartbeat yet" : this->stage_ == Stage::BIOS ? "Stuck in BIOS" : "Stuck booting", ""});
        }
        break;
      case State::USB_UNPLUGGED:
        r.push_back({"Last seen", clock_(this->hb_time_, now)});
        r.push_back({"Check the cable", ""});
        break;
      case State::OFF:
        add_time_(r, "Off since", this->since_, now);
        if (this->clean_stop_)
          r.push_back({"Clean shutdown", ""});
        else if (this->was_up_ && this->hb_ever)
          r.push_back({"No shutdown seen", ""});
        break;
      case State::ON:
        break;
    }
    return r;
  }

  // Hottest array, mutt and SSD drive. Empty unless the rig is online.
  std::vector<std::string> temps(uint32_t ms) const {
    if (this->state(ms) != State::ONLINE || this->temps_[0].empty())
      return {};
    return {deg_(this->temps_[0]), deg_(this->temps_[1]), deg_(this->temps_[2])};
  }

  std::vector<Row> box_rows() const {
    if (!this->wifi)
      return {{"NO WI-FI", "", true}};
    std::string ip = this->net == Net::DOWN ? "OFFLINE" : this->public_ip.empty() ? "checking" : this->public_ip;
    return {{"Public", ip}, {"Box", this->box_ip.empty() ? "-" : this->box_ip}};
  }

  // Changes here redraw right away. Digits in the array text are dropped, so "Parity 42%" isn't a change every minute.
  std::string urgent_key(uint32_t ms) const {
    std::string k = name(this->state(ms));
    k += '|';
    for (char c : this->array(ms))
      if (c < '0' || c > '9')
        k += c;
    k += '|';
    k += this->wifi ? std::to_string(static_cast<int>(this->net)) + this->public_ip + "|" + this->box_ip : "nowifi";
    return k;
  }

  // Everything on the screen plus the date, so an unchanged screen isn't redrawn but still gets one refresh a day.
  std::string full_key(uint32_t ms, time_t now) const {
    std::string k = this->urgent_key(ms);
    for (auto &r : this->rig_rows(ms, now))
      k += '|' + r.left + r.right;
    for (auto &t : this->temps(ms))
      k += '|' + t;
    for (auto &r : this->box_rows())
      k += '|' + r.left + r.right;
    return k + '|' + format_(now, "%j");
  }

 protected:
  enum class Stage { NONE, BIOS, OS };

  void new_boot_(uint32_t ms, time_t t, Stage stage) {
    this->since_ = t;
    this->progress_ms_ = ms;
    this->stage_ = stage;
    this->hb_session_ = this->bye_ = this->reset_pending_ = this->mounted_ = false;
  }
  void restart_(uint32_t ms, time_t t) {
    this->new_boot_(ms, t, Stage::NONE);
    this->boot_seen_ = this->restarted_ = true;
  }
  void reach_(Stage stage, uint32_t ms) {
    if (stage <= this->stage_)
      return;
    this->stage_ = stage;
    this->progress_ms_ = ms;
  }
  void add_start_(std::vector<Row> &r, time_t now) const {
    add_time_(r, this->restarted_ ? "Restarted" : "Power on", this->since_, now);
  }
  static std::string clean_(const std::string &s, size_t max) {
    std::string o;
    for (char c : s)
      if (c >= 32 && c < 127 && o.size() < max)
        o += c;
    return o;
  }
  static std::string deg_(const std::string &t) { return t.empty() || t == "-" ? "-" : t + "\u00b0"; }
  static std::string format_(time_t t, const char *fmt) {
    if (t == 0)
      return "--:--";
    char buf[24];
    struct tm tm;
    localtime_r(&t, &tm);
    strftime(buf, sizeof(buf), fmt, &tm);
    return buf;
  }
  static std::string clock_(time_t t, time_t now) {
    return format_(t, format_(t, "%F") == format_(now, "%F") ? "%H:%M" : "%b %d %H:%M");
  }
  static void add_time_(std::vector<Row> &r, const char *label, time_t t, time_t now) {
    if (t != 0)
      r.push_back({label, clock_(t, now)});
  }

  bool power_{false}, power_known_{false}, hb_session_{false};
  bool boot_seen_{false}, restarted_{false};      // this boot was watched from its start / it began without a power-off
  bool reset_pending_{false}, mounted_{false};
  bool bye_{false}, bye_reboot_{false}, clean_stop_{false}, was_up_{false};
  Stage stage_{Stage::NONE};
  uint32_t progress_ms_{0}, hb_ms_{0}, reset_ms_{0}, bye_ms_{0};
  time_t since_{0}, hb_time_{0}, reset_time_{0}, bye_time_{0};
  uint8_t fails_{0};
  std::string array_, temps_[3];
};

inline Status status;

}  // namespace rig
