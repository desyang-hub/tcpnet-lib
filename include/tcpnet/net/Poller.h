// Copyright 2024 tcpnet-lib authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef TCPNET_NET_POLLER_H
#define TCPNET_NET_POLLER_H

#include <sys/epoll.h>
#include <cstdint>
#include <unordered_map>
#include <vector>

#include "tcpnet/base/NonCopyable.h"

namespace tcpnet {
namespace net {

class Channel;

/// \brief Poller encapsulates the epoll system call.
///
/// Poller is the I/O multiplexing backend in the Reactor pattern. It:
///   1. Maintains an epoll file descriptor
///   2. Manages a map of active Channels keyed by fd
///   3. Provides poll() to wait for readiness, and update/remove to modify the
///      epoll interest set
///
/// Thread safety: Poller is NOT thread-safe. It must only be accessed from the
/// single thread running the associated EventLoop::loop().
class Poller : private base::NonCopyable {
 public:
  /// \brief Default constructor creates the epoll instance.
  Poller();

  /// \brief Destructor closes the epoll file descriptor.
  ~Poller();

  /// \brief Wait for I/O events, populating the ready channel list.
  ///
  /// \param timeoutMs  Milliseconds to block (-1 for infinite wait).
  /// \param activeChannels  Output parameter for ready Channels.
  /// \return Number of ready channels (always equals activeChannels->size()).
  int poll(int timeoutMs, std::vector<Channel*>* activeChannels);

  /// \brief Add or modify a Channel's events in the epoll interest set.
  ///
  /// \param channel  The Channel to add or modify.
  void updateChannel(Channel* channel);

  /// \brief Remove a Channel from the epoll interest set.
  ///
  /// \param channel  The Channel to remove.
  void removeChannel(Channel* channel);

  /// \brief Return true if the Channel is currently being polled.
  bool hasChannel(Channel* channel) const;

  /// \brief Return the epoll file descriptor.
  int epollFd() const { return epollFd_; }

 private:
  /// \brief Structure mapping fd -> Channel for efficient lookup.
  using ChannelMap = std::unordered_map<int, Channel*>;
  ChannelMap channels_;

  /// \brief The epoll file descriptor.
  int epollFd_;

  /// \brief Buffer for epoll_wait results.
  std::vector<epoll_event> activeEvents_;

};

}  // namespace net
}  // namespace tcpnet

#endif  // TCPNET_NET_POLLER_H
