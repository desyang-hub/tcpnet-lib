// Copyright 2024 tcpnet-lib authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef TCPNET_BASE_TIMESTAMP_H
#define TCPNET_BASE_TIMESTAMP_H

#include <cstdint>
#include <string>

namespace tcpnet {
namespace base {

/// \brief Timestamp represents a point in time with microsecond precision.
///
/// Internally stored as microseconds since UNIX epoch (1970-01-01 00:00:00 UTC).
/// Provides common time manipulation and formatting utilities.
class Timestamp {
 public:
  /// \brief Default constructor creates an invalid (zero) timestamp.
  Timestamp() : microseconds_(0) {}

  /// \brief Construct from microseconds since UNIX epoch.
  /// \param microseconds Microseconds since UNIX epoch.
  explicit Timestamp(int64_t microseconds);

  /// \brief Returns the current time as a Timestamp.
  static Timestamp now();

  /// \brief Returns the current time as microseconds since UNIX epoch.
  int64_t toMicrosecondsSinceEpoch() const;

  /// \brief Returns the current time as a double in seconds.
  double toSecondsSinceEpoch() const;

  /// \brief Returns true if this timestamp is valid (non-zero).
  bool isValid() const;

  /// \brief Returns a human-readable string representation.
  std::string toString() const;

  /// \brief Returns a concise timestamp string (YYYYMMDDHHMMSS.microseconds).
  std::string toStringShort() const;

  /// \brief Returns the number of microseconds between this and rhs.
  int64_t operator-(const Timestamp& rhs) const;

  /// \brief Returns true if this timestamp is earlier than rhs.
  bool operator<(const Timestamp& rhs) const;

  /// \brief Returns true if this timestamp equals rhs.
  bool operator==(const Timestamp& rhs) const;

 private:
  int64_t microseconds_;
};

}  // namespace base
}  // namespace tcpnet

#endif  // TCPNET_BASE_TIMESTAMP_H
