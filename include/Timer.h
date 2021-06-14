#pragma once

#include <atomic>
#include <chrono>
#include <functional>
#include <memory>

class ServiceContext;

class Timer : public std::enable_shared_from_this<Timer> {
 public:
  typedef std::chrono::nanoseconds duration_type;
  typedef std::function<void()> functor_type;

  Timer(const duration_type& duration, functor_type&& functor,
        bool repeated = false);

  void Attach(ServiceContext& context);

 private:
  duration_type duration_;
  functor_type functor_;
  bool repeated_;
};
