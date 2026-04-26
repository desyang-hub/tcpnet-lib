// Copyright 2024 tcpnet-lib authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "tcpnet/net/TcpConnection.h"

#include <arpa/inet.h>
#include <errno.h>
#include <string.h>
#include <unistd.h>

#include <iostream>

#include "tcpnet/base/logging.h"
#include "tcpnet/net/EventLoop.h"

namespace tcpnet {
namespace net {

TcpConnection::TcpConnection(EventLoop* loop,
                             int fd,
                             const std::string& name,
                             const std::string& peerAddr,
                             uint16_t peerPort)
    : loop_(loop),
      fd_(fd),
      name_(name),
      peerAddr_(peerAddr),
      peerPort_(peerPort),
      channel_(std::make_unique<Channel>(loop_->poller(), fd_)) {
  // The channel's read callback wraps TcpConnection::handleRead.
  channel_->setReadCallback(
      std::bind(&TcpConnection::handleRead, this));
  channel_->setWriteCallback(
      std::bind(&TcpConnection::handleWrite, this));
  channel_->setCloseCallback(
      std::bind(&TcpConnection::handleClose, this));
  channel_->setErrorCallback(
      std::bind(&TcpConnection::handleError, this));
  channel_->enableRead();
}

TcpConnection::~TcpConnection() {
  LOG_DEBUG << "TcpConnection::~TcpConnection() [" << name_
            << "] fd=" << fd_;
}

bool TcpConnection::send(const void* buf, size_t len) {
  if (fd_ < 0) {
    return false;
  }

  ssize_t n = ::write(fd_, buf, len);
  if (n >= 0) {
    if (static_cast<size_t>(n) == len) {
      return true;
    }
    // Partial write succeeded.
    return true;
  }

  if (errno == EAGAIN || errno == EWOULDBLOCK) {
    // Write buffer full, enable write event for later.
    channel_->enableWrite();
    return false;
  }

  LOG_ERROR << "TcpConnection::send() write() error on [" << name_
            << "]: " << strerror(errno);
  return false;
}

void TcpConnection::close() {
  if (fd_ >= 0) {
    channel_->disableAll();
    ::shutdown(fd_, SHUT_WR);
    closeCallback_(this);
    ::close(fd_);
    fd_ = -1;
  }
}

void TcpConnection::handleRead() {
  char buf[4096];
  ssize_t n = ::read(fd_, buf, sizeof(buf));

  if (n > 0) {
    if (readCallback_) {
      readCallback_(buf, static_cast<size_t>(n));
    }
  } else if (n == 0) {
    // Peer closed the connection.
    handleClose();
  } else {
    if (errno != EAGAIN && errno != EWOULDBLOCK) {
      LOG_ERROR << "TcpConnection::handleRead() read() error on ["
                << name_ << "]: " << strerror(errno);
    }
    handleClose();
  }
}

void TcpConnection::handleWrite() {
  channel_->disableWrite();
  if (writeCallback_) {
    writeCallback_();
  }
}

void TcpConnection::handleClose() {
  if (fd_ >= 0) {
    ::close(fd_);
    fd_ = -1;
  }
  if (closeCallback_) {
    closeCallback_(this);
  }
}

void TcpConnection::handleError() {
  if (errorCallback_) {
    errorCallback_();
  }
}

}  // namespace net
}  // namespace tcpnet
