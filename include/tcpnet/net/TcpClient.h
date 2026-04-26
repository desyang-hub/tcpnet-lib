// Copyright 2024 tcpnet-lib authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef TCPNET_NET_TCPCLIENT_H
#define TCPNET_NET_TCPCLIENT_H

#include <cstdint>
#include <functional>
#include <memory>
#include <string>

#include "tcpnet/base/NonCopyable.h"

namespace tcpnet {
namespace net {

class Channel;
class EventLoop;
class Poller;
class TcpConnection;

/// \brief TcpClient manages a single outgoing TCP connection.
///
/// Users customize client behavior by setting callbacks:
///   - connectedCallback: invoked when the connection is established
///   - messageCallback: invoked on incoming data
///   - connectionClosedCallback: invoked when the connection is closed
///   - errorCallback: invoked on socket errors
class TcpClient : private base::NonCopyable {
 public:
  /// \brief Callback type for connection established events.
  ///
  /// \param client  The TcpClient that owns this connection.
  /// \param conn    The established TcpConnection.
  using ConnectedCallback = std::function<void(TcpClient*, TcpConnection*)>;

  /// \brief Callback type for incoming message events.
  ///
  /// \param client  The TcpClient that owns this connection.
  /// \param conn    The connection that received data.
  /// \param buf     Pointer to the received data buffer.
  /// \param len     Number of bytes received.
  using MessageCallback = std::function<void(TcpClient*, TcpConnection*, const char*, size_t)>;

  /// \brief Callback type for connection closed events.
  ///
  /// \param conn  The closed TcpConnection.
  using ConnectionClosedCallback = std::function<void(TcpConnection*)>;

  /// \brief Callback type for error events.
  ///
  /// \param conn  The connection that encountered an error.
  using ErrorCallback = std::function<void(TcpConnection*)>;

  /// \brief Construct a TcpClient.
  ///
  /// \param loop   The EventLoop on which to manage the connection.
  /// \param name   A name for this client (used in log messages).
  TcpClient(EventLoop* loop, const std::string& name = "TcpClient");

  /// \brief Destructor.
  ~TcpClient();

  /// \brief Connect to the given host and port.
  ///
  /// \param host  Hostname or IP address (e.g., "127.0.0.1" or "localhost").
  /// \param port  Port number to connect to.
  void connect(const std::string& host, int port);

  /// \brief Close the connection from the client end.
  void close();

  /// \brief Send data over the connection (must be called from loop thread).
  ///
  /// \param buf  Pointer to data to send.
  /// \param len  Number of bytes to send.
  /// \return true if data was sent, false if buffer is full.
  bool send(const void* buf, size_t len);

  /// \brief Send data over the connection (thread-safe, can be called from any thread).
  ///
  /// \param buf  Pointer to data to send (must remain valid until the send completes).
  /// \param len  Number of bytes to send.
  /// \return true if data was queued for sending, false if not connected.
  void sendAsync(const void* buf, size_t len);

  /// \brief Set the callback invoked when the connection is established.
  void setConnectedCallback(ConnectedCallback cb) {
    connectedCallback_ = std::move(cb);
  }

  /// \brief Set the callback invoked on incoming messages.
  void setMessageCallback(MessageCallback cb) {
    messageCallback_ = std::move(cb);
  }

  /// \brief Set the callback invoked when the connection is closed.
  void setConnectionClosedCallback(ConnectionClosedCallback cb) {
    connectionClosedCallback_ = std::move(cb);
  }

  /// \brief Set the callback invoked on socket errors.
  void setErrorCallback(ErrorCallback cb) {
    errorCallback_ = std::move(cb);
  }

  /// \brief Return true if a connection is currently established.
  bool connected() const { return connection_ != nullptr; }

  /// \brief Return the client name.
  const std::string& name() const { return name_; }

  /// \brief Return the current connection, if any.
  TcpConnection* connection() const { return connection_.get(); }

  /// \brief Return the EventLoop.
  EventLoop* loop() const { return loop_; }

 private:
  /// \brief Handle successful non-blocking connect.
  void handleConnect();

  /// \brief Handle connection error.
  void handleConnectError();

  EventLoop* loop_;
  std::string name_;

  int sockFd_;
  Channel* connectChannel_;

  std::unique_ptr<TcpConnection> connection_;

  // Callbacks
  ConnectedCallback connectedCallback_;
  MessageCallback messageCallback_;
  ConnectionClosedCallback connectionClosedCallback_;
  ErrorCallback errorCallback_;

  std::string host_;
  int port_;
};

}  // namespace net
}  // namespace tcpnet

#endif  // TCPNET_NET_TCPCLIENT_H
