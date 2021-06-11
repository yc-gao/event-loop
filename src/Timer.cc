#include "Timer.h"

#include <functional>

#include "DeadlineTimerService.h"
#include "ServiceContext.h"

Timer::Timer(const duration_type& duration, functor_type&& functor,
             bool repeated)
    : duration_(duration), functor_(std::move(functor)), repeated_(repeated) {}

void Timer::Attach(ServiceContext& context) {
  DeadlineTimerService* service = &context.UseService<DeadlineTimerService>();
  service->ScheduleAfter(
      duration_, [timer = shared_from_this()] { timer->functor_(); },
      repeated_);
  service->Release();
}
