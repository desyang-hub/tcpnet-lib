// Copyright 2024 tcpnet-lib authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef TCPNET_NET_CHANNEL_H
#define TCPNET_NET_CHANNEL_H

#include <functional>
#include <memory>
#include <string>

#include <sys/epoll.h>

#include "tcpnet/base/NonCopyable.h"

namespace tcpnet {
namespace net {

class Poller;

/// \brief Event types that Channel monitors.
///
/// These constants correspond to epoll event flags and are used to specify
/// which events Channel should watch for on the associated file descriptor.
class EventTypes {
 public:
  enum Event {
    None   = 0,
    Read   = EPOLLIN,
    Write  = EPOLLOUT,
    Error  = EPOLLERR,
    HangUp = EPOLLHUP,
    All    = EPOLLIN | EPOLLOUT | EPOLLERR | EPOLLHUP,
  };
};

/// \brief Channel represents a monitored file descriptor and its associated events.
///
/// Channel does NOT own the file descriptor. The fd is managed externally
/// (e.g., by a Server or Connection). Channel's role is to:
///   1. Register/unregister events with Poller
///   2. Dispatch ready events to registered callbacks
///
/// This class is the core abstraction in the Reactor pattern, bridging the
/// Poller's low-level epoll notifications with application-level event handlers.
class Channel : private base::NonCopyable {
 public:
  /// \brief Callback type for read, write, error, and hang-up events.
  using Callback = std::function<void()>;

  /// \brief Construct a Channel for the given fd, bound to a Poller.
  ///
  /// \param poller The Poller that manages this Channel.
  /// \param fd     The file descriptor to monitor. Must be a valid fd.
  explicit Channel(Poller* poller, int fd);

  /// \brief Destructor unregisters the Channel from Poller if active.
  ~Channel();

  /// \brief Handle the event that has fired.
  ///
  /// Calls the appropriate callback based on the revents set by Poller.
  void handleEvent();

  /// \brief Set the file descriptor.
  void setFd(int fd);

  /// \brief Return the file descriptor.
  int fd() const { return fd_; }

  /// \brief Return the events that were requested.
  int events() const { return events_; }

  /// \brief Return the events that actually occurred (set by Poller).
  int revents() const { return revents_; }

  /// \brief Set the revents field (called by Poller).
  void setRevents(int revents) { revents_ = revents; }

  // --- Event registration ---

  /// \brief Set the events to watch for.
  ///
  /// Triggers a call to Poller::updateChannel() if this Channel is active.
  void setEvents(int events);

  /// \brief Activate this Channel by registering with Poller.
  void enableRead();

  /// \brief Activate this Channel and request write notifications.
  void enableWrite();

  /// \brief Deactivate write notifications on this Channel.
  void disableWrite();

  /// \brief Deactivate this Channel by unregistering from Poller.
  void disableAll();

  /// \brief Return true if the Channel is currently registered with Poller.
  bool isNoneEvent() const { return events_ == EventTypes::None; }

  /// \brief Return true if the Channel is active (registered with Poller).
  bool isActive() const { return fd_ >= 0; }

  // --- Callback accessors ---

  /// \brief Set the read event callback.
  void setReadCallback(Callback cb) { readCallback_ = std::move(cb); }

  /// \brief Set the write event callback.
  void setWriteCallback(Callback cb) { writeCallback_ = std::move(cb); }

  /// \brief Set the error event callback.
  void setErrorCallback(Callback cb) { errorCallback_ = std::move(cb); }

  /// \brief Set the hang-up event callback.
  void setHangUpCallback(Callback cb) { hangUpCallback_ = std::move(cb); }

  /// \brief Set the close callback (called in destructor).
  using CloseCallback = std::function<void()>;
  void setCloseCallback(CloseCallback cb) { closeCallback_ = std::move(cb); }

  /// \brief Return true if read event is being monitored.
  bool isReading() const { return isActive() && (events_ & EventTypes::Read); }

  /// \brief Return true if write event is being monitored.
  bool isWriting() const { return isActive() && (events_ & EventTypes::Write); }

  /// \brief Set the index used by Poller's internal tracking.
  void setIndex(int index) { index_ = index; }

  /// \brief Get the index used by Poller's internal tracking.
  int index() const { return index_; }

  /// \brief Return a human-readable name for this Channel (fd string).
  std::string toString() const;

 private:
  Poller* poller_;
  int fd_;
  int events_;       ///< events being watched (requested by user)
  int revents_;      ///< events that actually occurred (set by Poller)
  int index_;        ///< used by Poller to track this Channel

  // Callbacks
  Callback readCallback_;
  Callback writeCallback_;
  Callback errorCallback_;
  Callback hangUpCallback_;
  CloseCallback closeCallback_;
};

}  // namespace net
}  // namespace tcpnet

#endif  // TCPNET_NET_CHANNEL_H
