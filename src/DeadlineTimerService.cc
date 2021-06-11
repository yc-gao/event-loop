#include "DeadlineTimerService.h"

#include <errno.h>
#include <string.h>
#include <sys/timerfd.h>
#include <unistd.h>

#include "ExecutorService.h"
#include "ReactorService.h"
#include "ServiceContext.h"
#include "logging.h"

DeadlineTimerService::DeadlineTimerService(ServiceContext* context)
    : context_(context),
      timerfd_(timerfd_create(CLOCK_MONOTONIC, TFD_NONBLOCK | TFD_CLOEXEC)),
      channel_(new ReactorChannel(timerfd_)),
      reactor_(&context_->UseService<ReactorService>()),
      executor_(&context_->UseService<ExecutorService>()) {
  OnClosing([this] {
    reactor_->RemoveChannel(channel_);
    close(timerfd_);
    Close();
  });
  OnClosed([this] {
    reactor_->Release();
    executor_->Release();
  });

  channel_->SetReadCallback([this] {
    char buf[8];
    read(timerfd_, buf, sizeof(buf));
    this->OnDeadline();
  });
  reactor_->AddChannel(channel_);
}

DeadlineTimerService::~DeadlineTimerService() { delete channel_; }

void DeadlineTimerService::ScheduleAfter(const duration_type& duration,
                                         functor_type&& functor,
                                         bool repeated) {
  CHECK(IsWorking());
  {
    std::lock_guard<std::mutex> lock(mutex_for_deadline_timers_);
    deadline_timers_.emplace(duration, std::move(functor), repeated);
  }
  struct itimerspec newValue;
  struct itimerspec oldValue;
  memset(&newValue, 0, sizeof(newValue));
  memset(&oldValue, 0, sizeof(newValue));
  newValue.it_value.tv_sec = duration.count() / std::nano::den;
  newValue.it_value.tv_nsec = duration.count() % std::nano::den;
  if (repeated) {
    newValue.it_interval.tv_sec = duration.count() / std::nano::den;
    newValue.it_interval.tv_nsec = duration.count() % std::nano::den;
  }
  timerfd_settime(timerfd_, 0, &newValue, &oldValue);
}

void DeadlineTimerService::OnDeadline() {
  std::lock_guard<std::mutex> lock(mutex_for_deadline_timers_);
  std::set<DeadlineTimer> timers;
  auto beg = deadline_timers_.begin();
  auto end = deadline_timers_.lower_bound(
      DeadlineTimer(std::chrono::steady_clock::now()));
  for (auto it = beg; it != end; ++it) {
    executor_->Dispatch([functor = it->functor] { functor(); });
    timers.emplace(*it);
  }
  deadline_timers_.erase(beg, end);
  for (auto&& timer : timers) {
    if (timer.repeated) {
      deadline_timers_.insert(std::move(timer));
    }
  }
}
