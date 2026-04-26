// Copyright 2024 tcpnet-lib authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// EchoServer - A TcpServer that echoes data back to connected clients.
//
// Usage:
//   ./echo_server [port]
//
// Connect with: ./echo_client <port>  or  nc localhost <port>

#include <cstdlib>
#include <iostream>

#include "tcpnet/net/EventLoop.h"
#include "tcpnet/net/TcpServer.h"
#include "tcpnet/net/TcpConnection.h"

static void onMessage(tcpnet::net::TcpConnection* conn, const char* buf, size_t len) {
  conn->send(buf, len);
}

static void onNewConnection(tcpnet::net::TcpConnection* conn) {
  conn->setReadCallback([conn](const char* buf, size_t len) {
    onMessage(conn, buf, len);
  });
  conn->setCloseCallback([](tcpnet::net::TcpConnection* c) {
    std::cout << "Server: connection [" << c->name() << "] closed" << std::endl;
  });
}

int main(int argc, char* argv[]) {
  int port = 9982;
  if (argc > 1) {
    port = std::atoi(argv[1]);
  }

  tcpnet::net::EventLoop loop;
  tcpnet::net::TcpServer server(&loop, port, "EchoServer");
  server.setNewConnectionCallback(onNewConnection);
  server.start();
  loop.loop();
  return 0;
}
