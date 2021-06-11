#pragma once

#include <chrono>
#include <functional>
#include <mutex>
#include <set>

#include "Service.h"

class ServiceContext;
class ReactorService;
class ExecutorService;
class ReactorChannel;

class DeadlineTimerService : public ServiceAdapter<DeadlineTimerService> {
 public:
  typedef std::chrono::nanoseconds duration_type;
  typedef std::chrono::time_point<std::chrono::steady_clock> time_type;
  typedef std::function<void()> functor_type;

  struct DeadlineTimer {
   public:
    DeadlineTimer(
        const time_type& deadline, functor_type&& functor = [] {})
        : deadline(deadline), functor(std::move(functor)) {}

    bool operator<(const DeadlineTimer& other) const {
      return deadline < other.deadline;
    }

    time_type deadline;
    functor_type functor;
  };

  DeadlineTimerService(ServiceContext* context);
  virtual ~DeadlineTimerService();

  void ScheduleAfter(const duration_type& duration, functor_type&& functor);

  void ScheduleAt(const time_type& deadline, functor_type&& functor) {
    ScheduleAfter(deadline - std::chrono::steady_clock::now(),
                  std::move(functor));
  }

  void OnDeadline();

 private:
  ServiceContext* context_;
  ReactorService* reactor_;
  ExecutorService* executor_;
  int timerfd_;
  ReactorChannel* channel_;

  std::set<DeadlineTimer> deadline_timers_;
  std::mutex mutex_for_deadline_timers_;
};
