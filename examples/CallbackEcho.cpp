// Copyright 2024 tcpnet-lib authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// CallbackEcho - Demonstrates the full callback-based TcpServer API.
//
// Usage:
//   ./callback_echo [port]
//
// Connect with: nc localhost <port>
// Type anything and press Enter to see it echoed back.
// The server prints connection lifecycle events.

#include <cstdlib>
#include <iostream>

#include "tcpnet/net/EventLoop.h"
#include "tcpnet/net/TcpServer.h"
#include "tcpnet/net/TcpConnection.h"

/// \brief Handle incoming data.
void onMessage(tcpnet::net::TcpConnection* conn, const char* buf, size_t len) {
  std::cout << "[" << conn->name() << "] received " << len << " bytes" << std::endl;
  conn->send(buf, len);
}

/// \brief Handle new connection event.
void onNewConnection(tcpnet::net::TcpConnection* conn) {
  std::cout << "[" << conn->name() << "] NEW connection from "
            << conn->peerAddress() << ":" << conn->peerPort() << std::endl;

  // Set per-connection callbacks for this connection.
  conn->setReadCallback([conn](const char* buf, size_t len) {
    onMessage(conn, buf, len);
  });
  conn->setCloseCallback([](tcpnet::net::TcpConnection* c) {
    std::cout << "[" << c->name() << "] CLOSED" << std::endl;
  });
}

/// \brief Main entry point.
int main(int argc, char* argv[]) {
  int port = 8080;
  if (argc > 1) {
    port = std::atoi(argv[1]);
    if (port <= 0 || port > 65535) {
      std::cerr << "Invalid port: " << argv[1] << std::endl;
      return 1;
    }
  }

  tcpnet::net::EventLoop loop;
  tcpnet::net::TcpServer server(&loop, port, "CallbackEcho");
  server.setNewConnectionCallback(onNewConnection);
  server.start();
  loop.loop();
  return 0;
}
