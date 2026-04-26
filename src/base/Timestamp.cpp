// Copyright 2024 tcpnet-lib authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "tcpnet/base/Timestamp.h"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace tcpnet {
namespace base {

Timestamp::Timestamp(int64_t microseconds) : microseconds_(microseconds) {}

Timestamp Timestamp::now() {
  auto now = std::chrono::steady_clock::now();
  auto duration = now.time_since_epoch();
  auto micros = std::chrono::duration_cast<std::chrono::microseconds>(duration)
                    .count();
  return Timestamp(static_cast<int64_t>(micros));
}

int64_t Timestamp::toMicrosecondsSinceEpoch() const {
  return microseconds_;
}

double Timestamp::toSecondsSinceEpoch() const {
  return static_cast<double>(microseconds_) / 1e6;
}

bool Timestamp::isValid() const {
  return microseconds_ != 0;
}

std::string Timestamp::toString() const {
  std::ostringstream oss;
  auto secs = static_cast<time_t>(microseconds_ / 1000000);
  auto frac = static_cast<int>(microseconds_ % 1000000);

  struct tm tm_time;
  gmtime_r(&secs, &tm_time);

  oss << std::put_time(&tm_time, "%Y-%m-%d %H:%M:%S");
  oss << '.' << std::setfill('0') << std::setw(6) << std::abs(frac);
  return oss.str();
}

std::string Timestamp::toStringShort() const {
  std::ostringstream oss;
  auto secs = static_cast<time_t>(microseconds_ / 1000000);
  auto frac = static_cast<int>(microseconds_ % 1000000);

  struct tm tm_time;
  gmtime_r(&secs, &tm_time);

  oss << std::put_time(&tm_time, "%Y%m%d%H%M%S");
  oss << frac;
  return oss.str();
}

int64_t Timestamp::operator-(const Timestamp& rhs) const {
  return microseconds_ - rhs.microseconds_;
}

bool Timestamp::operator<(const Timestamp& rhs) const {
  return microseconds_ < rhs.microseconds_;
}

bool Timestamp::operator==(const Timestamp& rhs) const {
  return microseconds_ == rhs.microseconds_;
}

}  // namespace base
}  // namespace tcpnet
