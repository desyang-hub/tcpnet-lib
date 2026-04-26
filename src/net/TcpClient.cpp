// Copyright 2024 tcpnet-lib authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "tcpnet/net/TcpClient.h"

#include <arpa/inet.h>
#include <errno.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sstream>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include <iostream>

#include "tcpnet/base/logging.h"
#include "tcpnet/net/Channel.h"
#include "tcpnet/net/EventLoop.h"
#include "tcpnet/net/TcpConnection.h"

namespace tcpnet {
namespace net {

TcpClient::TcpClient(EventLoop* loop, const std::string& name)
    : loop_(loop),
      name_(name),
      sockFd_(-1),
      connectChannel_(nullptr) {
}

TcpClient::~TcpClient() {
  LOG_DEBUG << "TcpClient::~TcpClient() [" << name_ << "]";

  if (connectChannel_) {
    connectChannel_->disableAll();
    delete connectChannel_;
    connectChannel_ = nullptr;
  }

  if (sockFd_ >= 0) {
    ::close(sockFd_);
    sockFd_ = -1;
  }
}

void TcpClient::connect(const std::string& host, int port) {
  loop_->assertInLoopThread();
  host_ = host;
  port_ = port;

  // Resolve hostname.
  struct hostent* he = ::gethostbyname(host_.c_str());
  if (!he) {
    LOG_ERROR << "TcpClient::connect() gethostbyname() failed for ["
              << name_ << "] host " << host_ << ": " << strerror(errno);
    return;
  }

  // Create non-blocking socket.
  sockFd_ = ::socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
  if (sockFd_ < 0) {
    LOG_ERROR << "TcpClient::connect() socket() failed for ["
              << name_ << "]: " << strerror(errno);
    return;
  }

  struct sockaddr_in addr;
  memset(&addr, 0, sizeof(addr));
  addr.sin_family = AF_INET;
  addr.sin_port = htons(port_);
  memcpy(&addr.sin_addr, he->h_addr, he->h_length);

  // Initiate non-blocking connect.
  int ret = ::connect(sockFd_,
                      reinterpret_cast<struct sockaddr*>(&addr),
                      sizeof(addr));
  if (ret < 0 && errno != EINPROGRESS) {
    LOG_ERROR << "TcpClient::connect() connect() failed for ["
              << name_ << "] to " << host_ << ":" << port_
              << ": " << strerror(errno);
    ::close(sockFd_);
    sockFd_ = -1;
    return;
  }

  // Monitor for write event (connect completion).
  connectChannel_ = new Channel(loop_->poller(), sockFd_);
  connectChannel_->setWriteCallback(
      std::bind(&TcpClient::handleConnect, this));
  connectChannel_->setErrorCallback(
      std::bind(&TcpClient::handleConnectError, this));
  connectChannel_->enableWrite();

  LOG_INFO << "TcpClient [" << name_ << "] connecting to "
           << host_ << ":" << port_ << " (fd=" << sockFd_ << ")";
}

void TcpClient::close() {
  loop_->assertInLoopThread();
  if (connection_) {
    connection_->close();
  }
}

bool TcpClient::send(const void* buf, size_t len) {
  loop_->assertInLoopThread();
  if (!connection_) {
    return false;
  }
  return connection_->send(buf, len);
}

void TcpClient::sendAsync(const void* buf, size_t len) {
  if (!connection_) {
    return;
  }
  // Capture buf and len to avoid lifetime issues.
  // Note: buf must remain valid until this callback executes.
  loop_->runInLoop([this, buf, len]() {
    if (connection_) {
      connection_->send(buf, len);
    }
  });
}

void TcpClient::handleConnect() {
  connectChannel_->disableAll();

  // Check if connect succeeded.
  int sockErr = 0;
  socklen_t len = sizeof(sockErr);
  if (::getsockopt(sockFd_, SOL_SOCKET, SO_ERROR, &sockErr, &len) < 0) {
    LOG_ERROR << "TcpClient::handleConnect() getsockopt() failed: "
              << strerror(errno);
    handleConnectError();
    return;
  }

  if (sockErr != 0) {
    LOG_ERROR << "TcpClient::handleConnect() connection to "
              << host_ << ":" << port_ << " failed: " << strerror(sockErr);
    handleConnectError();
    return;
  }

  // Connection established.
  char peerIp[INET_ADDRSTRLEN];
  struct sockaddr_in peerAddr;
  socklen_t peerAddrLen = sizeof(peerAddr);
  if (::getpeername(sockFd_,
                    reinterpret_cast<struct sockaddr*>(&peerAddr),
                    &peerAddrLen) == 0) {
    inet_ntop(AF_INET, &peerAddr.sin_addr, peerIp, sizeof(peerIp));

    std::string connName = host_ + ":" + std::to_string(port_);
    connection_ = std::make_unique<TcpConnection>(loop_,
                                                   sockFd_,
                                                   connName,
                                                   peerIp,
                                                   port_);

    sockFd_ = -1;  // Ownership transferred to TcpConnection.

    // Set per-connection callbacks.
    connection_->setReadCallback(
        [this](const char* buf, size_t len) {
          if (messageCallback_) {
            messageCallback_(this, connection_.get(), buf, len);
          }
        });
    connection_->setCloseCallback(
        [this](TcpConnection*) {
          TcpConnection* conn = connection_.get();
          if (connectionClosedCallback_ && conn) {
            connectionClosedCallback_(conn);
          }
          connection_.reset();
          delete connectChannel_;
          connectChannel_ = nullptr;
        });
    connection_->setErrorCallback(
        [this]() {
          if (errorCallback_ && connection_) {
            errorCallback_(connection_.get());
          }
        });

    if (connectedCallback_) {
      connectedCallback_(this, connection_.get());
    }

    LOG_INFO << "TcpClient [" << name_ << "] connected to "
             << host_ << ":" << port_;
  } else {
    LOG_ERROR << "TcpClient::handleConnect() getpeername() failed: "
              << strerror(errno);
    handleConnectError();
  }
}

void TcpClient::handleConnectError() {
  LOG_ERROR << "TcpClient::handleConnectError() connection to "
            << host_ << ":" << port_ << " failed";
  if (connectChannel_) {
    connectChannel_->disableAll();
    delete connectChannel_;
    connectChannel_ = nullptr;
  }
  if (sockFd_ >= 0) {
    ::close(sockFd_);
    sockFd_ = -1;
  }
}

}  // namespace net
}  // namespace tcpnet
