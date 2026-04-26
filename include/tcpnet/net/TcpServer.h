// Copyright 2024 tcpnet-lib authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef TCPNET_NET_TCPSERVER_H
#define TCPNET_NET_TCPSERVER_H

#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>

#include <netinet/in.h>

#include "tcpnet/base/NonCopyable.h"

namespace tcpnet {
namespace net {

class Channel;
class EventLoop;
class Poller;
class TcpConnection;

/// \brief TcpServer manages a listening socket and accepts incoming connections.
///
/// Users customize server behavior by setting callbacks:
///   - newConnectionCallback: invoked when a new connection arrives
///   - connectionClosedCallback: invoked when a connection is closed
///   - messageCallback: invoked on incoming data (set on each TcpConnection)
///
/// The server does NOT own the TcpConnection objects once they are passed
/// to the newConnectionCallback. Ownership transfers to the callback handler.
class TcpServer : private base::NonCopyable {
 public:
  /// \brief Callback type for new connection events.
  ///
  /// \param conn   The new TcpConnection (user must manage its lifetime).
  using NewConnectionCallback = std::function<void(TcpConnection*)>;

  /// \brief Callback type for incoming data events.
  ///
  /// \param conn   The connection that received data.
  /// \param buf    Pointer to the received data buffer.
  /// \param len    Number of bytes received.
  using MessageCallback = std::function<void(TcpConnection*, const char*, size_t)>;

  /// \brief Callback type for connection closed events.
  ///
  /// \param conn   The closed TcpConnection.
  using ConnectionClosedCallback = std::function<void(TcpConnection*)>;

  /// \brief Construct a TcpServer.
  ///
  /// \param loop   The EventLoop on which to accept connections.
  /// \param port   The port number to listen on.
  /// \param name   A name for this server (used in log messages).
  TcpServer(EventLoop* loop, int port, const std::string& name = "TcpServer");

  /// \brief Destructor stops the server and cleans up.
  ~TcpServer();

  /// \brief Set the callback invoked when a new connection arrives.
  void setNewConnectionCallback(NewConnectionCallback cb) {
    newConnectionCallback_ = std::move(cb);
  }

  /// \brief Set the callback invoked on incoming data.
  void setMessageCallback(MessageCallback cb) {
    messageCallback_ = std::move(cb);
  }

  /// \brief Set the callback invoked when a connection is closed.
  void setConnectionClosedCallback(ConnectionClosedCallback cb) {
    connectionClosedCallback_ = std::move(cb);
  }

  /// \brief Return the server name.
  const std::string& name() const { return name_; }

  /// \brief Return the port this server is listening on.
  int port() const { return port_; }

  /// \brief Return true if the server is currently listening.
  bool listening() const { return listening_; }

  /// \brief Start accepting connections.
  void start();

  /// \brief Stop accepting connections (existing connections remain active).
  void stop();

 private:
  /// \brief Create and bind the listening socket.
  void createAndBind();

  /// \brief Handle the read event on the listening socket (new connection).
  void handleAccept();

  /// \brief Create and register a new connection's Channel.
  void createConnection(int connFd, const sockaddr_in& peerAddr);

  EventLoop* loop_;
  int port_;
  std::string name_;
  bool listening_;
  int listenFd_;
  Channel* listenChannel_;

  NewConnectionCallback newConnectionCallback_;
  MessageCallback messageCallback_;
  ConnectionClosedCallback connectionClosedCallback_;

  /// Active connections keyed by fd.
  std::map<int, TcpConnection*> connections_;
};

}  // namespace net
}  // namespace tcpnet

#endif  // TCPNET_NET_TCPSERVER_H
