#include "ServiceContext.h"

#include "ExecutorService.h"
#include "ServiceRegistry.h"

ServiceContext::ServiceContext(int concurrency_hint)
    : service_registry(new ServiceRegistry()),
      concurrency_hint(concurrency_hint) {}

ServiceContext::~ServiceContext() {
  if (service_registry) delete service_registry;
}

void ServiceContext::OnShutdown(functor_type&& functor) {
  on_shutdown_.connect(std::move(functor));
}

void ServiceContext::Shutdown() {
  service_registry->Shutdown();
  on_shutdown_();
}

void ServiceContext::Run() {
  ExecutorService* service = &UseService<ExecutorService>();
  service->Release();
  service->Run();
  service_registry->Join();
}
