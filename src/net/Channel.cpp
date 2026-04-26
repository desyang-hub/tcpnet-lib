// Copyright 2024 tcpnet-lib authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "tcpnet/net/Channel.h"

#include "tcpnet/net/Poller.h"

#include <sys/epoll.h>

namespace tcpnet {
namespace net {

Channel::Channel(Poller* poller, int fd)
    : poller_(poller),
      fd_(fd),
      events_(EventTypes::None),
      revents_(0),
      index_(-1) {
}

Channel::~Channel() {
  if (isActive()) {
    disableAll();
  }
  if (closeCallback_) {
    closeCallback_();
  }
}

void Channel::handleEvent() {
  if (revents_ & (EPOLLHUP | EPOLLERR)) {
    if (hangUpCallback_) {
      hangUpCallback_();
    }
    if (errorCallback_) {
      errorCallback_();
    }
  }

  if (revents_ & EPOLLIN) {
    if (readCallback_) {
      readCallback_();
    }
  }

  if (revents_ & EPOLLOUT) {
    if (writeCallback_) {
      writeCallback_();
    }
  }
}

void Channel::setFd(int fd) {
  fd_ = fd;
}

void Channel::setEvents(int events) {
  events_ = events;
  if (isActive()) {
    poller_->updateChannel(this);
  }
}

void Channel::enableRead() {
  setEvents(EventTypes::Read);
  if (isActive()) {
    poller_->updateChannel(this);
  }
}

void Channel::enableWrite() {
  setEvents(events_ | EventTypes::Write);
  if (isActive()) {
    poller_->updateChannel(this);
  }
}

void Channel::disableWrite() {
  setEvents(events_ & ~EventTypes::Write);
  if (isActive()) {
    poller_->updateChannel(this);
  }
}

void Channel::disableAll() {
  events_ = EventTypes::None;
  if (isActive()) {
    poller_->removeChannel(this);
  }
}

std::string Channel::toString() const {
  return "[fd=" + std::to_string(fd_) + "]";
}

}  // namespace net
}  // namespace tcpnet
