// Copyright 2024 tcpnet-lib authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// SimpleEcho - A minimal Echo server using the callback-based TcpServer API.
//
// Usage:
//   ./simple_echo [port]
//
// Connect with: nc localhost <port>
// Type anything and press Enter to see it echoed back.

#include <cstdlib>
#include <iostream>

#include "tcpnet/net/EventLoop.h"
#include "tcpnet/net/TcpServer.h"
#include "tcpnet/net/TcpConnection.h"

/// \brief Handle incoming data on a connection by echoing it back.
void onMessage(tcpnet::net::TcpConnection* conn, const char* buf, size_t len) {
  conn->send(buf, len);
}

/// \brief Handle new connection.
void onNewConnection(tcpnet::net::TcpConnection* conn) {
  // Set per-connection callbacks.
  conn->setReadCallback([conn](const char* buf, size_t len) {
    onMessage(conn, buf, len);
  });
  conn->setCloseCallback([](tcpnet::net::TcpConnection* c) {
    std::cout << "Connection [" << c->name() << "] closed" << std::endl;
  });
}

/// \brief Main entry point.
int main(int argc, char* argv[]) {
  int port = 9981;
  if (argc > 1) {
    port = std::atoi(argv[1]);
    if (port <= 0 || port > 65535) {
      std::cerr << "Invalid port: " << argv[1] << std::endl;
      return 1;
    }
  }

  std::cout << "Starting Echo server on port " << port << std::endl;

  tcpnet::net::EventLoop loop;
  tcpnet::net::TcpServer server(&loop, port, "SimpleEcho");
  server.setNewConnectionCallback(onNewConnection);
  server.start();
  loop.loop();

  std::cout << "Echo server stopped" << std::endl;
  return 0;
}
