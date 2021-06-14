#pragma once

#include <chrono>
#include <functional>

#include "Service.h"

class ServiceContext;
class ReactorService;
class ExecutorService;

class DeadlineTimerService : public ServiceAdapter<DeadlineTimerService> {
 public:
  typedef std::chrono::nanoseconds duration_type;
  typedef std::chrono::time_point<std::chrono::steady_clock> time_type;
  typedef std::function<void()> functor_type;

  DeadlineTimerService(ServiceContext& context);
  virtual ~DeadlineTimerService();

  void* ScheduleAfter(const duration_type& duration, functor_type&& functor,
                      bool repeated = false);

  void* ScheduleAt(const time_type& deadline, functor_type&& functor) {
    return ScheduleAfter(deadline - std::chrono::steady_clock::now(),
                         std::move(functor));
  }

  void Remove(void* timer);

 private:
  ServiceContext& context_;
  ReactorService& reactor_;
  ExecutorService& executor_;
};
