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
        const time_type& deadline, functor_type&& functor = [] {},
        bool repeated = false)
        : duration(deadline - std::chrono::steady_clock::now()),
          deadline(deadline),
          functor(std::move(functor)),
          repeated(repeated) {}

    DeadlineTimer(
        const duration_type& duration, functor_type&& functor = [] {},
        bool repeated = false)
        : duration(duration),
          deadline(std::chrono::steady_clock::now() + duration),
          functor(std::move(functor)),
          repeated(repeated) {}

    DeadlineTimer(const DeadlineTimer& other) { *this = other; }
    DeadlineTimer& operator=(const DeadlineTimer& other) {
      duration = other.duration;
      deadline = other.deadline;
      functor = other.functor;
      repeated = other.repeated;
      return *this;
    }

    DeadlineTimer(DeadlineTimer&& other) { *this = std::move(other); }
    DeadlineTimer& operator=(DeadlineTimer&& other) {
      duration = std::move(other.duration);
      deadline = std::move(other.deadline);
      functor = std::move(other.functor);
      repeated = std::move(other.repeated);
      return *this;
    }

    bool operator<(const DeadlineTimer& other) const {
      return deadline < other.deadline;
    }

    duration_type duration;
    time_type deadline;
    functor_type functor;
    bool repeated;
  };

  DeadlineTimerService(ServiceContext* context);
  virtual ~DeadlineTimerService();

  void ScheduleAfter(const duration_type& duration, functor_type&& functor,
                     bool repeated = false);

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
