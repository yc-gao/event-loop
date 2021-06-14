#pragma once

#include <folly/concurrency/UnboundedQueue.h>

#include <boost/thread/thread.hpp>
#include <functional>

#include "Service.h"

class ServiceContext;

class ExecutorService : public ServiceAdapter<ExecutorService> {
 public:
  typedef std::function<void()> functor_type;
  typedef folly::UMPMCQueue<functor_type, false> queue_type;

  ExecutorService(ServiceContext& context);
  virtual ~ExecutorService();

  // Run Immediately
  void Dispatch(functor_type&& functor);

  // Queue for running
  void Post(functor_type&& functor);

  void Run();

  void ThreadFunc();

  void Join();

 private:
  ServiceContext& context_;
  queue_type functor_queue_;

  boost::thread_group thread_group_;
};
