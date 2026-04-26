// Copyright 2024 tcpnet-lib authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef TCPNET_BASE_LOGGING_H
#define TCPNET_BASE_LOGGING_H

#include <sstream>

namespace tcpnet {
namespace base {

/// \brief LogSource wraps a source location for logging.
struct LogSource {
  const char* file;
  int line;
};

/// \brief Logger outputs formatted log messages with timestamp and source info.
///
/// Constructing a Logger records the timestamp, log level, and source location.
/// Streaming data into it accumulates the message. On destruction, the
/// complete message is printed to cout (INFO) or cerr (ERROR).
class Logger {
 public:
  enum Level { DEBUG, INFO, ERROR };

  /// \brief Construct a Logger with the given level and source location.
  Logger(Level level, LogSource source);

  /// \brief Destructor outputs the log message.
  ~Logger();

  /// \brief Return the underlying stringstream for streaming data.
  std::ostringstream& stream() { return stream_; }

 private:
  Level level_;
  LogSource source_;
  std::ostringstream stream_;
};

/// \brief LOG_DEBUG logs a message at DEBUG level.
///
/// Usage: LOG_DEBUG << "Connection [" << name << "] created";
#define LOG_DEBUG tcpnet::base::Logger(tcpnet::base::Logger::DEBUG, \
    {__FILE__, __LINE__}).stream()

/// \brief LOG_INFO logs a message at INFO level.
///
/// Usage: LOG_INFO << "Connection from " << address;
#define LOG_INFO tcpnet::base::Logger(tcpnet::base::Logger::INFO, \
    {__FILE__, __LINE__}).stream()

/// \brief LOG_ERROR logs a message at ERROR level.
///
/// Usage: LOG_ERROR << "Failed to accept: " << strerror(errno);
#define LOG_ERROR tcpnet::base::Logger(tcpnet::base::Logger::ERROR, \
    {__FILE__, __LINE__}).stream()

}  // namespace base
}  // namespace tcpnet

#endif  // TCPNET_BASE_LOGGING_H
