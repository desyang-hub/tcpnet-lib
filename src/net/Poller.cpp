// Copyright 2024 tcpnet-lib authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "tcpnet/net/Poller.h"

#include "tcpnet/net/Channel.h"

#include <errno.h>
#include <string.h>
#include <unistd.h>

#include <iostream>

namespace tcpnet {
namespace net {

namespace {
constexpr int kInitEventListSize = 1024;
}  // namespace

Poller::Poller()
    : epollFd_(epoll_create1(EPOLL_CLOEXEC)),
      activeEvents_(kInitEventListSize) {
  if (epollFd_ < 0) {
    std::cerr << "Poller::Poller() failed to create epoll fd: "
              << strerror(errno) << std::endl;
  }
}

Poller::~Poller() {
  // Channels are cleaned up by Channel destructor calling removeChannel().
  channels_.clear();
  ::close(epollFd_);
}

int Poller::poll(int timeoutMs, std::vector<Channel*>* activeChannels) {
  if (activeChannels) {
    activeChannels->clear();
  }

  int numEvents = epoll_wait(epollFd_,
                             &activeEvents_[0],
                             static_cast<int>(activeEvents_.size()),
                             timeoutMs);

  if (numEvents > 0) {
    for (int i = 0; i < numEvents; ++i) {
      Channel* channel = static_cast<Channel*>(activeEvents_[i].data.ptr);
      channel->setRevents(activeEvents_[i].events);
      if (activeChannels) {
        activeChannels->push_back(channel);
      }
    }
  } else if (numEvents == 0) {
    // Timeout - nothing to do
  } else {
    if (errno != EINTR) {
      std::cerr << "Poller::poll() error: " << strerror(errno) << std::endl;
    }
  }

  return numEvents;
}

void Poller::updateChannel(Channel* channel) {
  int op = EPOLL_CTL_ADD;
  int fd = channel->fd();

  if (hasChannel(channel)) {
    op = EPOLL_CTL_MOD;
  } else {
    channels_[fd] = channel;
  }

  epoll_event ev{};
  ev.events = static_cast<uint32_t>(channel->events());
  ev.data.ptr = channel;

  if (::epoll_ctl(epollFd_, op, fd, &ev)) {
    std::cerr << "Poller::updateChannel() epoll_ctl failed: "
              << strerror(errno) << std::endl;
  }
}

void Poller::removeChannel(Channel* channel) {
  if (::epoll_ctl(epollFd_, EPOLL_CTL_DEL, channel->fd(), nullptr)) {
    std::cerr << "Poller::removeChannel() epoll_ctl failed: "
              << strerror(errno) << std::endl;
  }
  channels_.erase(channel->fd());
}

bool Poller::hasChannel(Channel* channel) const {
  return channels_.find(channel->fd()) != channels_.end();
}

}  // namespace net
}  // namespace tcpnet
