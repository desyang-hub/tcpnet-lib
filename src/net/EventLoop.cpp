// Copyright 2024 tcpnet-lib authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "tcpnet/net/EventLoop.h"

#include "tcpnet/net/Channel.h"
#include "tcpnet/net/Poller.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include <cassert>
#include <csignal>
#include <iostream>

namespace tcpnet {
namespace net {

namespace {

/// \brief thread_local pointer to the EventLoop of the current thread.
///
/// This ensures each thread has at most one EventLoop, and allows
/// assertInLoopThread() to verify the caller is the loop thread.
thread_local EventLoop* t_eventLoopOfThread = nullptr;

}  // anonymous namespace

EventLoop::EventLoop()
    : poller_(std::make_unique<Poller>()),
      running_(false),
      looping_(false),
      quit_(false),
      eventHandling_(false),
      threadId_(static_cast<pid_t>(::getpid())),
      pthreadId_(pthread_self()),
      wakeupChannel_(nullptr),
      wakeupFd_(-1),
      wakeupPipeWriteFd_(-1) {
  // Use SIGCHLD to prevent zombie processes - see man 7 signal
  signal(SIGCHLD, SIG_IGN);

  if (t_eventLoopOfThread) {
    std::cerr << "EventLoop::EventLoop() - another EventLoop exists in this thread"
              << std::endl;
  } else {
    t_eventLoopOfThread = this;
  }

  pthread_mutex_init(&mutex_, nullptr);

  createWakeupChannel();
}

EventLoop::~EventLoop() {
  t_eventLoopOfThread = nullptr;

  // Note: channels_ are cleaned up by their destructors.
  channels_.clear();

  pthread_mutex_destroy(&mutex_);

  if (wakeupFd_ >= 0) {
    ::close(wakeupFd_);
  }
  if (wakeupPipeWriteFd_ >= 0) {
    ::close(wakeupPipeWriteFd_);
  }
}

void EventLoop::loop() {
  assert(!looping_);
  assertInLoopThread();
  looping_ = true;
  quit_ = false;

  std::vector<Channel*> activeChannels;

  while (!quit_) {
    activeChannels.clear();

    // poll() blocks until there are I/O events or timeout
    int numEvents = poller_->poll(-1, &activeChannels);

    if (numEvents > 0) {
      eventHandling_ = true;
      for (auto& channel : activeChannels) {
        channel->handleEvent();
      }
      eventHandling_ = false;
    }

    // Process any pending callbacks from other threads
    doPendingFunctors();
  }

  looping_ = false;
}

void EventLoop::quit() {
  quit_ = true;

  // Wake up the loop if it's blocked in poll()
  if (!looping_) {
    wakeup();
  }
}

void EventLoop::runInLoop(Functor cb) {
  if (isInLoopThread()) {
    cb();
  } else {
    {
      pthread_mutex_lock(&mutex_);
      pendingFunctors_.push_back(std::move(cb));
      pthread_mutex_unlock(&mutex_);
    }
    wakeup();
  }
}

void EventLoop::runInLoopSpawn(Functor cb) {
  {
    pthread_mutex_lock(&mutex_);
    pendingFunctors_.push_back(std::move(cb));
    pthread_mutex_unlock(&mutex_);
  }
  wakeup();
}

void EventLoop::assertInLoopThread() {
  if (!isInLoopThread()) {
    std::cerr << "EventLoop::assertInLoopThread() - thread mismatch!"
              << " Expected thread " << pthreadId_
              << ", got thread " << pthread_self() << std::endl;
  }
}

bool EventLoop::isInLoopThread() const {
  return pthreadId_ == pthread_self();
}

EventLoop* EventLoop::getEventLoopOfThread() {
  return t_eventLoopOfThread;
}

void EventLoop::createWakeupChannel() {
  int pipefd[2];
  if (::pipe(pipefd)) {
    std::cerr << "EventLoop::createWakeupChannel() pipe failed: "
              << strerror(errno) << std::endl;
    return;
  }

  // Set non-blocking and CLOEXEC
  ::fcntl(pipefd[0], F_SETFL, O_NONBLOCK);
  ::fcntl(pipefd[1], F_SETFL, O_NONBLOCK);
  ::fcntl(pipefd[0], F_SETFD, FD_CLOEXEC);
  ::fcntl(pipefd[1], F_SETFD, FD_CLOEXEC);

  wakeupFd_ = pipefd[0];            // read end
  wakeupPipeWriteFd_ = pipefd[1];   // write end
  wakeupChannel_ = new Channel(poller_.get(), wakeupFd_);
  wakeupChannel_->setReadCallback(
      std::bind(&EventLoop::handleWakeup, this));
  wakeupChannel_->enableRead();
}

void EventLoop::wakeup() {
  uint64_t one = 1;
  ssize_t n = ::write(wakeupPipeWriteFd_, &one, sizeof(one));
  if (n != sizeof(one)) {
    std::cerr << "EventLoop::wakeup() write error: "
              << strerror(errno) << std::endl;
  }
}

void EventLoop::handleWakeup() {
  uint64_t one = 1;
  ::read(wakeupFd_, &one, sizeof(one));
}

void EventLoop::doPendingFunctors() {
  std::vector<Functor> functors;
  {
    pthread_mutex_lock(&mutex_);
    functors.swap(pendingFunctors_);
    pthread_mutex_unlock(&mutex_);
  }

  for (const auto& functor : functors) {
    functor();
  }
}

}  // namespace net
}  // namespace tcpnet
