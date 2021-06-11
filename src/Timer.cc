#include "Timer.h"

#include <functional>

#include "DeadlineTimerService.h"
#include "ServiceContext.h"

Timer::Timer(const duration_type& duration, functor_type&& functor,
             bool repeated)
    : duration_(duration), functor_(std::move(functor)), repeated_(repeated) {}

void Timer::Attach(ServiceContext& context) {
  context.OnShutdown([this] { running_ = false; });
  DeadlineTimerService* service = &context.UseService<DeadlineTimerService>();
  service->ScheduleAfter(duration_,
                         [service, timer = shared_from_this(), &context] {
                           if (timer->running_ && timer->repeated_) {
                             timer->Attach(context);
                           }
                           timer->functor_();
                           service->Release();
                         });
}
