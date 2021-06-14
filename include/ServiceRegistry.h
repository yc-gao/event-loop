#pragma once

#include <map>
#include <mutex>
#include <typeinfo>
#include <utility>

#include "ServiceBuilder.h"

class Service;
class ServiceContext;

class ServiceRegistry {
 public:
  struct key_type {
    const std::type_info* info;
    int id;
    bool operator<(const key_type& other) const {
      return std::make_pair(info, id) < std::make_pair(other.info, other.id);
    }

    key_type Next() const { return key_type{info, id + 1}; }
  };

  virtual ~ServiceRegistry();

  template <typename Tp>
  key_type GenerateKey(int id) {
    return key_type{&typeid(Tp), id};
  }

  template <typename ServiceType>
  ServiceType& UseService(ServiceContext& context, int id) {
    key_type key = GenerateKey<ServiceType>(id);
    ServiceBuilder builder = typename ServiceType::Builder(context);
    return *dynamic_cast<ServiceType*>(DoUseService(key, builder));
  }

  Service* DoUseService(key_type key, const ServiceBuilder& builder);

  void Shutdown();

  void Join();

 private:
  std::map<key_type, Service*> key2service_;
  std::recursive_mutex service_mutex_;
};
