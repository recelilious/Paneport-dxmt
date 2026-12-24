// SPDX-FileCopyrightText: 2026 recelilious and the Paneport contributors
// SPDX-License-Identifier: LGPL-2.1-or-later

#pragma once

#include <algorithm>
#include <cstdint>

namespace dxmt {

/**
 * Adds up how long the GPU worked on a queue's command buffers, so that a session's log says it.
 * A report is due every ten seconds in a session's first ten minutes and every minute after that,
 * since the host keeps only so many lines of a session. One thread calls it, in the queue's order.
 */
class GpuTimeLog {
public:
  struct Report {
    uint64_t busy_ms;
    uint64_t window_ms;
    uint32_t command_buffers;
    uint32_t frames;
  };

  /** Takes a finished command buffer, with its times in ns. Returns true when a report is due. */
  bool
  add(uint64_t start_ns, uint64_t end_ns, bool presents, Report &report) {
    if (!start_ns || end_ns < start_ns) // one that failed has no times
      return false;
    if (!window_start_ns_)
      window_start_ns_ = start_ns;
    command_buffers_++;
    frames_ += presents;
    // The GPU can work on two command buffers at once, and that time counts once.
    uint64_t from = std::max(start_ns, last_end_ns_);
    if (end_ns > from)
      busy_ns_ += end_ns - from;
    last_end_ns_ = std::max(end_ns, last_end_ns_);

    uint64_t window_ns = last_end_ns_ - window_start_ns_;
    if (window_ns < (reports_ < kShortReports ? kShortWindow : kLongWindow))
      return false;
    report = {busy_ns_ / kMillisecond, window_ns / kMillisecond, command_buffers_, frames_};
    reports_++;
    window_start_ns_ = last_end_ns_;
    busy_ns_ = 0;
    command_buffers_ = 0;
    frames_ = 0;
    return true;
  }

private:
  static constexpr uint64_t kMillisecond = 1'000'000;
  static constexpr uint64_t kShortWindow = 10'000 * kMillisecond;
  static constexpr uint64_t kLongWindow = 60'000 * kMillisecond;
  static constexpr uint32_t kShortReports = 60;

  uint64_t window_start_ns_ = 0;
  uint64_t last_end_ns_ = 0;
  uint64_t busy_ns_ = 0;
  uint32_t command_buffers_ = 0;
  uint32_t frames_ = 0;
  uint32_t reports_ = 0;
};

} // namespace dxmt
