// Copyright 2024 tcpnet-lib authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// EchoClient - A TcpClient that connects to an echo server.
//
// Usage:
//   ./echo_client [host] [port]
//
// Default: connects to 127.0.0.1:9982
// Sends data from stdin and echoes server responses.

#include <cstdlib>
#include <cstring>
#include <iostream>
#include <thread>
#include <chrono>

#include "tcpnet/net/EventLoop.h"
#include "tcpnet/net/TcpClient.h"
#include "tcpnet/net/TcpConnection.h"

/// \brief Send data from stdin to the server.
void sendFromStdin(tcpnet::net::TcpClient* client) {
  char buf[4096];
  while (true) {
    if (!fgets(buf, sizeof(buf), stdin)) {
      break;
    }
    size_t len = strlen(buf);
    client->sendAsync(buf, len);
  }
}

static void onConnected(tcpnet::net::TcpClient* client,
                        tcpnet::net::TcpConnection* conn) {
  std::cout << "Client connected to " << conn->peerAddress()
            << ":" << conn->peerPort() << std::endl;

  // Start sending from stdin in a background thread.
  std::thread sender(sendFromStdin, client);
  sender.detach();
}

static void onMessage(tcpnet::net::TcpClient* client,
                      tcpnet::net::TcpConnection* conn,
                      const char* buf, size_t len) {
  // Echo server response back to stdout.
  std::cout.write(buf, static_cast<std::streamsize>(len));
  (void)client;
  (void)conn;
  std::cout.flush();
}

static void onConnectionClosed(tcpnet::net::TcpConnection* conn) {
  std::cout << "Client: connection closed" << std::endl;
  (void)conn;
}

int main(int argc, char* argv[]) {
  std::string host = "127.0.0.1";
  int port = 9982;
  if (argc > 1) {
    host = argv[1];
  }
  if (argc > 2) {
    port = std::atoi(argv[2]);
  }

  tcpnet::net::EventLoop loop;
  tcpnet::net::TcpClient client(&loop, "EchoClient");
  client.setConnectedCallback(onConnected);
  client.setMessageCallback(onMessage);
  client.setConnectionClosedCallback(onConnectionClosed);
  client.connect(host, port);
  loop.loop();
  return 0;
}
