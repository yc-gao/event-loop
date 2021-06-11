#include "ServiceRegistry.h"

#include "Service.h"

Service* ServiceRegistry::DoUseService(key_type key,
                                       const ServiceBuilder& builder,
                                       ServiceContext* context) {
  std::lock_guard<std::recursive_mutex> service_lock(service_mutex_);
  Service* ptr = nullptr;
  while (ptr == nullptr) {
    auto it = key2service_.find(key);
    if (it != key2service_.end()) {
      ptr = it->second->Acquire();
      if (ptr == nullptr) {
        key = key.Next();
      }
    } else {
      key2service_[key] = builder.Build();
    }
  }
  return ptr;
}

void ServiceRegistry::Shutdown() {
  for (auto it : key2service_) {
    it.second->Shutdown();
  }
}

void ServiceRegistry::Join() {
  for (auto it : key2service_) {
    it.second->Join();
  }

  for (auto it : key2service_) {
    delete it.second;
  }
}
