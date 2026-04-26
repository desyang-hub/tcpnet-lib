// Copyright 2024 tcpnet-lib authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef TCPNET_NET_EVENTLOOP_H
#define TCPNET_NET_EVENTLOOP_H

#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <vector>
#include <pthread.h>

#include "tcpnet/base/NonCopyable.h"

namespace tcpnet {
namespace net {

class Channel;
class Poller;

/// \brief EventLoop is the core of the Reactor pattern.
///
/// Each EventLoop runs in a single thread and manages:
///   1. A Poller for I/O multiplexing
///   2. A map of active Channels indexed by fd
///   3. A pending callback queue for cross-thread invocation
///
/// The main loop() method blocks on Poller::poll() and dispatches
/// ready events through Channel::handleEvent().
///
/// Thread safety guarantees:
///   - loop() and most methods must be called from the owning thread
///   - runInLoop() can be called from any thread (wakes up the loop)
///   - quit() can be called from any thread (signals loop to exit)
class EventLoop : private base::NonCopyable {
 public:
  /// \brief Functor type for callbacks queued via runInLoop().
  using Functor = std::function<void()>;

  /// \brief Default constructor.
  EventLoop();

  /// \brief Destructor.
  ~EventLoop();

  /// \brief The main event loop.
  ///
  /// Blocks until quit() is called. Processes I/O events and pending callbacks.
  void loop();

  /// \brief Request the loop to exit.
  ///
  /// Safe to call from any thread. Sets the quit flag and wakes up the loop
  /// if it is blocked in poll().
  void quit();

  /// \brief Schedule a callback to run in the event loop thread.
  ///
  /// If called from the loop thread, the callback runs immediately.
  /// If called from another thread, it is queued and the loop is woken up.
  ///
  /// \param cb  The callback to run.
  void runInLoop(Functor cb);

  /// \brief Spawn the callback in the event loop thread (always queued).
  ///
  /// Unlike runInLoop(), this always queues the callback even if called
  /// from the loop thread itself.
  void runInLoopSpawn(Functor cb);

  /// \brief Assert that the current thread is the loop thread.
  ///
  /// Used for thread-safety debugging. Prints an error message if the
  /// assertion fails.
  void assertInLoopThread();

  /// \brief Return true if the current thread is the loop thread.
  bool isInLoopThread() const;

  /// \brief Return true if the loop is currently running.
  bool isRunning() const { return running_; }

  /// \brief Return the current thread ID of the loop.
  pid_t threadId() const { return threadId_; }

  /// \brief Return the Poller managed by this loop.
  Poller* poller() { return poller_.get(); }

  /// \brief Create or get the EventLoop for the current thread.
  ///
  /// Uses thread_local to ensure each thread has at most one EventLoop.
  static EventLoop* getEventLoopOfThread();

  /// \brief Wake up the event loop from another thread.
  void wakeup();


 private:
  /// \brief Create a pipe pair for cross-thread wakeup.
  void createWakeupChannel();

  /// \brief Handle wakeup read event.
  void handleWakeup();

  /// \brief Process pending callbacks in the queue.
  void doPendingFunctors();

  std::unique_ptr<Poller> poller_;
  std::map<int, Channel*> channels_;

  bool running_;          ///< Whether the loop is running
  bool looping_;          ///< Whether we are inside loop()
  bool quit_;             ///< Signal to exit the loop
  bool eventHandling_;    ///< True while handling events (no reentrancy)

  pid_t threadId_;        ///< Thread ID of the loop
  pthread_t pthreadId_;   ///< Pthread ID for comparison

  std::vector<Functor> pendingFunctors_;  ///< Callbacks queued via runInLoop()
  mutable pthread_mutex_t mutex_;         ///< Protects pendingFunctors_

  Channel* wakeupChannel_;      ///< Channel for cross-thread wakeup
  int wakeupFd_;                ///< Read end of wakeup pipe
  int wakeupPipeWriteFd_;       ///< Write end of wakeup pipe
};

}  // namespace net
}  // namespace tcpnet

#endif  // TCPNET_NET_EVENTLOOP_H
