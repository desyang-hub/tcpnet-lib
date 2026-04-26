// Copyright 2024 tcpnet-lib authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "tcpnet/base/logging.h"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <iostream>

namespace tcpnet {
namespace base {

Logger::Logger(Level level, LogSource source)
    : level_(level), source_(source) {
  stream_ << "[";

  auto now = std::chrono::system_clock::now();
  auto time_t_now = std::chrono::system_clock::to_time_t(now);
  struct tm tm_time;
  localtime_r(&time_t_now, &tm_time);

  // Format time manually to avoid std::put_time manipulator issues
  char timeBuf[32];
  std::strftime(timeBuf, sizeof(timeBuf), "%H:%M:%S", &tm_time);
  stream_ << timeBuf;
  stream_ << "] ";

  switch (level_) {
    case DEBUG:
      stream_ << "DEBUG ";
      break;
    case INFO:
      stream_ << "INFO ";
      break;
    case ERROR:
      stream_ << "ERROR ";
      break;
  }

  stream_ << source_.file << ":" << source_.line << "] ";
}

Logger::~Logger() {
  stream_ << '\n';
  switch (level_) {
    case DEBUG:
    case INFO:
      std::cout << stream_.str();
      break;
    case ERROR:
      std::cerr << stream_.str();
      break;
  }
}

}  // namespace base
}  // namespace tcpnet
