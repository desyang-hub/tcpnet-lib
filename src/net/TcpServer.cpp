// Copyright 2024 tcpnet-lib authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "tcpnet/net/TcpServer.h"

#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <sstream>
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

namespace {

/// \brief Helper to format a connection name from peer address and fd.
std::string makeConnectionName(const std::string& peerAddr,
                               uint16_t peerPort,
                               int fd) {
  std::string name;
  name.reserve(64);
  name += peerAddr;
  name += ":";
  name += std::to_string(peerPort);
  name += "#";
  name += std::to_string(fd);
  return name;
}

}  // namespace

TcpServer::TcpServer(EventLoop* loop,
                     int port,
                     const std::string& name)
    : loop_(loop),
      port_(port),
      name_(name),
      listening_(false),
      listenFd_(-1),
      listenChannel_(nullptr) {
  createAndBind();
}

TcpServer::~TcpServer() {
  LOG_DEBUG << "TcpServer::~TcpServer() [" << name_ << "]";

  // Close all active connections.
  for (auto& pair : connections_) {
    ::close(pair.first);
  }
  connections_.clear();

  if (listenChannel_) {
    listenChannel_->disableAll();
    delete listenChannel_;
    listenChannel_ = nullptr;
  }

  if (listenFd_ >= 0) {
    ::close(listenFd_);
    listenFd_ = -1;
  }
}

void TcpServer::createAndBind() {
  listenFd_ = ::socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
  if (listenFd_ < 0) {
    LOG_ERROR << "TcpServer::createAndBind() socket() failed for ["
              << name_ << "]: " << strerror(errno);
    return;
  }

  int opt = 1;
  ::setsockopt(listenFd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

  struct sockaddr_in addr;
  memset(&addr, 0, sizeof(addr));
  addr.sin_family = AF_INET;
  addr.sin_port = htons(port_);
  addr.sin_addr.s_addr = INADDR_ANY;

  if (::bind(listenFd_, reinterpret_cast<struct sockaddr*>(&addr),
             sizeof(addr)) < 0) {
    LOG_ERROR << "TcpServer::createAndBind() bind() failed for ["
              << name_ << "] port " << port_ << ": " << strerror(errno);
    return;
  }

  if (::listen(listenFd_, 1024) < 0) {
    LOG_ERROR << "TcpServer::createAndBind() listen() failed for ["
              << name_ << "]: " << strerror(errno);
    return;
  }

  listenChannel_ = new Channel(loop_->poller(), listenFd_);
  listenChannel_->setReadCallback(
      std::bind(&TcpServer::handleAccept, this));
  listenChannel_->enableRead();

  LOG_INFO << "TcpServer [" << name_ << "] listening on port " << port_
           << " (fd=" << listenFd_ << ")";
}

void TcpServer::start() {
  loop_->assertInLoopThread();
  if (!listening_) {
    listening_ = true;
    LOG_INFO << "TcpServer [" << name_ << "] started on port " << port_;
  }
}

void TcpServer::stop() {
  loop_->assertInLoopThread();
  if (listening_) {
    listening_ = false;
    listenChannel_->disableAll();
    LOG_INFO << "TcpServer [" << name_ << "] stopped";
  }
}

void TcpServer::handleAccept() {
  struct sockaddr_in peerAddr;
  socklen_t addrlen = sizeof(peerAddr);
  int connFd = ::accept4(listenFd_,
                         reinterpret_cast<struct sockaddr*>(&peerAddr),
                         &addrlen,
                         SOCK_NONBLOCK | SOCK_CLOEXEC);
  if (connFd < 0) {
    if (errno != EAGAIN && errno != EWOULDBLOCK) {
      LOG_ERROR << "TcpServer::handleAccept() accept() failed: "
                << strerror(errno);
    }
    return;
  }

  char peerIp[INET_ADDRSTRLEN];
  inet_ntop(AF_INET, &peerAddr.sin_addr, peerIp, sizeof(peerIp));
  LOG_INFO << "TcpServer [" << name_ << "] new connection from "
           << peerIp << ":" << ntohs(peerAddr.sin_port)
           << " (fd=" << connFd << ")";

  createConnection(connFd, peerAddr);
}

void TcpServer::createConnection(int connFd, const struct sockaddr_in& peerAddr) {
  char peerIp[INET_ADDRSTRLEN];
  inet_ntop(AF_INET, &peerAddr.sin_addr, peerIp, sizeof(peerIp));

  std::string connName = makeConnectionName(peerIp,
                                             ntohs(peerAddr.sin_port),
                                             connFd);

  // Create TcpConnection with shared data for callback use.
  auto conn = std::make_unique<TcpConnection>(loop_,
                                               connFd,
                                               connName,
                                               peerIp,
                                               ntohs(peerAddr.sin_port));

  // Store in the connections map so user can access later.
  connections_[connFd] = conn.get();

  // Copy the pointer into a local variable for lambda capture.
  TcpConnection* connPtr = conn.get();

  // Set per-connection callbacks.
  conn->setReadCallback(
      [this, connPtr](const char* buf, size_t len) {
        if (messageCallback_) {
          messageCallback_(connPtr, buf, len);
        }
      });
  conn->setCloseCallback(
      [this, connPtr, connFd](TcpConnection*) {
        if (connectionClosedCallback_) {
          connectionClosedCallback_(connPtr);
        }
        // Clean up map entry (conn may have been deleted by user).
        connections_.erase(connFd);
      });

  // Transfer ownership to the user via newConnectionCallback.
  if (newConnectionCallback_) {
    newConnectionCallback_(conn.get());
  }
  conn.release();
}

}  // namespace net
}  // namespace tcpnet
