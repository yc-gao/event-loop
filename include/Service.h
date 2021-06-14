#pragma once

#include <atomic>
#include <boost/signals2/signal.hpp>
#include <chrono>
#include <functional>
#include <string>
#include <thread>

#include "logging.h"

// +----------+   Shutdown()     +----------+
// | kRunning +----------------->| kWaiting |
// +----------+                  +----+-----+
//                                    |
//                                    |
//                                    |
//                                    | ref count == 0
//                                    |
//                                    |
//                                    |
//                                    v
// +---------+                   +----------+
// | kClosed |<------------------+ kClosing |
// +---------+     Close()       +----------+

class Service {
 public:
  typedef std::function<void()> functor_type;
  enum State { kRunning, kWaiting, kClosing, kClosed };

  Service(const std::string& name) : name_(name) {}

  virtual ~Service() {
    CHECK(state_ == State::kClosed)
        << "Error: service  " << name_ << " not closed";
  }

  virtual Service* Acquire() {
    count_++;
    if (state_ == State::kRunning) {
      return this;
    }
    count_--;
    return nullptr;
  }

  virtual void Release() {
    count_--;
    if (state_ == State::kWaiting) {
      if (count_ == 0) {
        State tmp{State::kWaiting};
        if (state_.compare_exchange_strong(tmp, State::kClosing)) {
          on_closing_();
        }
      }
    }
  }

  virtual void Shutdown() {
    State tmp{State::kRunning};
    if (state_.compare_exchange_strong(tmp, State::kWaiting)) {
      on_shutdown_();
      if (count_ == 0) {
        tmp = State::kWaiting;
        if (state_.compare_exchange_strong(tmp, State::kClosing)) {
          on_closing_();
        }
      }
    }
  }

  // TODO
  virtual void Join() {
    while (state_ != State::kClosed) {
      std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
  }

  virtual bool IsWorking() { return state_ < State::kClosing; }

  virtual void Close() {
    State tmp{State::kClosing};
    if (state_.compare_exchange_strong(tmp, State::kClosed)) {
      on_closed_();
    }
    CHECK(state_ == State::kClosed);
  }

  void OnShutdown(functor_type&& functor) {
    on_shutdown_.connect(std::move(functor));
  }

  void OnClosing(functor_type&& functor) {
    on_closing_.connect(std::move(functor));
  }
  void OnClosed(functor_type&& functor) {
    on_closed_.connect(std::move(functor));
  }

 private:
  std::atomic<State> state_{State::kRunning};
  std::atomic<int> count_{0};

  boost::signals2::signal<void()> on_shutdown_;
  boost::signals2::signal<void()> on_closing_;
  boost::signals2::signal<void()> on_closed_;

  std::string name_;
};

class ServiceContext;

template <typename Impl>
class ServiceAdapter : public Service {
 public:
  class Builder {
   public:
    Builder(ServiceContext& context) : context_(context) {}
    Impl* Build() const { return new Impl(context_); }

   private:
    ServiceContext& context_;
  };

  ServiceAdapter() : ServiceAdapter(typeid(Impl).name()) {}

  ServiceAdapter(const std::string& name) : Service(name) {}
};
