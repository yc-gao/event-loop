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
  OnClosing([this] { Close(); });
  OnClosed([this] {
    reactor_->RemoveChannel(channel_);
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

DeadlineTimerService::~DeadlineTimerService() {
  delete channel_;
  close(timerfd_);
}

void DeadlineTimerService::ScheduleAfter(const duration_type& duration,
                                         functor_type&& functor) {
  CHECK(IsWorking());
  {
    std::lock_guard<std::mutex> lock(mutex_for_deadline_timers_);
    deadline_timers_.emplace(std::chrono::steady_clock::now() + duration,
                             std::move(functor));
  }
  struct itimerspec newValue;
  struct itimerspec oldValue;
  memset(&newValue, 0, sizeof(newValue));
  memset(&oldValue, 0, sizeof(newValue));
  newValue.it_value.tv_sec = duration.count() / std::nano::den;
  newValue.it_value.tv_nsec = duration.count() % std::nano::den;
  timerfd_settime(timerfd_, 0, &newValue, &oldValue);
}

void DeadlineTimerService::OnDeadline() {
  std::lock_guard<std::mutex> lock(mutex_for_deadline_timers_);
  auto beg = deadline_timers_.begin();
  auto end = deadline_timers_.lower_bound(
      DeadlineTimer(std::chrono::steady_clock::now()));
  for (auto it = beg; it != end; ++it) {
    executor_->Dispatch([functor = it->functor] { functor(); });
  }
  deadline_timers_.erase(beg, end);
}
