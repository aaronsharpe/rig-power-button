#pragma once
// Short history of USB events with times, for the web page. Repeats within a few seconds are counted, not listed.
#include <cstdio>
#include <ctime>
#include <deque>
#include <string>

namespace usb_log {

struct Entry {
  std::string time, name;
  uint32_t ms;
  int count;
};
inline std::deque<Entry> entries;

inline void add(const char *name, time_t now, uint32_t ms) {
  for (auto it = entries.rbegin(); it != entries.rend() && ms - it->ms < 3000; ++it) {
    if (it->name == name) {
      it->count++;
      return;
    }
  }
  char t[16];
  if (now != 0) {
    struct tm tm;
    localtime_r(&now, &tm);
    strftime(t, sizeof(t), "%H:%M:%S", &tm);
  } else {
    snprintf(t, sizeof(t), "+%us", static_cast<unsigned>(ms / 1000));
  }
  entries.push_back({t, name, ms, 1});
  if (entries.size() > 30)
    entries.pop_front();
}

inline std::string text() {
  std::string s;
  for (const auto &e : entries) {
    if (!s.empty())
      s += ", ";
    s += e.time + " " + e.name;
    if (e.count > 1)
      s += " x" + std::to_string(e.count);
  }
  return s;
}

}  // namespace usb_log
