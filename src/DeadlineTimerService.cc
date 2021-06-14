#include "DeadlineTimerService.h"

#include <errno.h>
#include <string.h>
#include <sys/timerfd.h>
#include <unistd.h>

#include "ExecutorService.h"
#include "ReactorService.h"
#include "ServiceContext.h"
#include "logging.h"

DeadlineTimerService::DeadlineTimerService(ServiceContext& context)
    : context_(context),
      reactor_(context_.UseService<ReactorService>()),
      executor_(context_.UseService<ExecutorService>()) {
  OnClosing([this] { Close(); });
  OnClosed([this] {
    reactor_.Release();
    executor_.Release();
  });
}

DeadlineTimerService::~DeadlineTimerService() {}

void* DeadlineTimerService::ScheduleAfter(const duration_type& duration,
                                          functor_type&& functor,
                                          bool repeated) {
  CHECK(IsWorking());

  int timerfd = timerfd_create(CLOCK_MONOTONIC, TFD_NONBLOCK | TFD_CLOEXEC);
  CHECK_NE(timerfd, -1) << strerror(errno);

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
  timerfd_settime(timerfd, 0, &newValue, &oldValue);

  ReactorChannel* channel = new ReactorChannel(timerfd);

  channel->SetReadCallback([functor = std::move(functor), timerfd, this] {
    char buf[8];
    read(timerfd, buf, sizeof(buf));
    executor_.Dispatch([=] { functor(); });
  });

  reactor_.AddChannel(channel);

  return channel;
}

void DeadlineTimerService::Remove(void* timer) {
  CHECK_NOTNULL(timer);
  ReactorChannel* channel = static_cast<ReactorChannel*>(timer);
  reactor_.RemoveChannel(channel);
  close(channel->Fd());
  delete channel;
}
