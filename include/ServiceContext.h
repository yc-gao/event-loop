#pragma once

#include <boost/signals2/signal.hpp>
#include <functional>

#include "ServiceRegistry.h"

struct ServiceContext {
  typedef std::function<void()> functor_type;

  ServiceContext(int concurrency_hint = 0);
  virtual ~ServiceContext();

  template <typename Service>
  Service& UseService(int id = 0) {
    return service_registry->template UseService<Service>(*this, id);
  }

  void OnShutdown(functor_type&& functor);
  void Shutdown();

  void Run();

  ServiceRegistry* service_registry;
  int concurrency_hint;

 private:
  boost::signals2::signal<void()> on_shutdown_;
};
