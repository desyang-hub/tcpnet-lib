// Copyright 2024 tcpnet-lib authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef TCPNET_BASE_NONCOPYABLE_H
#define TCPNET_BASE_NONCOPYABLE_H

namespace tcpnet {
namespace base {

/// \brief NonCopyable is a base class that disables copying and assignment.
///
/// Derived classes cannot be copied or assigned, ensuring unique ownership.
/// This is the preferred C++11 approach over boost::noncopyable.
class NonCopyable {
 public:
  NonCopyable() = default;
  ~NonCopyable() = default;

  /// \brief Deleted copy constructor to prevent copying.
  NonCopyable(const NonCopyable&) = delete;

  /// \brief Deleted copy assignment operator to prevent assignment.
  NonCopyable& operator=(const NonCopyable&) = delete;
};

}  // namespace base
}  // namespace tcpnet

#endif  // TCPNET_BASE_NONCOPYABLE_H
