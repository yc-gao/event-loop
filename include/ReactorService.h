#pragma once

#include <folly/concurrency/UnboundedQueue.h>

#include <atomic>
#include <functional>

#include "Service.h"
#include "logging.h"

class ServiceContext;
class ExecutorService;

class ReactorChannel {
 public:
  typedef std::function<void()> callback_type;
  enum { kRead = 1, kWrite = 2, kClose = 4, kError = 8 };

  ReactorChannel(int fd) : fd_(fd) {}

  int Fd() const { return fd_; }

  void SetReadCallback(callback_type&& cb) {
    events_ |= kRead;
    read_cb_ = std::move(cb);
  }

  void SetWriteCallback(callback_type&& cb) {
    events_ |= kWrite;
    write_cb_ = std::move(cb);
  }

  void SetCloseCallback(callback_type&& cb) { close_cb_ = std::move(cb); }

  void SetErrorCallback(callback_type&& cb) { error_cb_ = std::move(cb); }

  int Events() { return events_; }
  void Events(int events) { events_ = events; }

  int Revents() { return revents_; }
  void Revents(int events) { revents_ = events; }

  void HandleEvent() {
    if (revents_ | kRead) {
      revents_ ^= kRead;
      read_cb_();
    } else if (revents_ | kWrite) {
      revents_ ^= kWrite;
      write_cb_();
    } else if (revents_ | kClose) {
      revents_ ^= kClose;
      close_cb_();
    } else {
      revents_ ^= kError;
      error_cb_();
    }
  }

 private:
  int fd_;
  int events_;
  int revents_;

  callback_type read_cb_;
  callback_type write_cb_;
  callback_type close_cb_;
  callback_type error_cb_;
};

class ReactorService : public ServiceAdapter<ReactorService> {
 public:
  typedef std::function<void()> functor_type;

  ReactorService(ServiceContext& context);
  virtual ~ReactorService();

  void AddChannel(ReactorChannel* channel);

  void RemoveChannel(ReactorChannel* channel);

  void RunInLoop(functor_type&& functor);

  void Run();

 private:
  ServiceContext& context_;
  ExecutorService& executor_service_;
  int epollfd_;
  std::atomic<int> channel_count_{0};
  folly::UMPSCQueue<functor_type, false> functor_queue_;

  static const int kMaxEvents = 200;
  static const int kEpollTimeout = 100;
};
