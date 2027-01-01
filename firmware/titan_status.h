#pragma once
// What the e-ink screen says about titan and the network. Plain C++ (no ESPHome), so it can be tested on a PC.
// Heartbeat line from titan, once a minute:  hb|<array text>|<array C>|<mutt C>|<ssd C>   ("-" = unknown)
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <string>
#include <vector>

namespace titan {

enum class State { OFF, ON, STARTING, ONLINE, NO_RESPONSE, USB_UNPLUGGED };
enum class Net { UNKNOWN, OK, DOWN };

struct Row {
  std::string left, right;  // right empty = centered
  bool alert{false};
};

static constexpr uint32_t TIMEOUT_MS = 5 * 60 * 1000;

class Status {
 public:
  bool hb_ever{false};    // a heartbeat has been set up (kept in flash); until then just ON/OFF
  bool usb_linked{true};
  bool wifi{false};
  std::string box_ip, public_ip;
  Net net{Net::UNKNOWN};
  time_t net_down_since{0};

  // t = clock time, 0 if the clock isn't set yet
  void set_power(bool on, uint32_t ms, time_t t) {
    if (this->power_known_ && on == this->power_)
      return;
    const time_t when = this->power_known_ ? t : 0;  // first reading: we don't know since when
    this->power_known_ = true;
    this->power_ = on;
    this->since_ = when;
    this->on_ms_ = ms;
    this->hb_session_ = false;
  }

  bool heartbeat(const std::string &line, uint32_t ms, time_t t) {
    if (line != "hb" && line.rfind("hb|", 0) != 0)
      return false;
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
  void net_result(bool ok, const std::string &ip, time_t t) {
    if (ok) {
      this->fails_ = 0;
      this->net = Net::OK;
      this->public_ip = clean_(ip, 39);
      return;
    }
    if (this->fails_ == 0)
      this->first_fail_ = t;
    if (this->fails_ < 2)
      this->fails_++;
    if (this->fails_ >= 2 && this->net != Net::DOWN) {
      this->net = Net::DOWN;
      this->net_down_since = this->first_fail_;
    }
  }
  bool net_recheck() const { return this->fails_ == 1; }

  State state(uint32_t ms) const {
    if (!this->power_)
      return State::OFF;
    if (!this->hb_ever)
      return State::ON;
    if (!this->hb_session_)
      return ms - this->on_ms_ < TIMEOUT_MS ? State::STARTING : State::NO_RESPONSE;
    if (ms - this->hb_ms_ < TIMEOUT_MS)
      return State::ONLINE;
    return this->usb_linked ? State::NO_RESPONSE : State::USB_UNPLUGGED;
  }

  static const char *name(State s) {
    switch (s) {
      case State::OFF: return "OFF";
      case State::ON: return "ON";
      case State::STARTING: return "STARTING";
      case State::ONLINE: return "ONLINE";
      case State::NO_RESPONSE: return "NO RESPONSE";
      default: return "USB UNPLUGGED";
    }
  }

  std::string array(uint32_t ms) const {
    if (this->state(ms) != State::ONLINE)
      return "unknown";
    return this->array_.empty() || this->array_ == "-" ? "unknown" : this->array_;
  }

  std::vector<Row> titan_rows(uint32_t ms, time_t now) const {
    std::vector<Row> r;
    switch (this->state(ms)) {
      case State::ONLINE:
        r.push_back({"Heartbeat", clock_(this->hb_time_, now)});
        r.push_back({"Array", this->array(ms), this->array_ == "DISK FAILED"});
        break;
      case State::STARTING:
        add_time_(r, "Power on", this->since_, now);
        r.push_back({"No heartbeat yet", ""});
        break;
      case State::NO_RESPONSE:
        if (this->hb_session_) {
          r.push_back({"Last seen", clock_(this->hb_time_, now)});
          r.push_back({"Array", "unknown"});
        } else {
          add_time_(r, "Power on", this->since_, now);
          r.push_back({"No heartbeat yet", ""});
        }
        break;
      case State::USB_UNPLUGGED:
        r.push_back({"Last seen", clock_(this->hb_time_, now)});
        r.push_back({"Check the cable", ""});
        break;
      case State::OFF:
        add_time_(r, "Off since", this->since_, now);
        break;
      case State::ON:
        break;
    }
    return r;
  }

  // Empty unless titan is online.
  std::vector<std::string> temps(uint32_t ms) const {
    if (this->state(ms) != State::ONLINE || this->temps_[0].empty())
      return {};
    return {"Arr " + deg_(this->temps_[0]), "Mutt " + deg_(this->temps_[1]), "SSD " + deg_(this->temps_[2])};
  }

  std::vector<Row> box_rows(time_t now) const {
    if (!this->wifi)
      return {{"NO WI-FI", "", true}};
    std::vector<Row> r;
    if (this->net == Net::DOWN) {
      r.push_back({"Internet", "DOWN", true});
      r.push_back({"Since", clock_(this->net_down_since, now)});
    } else {
      r.push_back({"Internet", this->net == Net::OK ? "OK" : "checking"});
      r.push_back({"Public", this->public_ip.empty() ? "-" : this->public_ip});
    }
    r.push_back({"Box", this->box_ip.empty() ? "-" : this->box_ip});
    return r;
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
    for (auto &r : this->titan_rows(ms, now))
      k += '|' + r.left + r.right;
    for (auto &t : this->temps(ms))
      k += '|' + t;
    for (auto &r : this->box_rows(now))
      k += '|' + r.left + r.right;
    return k + '|' + format_(now, "%j");
  }

 protected:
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
  uint32_t on_ms_{0}, hb_ms_{0};
  time_t since_{0}, hb_time_{0}, first_fail_{0};
  uint8_t fails_{0};
  std::string array_, temps_[3];
};

inline Status status;

}  // namespace titan
