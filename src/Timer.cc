#include "Timer.h"

#include <functional>

#include "DeadlineTimerService.h"
#include "ServiceContext.h"

Timer::Timer(const duration_type& duration, functor_type&& functor,
             bool repeated)
    : duration_(duration), functor_(std::move(functor)), repeated_(repeated) {}

void Timer::Attach(ServiceContext& context) {
  DeadlineTimerService& service = context.UseService<DeadlineTimerService>();
  void* handler = service.ScheduleAfter(
      duration_, [functor = functor_] { functor(); }, repeated_);
  service.OnShutdown(
      [service = &service, handler] { service->Remove(handler); });
  service.Release();
}
