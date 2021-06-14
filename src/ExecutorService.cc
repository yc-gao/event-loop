#include "ExecutorService.h"

#include <algorithm>
#include <functional>

#include "ServiceContext.h"
#include "logging.h"

ExecutorService::ExecutorService(ServiceContext& context) : context_(context) {}

ExecutorService::~ExecutorService() {}

void ExecutorService::Dispatch(functor_type&& functor) {
  CHECK(IsWorking()) << "Error: dispatch functor to closed ExecutorService";
  Post(std::move(functor));
}

void ExecutorService::Post(functor_type&& functor) {
  CHECK(IsWorking()) << "Error: post functor to closed ExecutorService";
  functor_queue_.enqueue(std::move(functor));
}

void ExecutorService::Run() {
  int num_thread = std::max(context_.concurrency_hint, 2);
  for (int i = 0; i < num_thread; ++i) {
    thread_group_.create_thread(std::bind(&ExecutorService::ThreadFunc, this));
  }
  ThreadFunc();
}

// TODO
void ExecutorService::ThreadFunc() {
  while (1) {
    auto functor = functor_queue_.try_dequeue();
    if (functor.hasValue()) {
      functor.value()();
    }
    if (!IsWorking() && functor_queue_.empty()) {
      Close();
      break;
    }
  }
}

void ExecutorService::Join() {
  thread_group_.join_all();
  ServiceAdapter<ExecutorService>::Join();
}
