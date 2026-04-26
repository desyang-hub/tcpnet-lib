// Copyright 2024 tcpnet-lib authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef TCPNET_NET_TCPCONNECTION_H
#define TCPNET_NET_TCPCONNECTION_H

#include <cstdint>
#include <functional>
#include <memory>
#include <string>

#include <netinet/in.h>

#include "tcpnet/base/NonCopyable.h"
#include "tcpnet/net/Channel.h"

namespace tcpnet {
namespace net {

class EventLoop;

/// \brief TcpConnection represents a single connected TCP socket.
///
/// It owns a Channel for I/O event handling and provides a send() method
/// for writing data. Connection lifetime events are delivered through
/// user-provided callbacks registered on TcpServer or TcpClient.
class TcpConnection : private base::NonCopyable {
 public:
  /// \brief Construct a TcpConnection.
  ///
  /// \param loop         The EventLoop running in the connection thread.
  /// \param fd           The connected socket file descriptor.
  /// \param name         A human-readable name for this connection.
  /// \param peerAddr     The peer's IPv4 address string.
  /// \param peerPort     The peer's port number.
  TcpConnection(EventLoop* loop,
                int fd,
                const std::string& name,
                const std::string& peerAddr,
                uint16_t peerPort);

  /// \brief Destructor closes the socket and cleans up the channel.
  ~TcpConnection();

  /// \brief EventLoop thread running this connection.
  EventLoop* loop() { return loop_; }

  /// \brief Send data over the connection.
  ///
  /// Writes up to len bytes from buf. For non-blocking sockets, if the
  /// write buffer is full, returns false and data remains unsent.
  ///
  /// \param buf  Pointer to data to send.
  /// \param len  Number of bytes to send.
  /// \return true if data was written, false if buffer is full.
  bool send(const void* buf, size_t len);

  /// \brief Close the connection from the local end.
  void close();

  /// \brief Return the socket file descriptor.
  int fd() const { return fd_; }

  /// \brief Return the connection name.
  const std::string& name() const { return name_; }

  /// \brief Return the peer's IP address.
  const std::string& peerAddress() const { return peerAddr_; }

  /// \brief Return the peer's port number.
  uint16_t peerPort() const { return peerPort_; }

  /// \brief Set the read callback (invoked with incoming data buffer).
  using ReadCallback = std::function<void(const char*, size_t)>;
  void setReadCallback(ReadCallback cb) { readCallback_ = std::move(cb); }

  /// \brief Set the write callback (invoked when all queued data is sent).
  void setWriteCallback(Channel::Callback cb) {
    writeCallback_ = std::move(cb);
  }

  /// \brief Set the close callback (invoked when connection is closed).
  void setCloseCallback(std::function<void(TcpConnection*)> cb) {
    closeCallback_ = std::move(cb);
  }

  /// \brief Set the error callback (invoked on socket error).
  void setErrorCallback(Channel::Callback cb) {
    errorCallback_ = std::move(cb);
  }

  /// \brief Return true if the connection is connected (fd is valid).
  bool connected() const { return fd_ >= 0; }

  /// \brief Retrieve the raw peer sockaddr_in structure.
  ::sockaddr_in peerAddrRaw() const { return peerAddrRaw_; }

 private:
  /// \brief Handle incoming read event.
  void handleRead();

  /// \brief Handle write event (flush pending data).
  void handleWrite();

  /// \brief Handle close or error event.
  void handleClose();

  /// \brief Handle error event.
  void handleError();

  EventLoop* loop_;
  int fd_;
  std::string name_;
  std::string peerAddr_;
  uint16_t peerPort_;
  ::sockaddr_in peerAddrRaw_;

  std::unique_ptr<Channel> channel_;

  // Callbacks
  ReadCallback readCallback_;
  Channel::Callback writeCallback_;
  std::function<void(TcpConnection*)> closeCallback_;
  Channel::Callback errorCallback_;
};

}  // namespace net
}  // namespace tcpnet

#endif  // TCPNET_NET_TCPCONNECTION_H
