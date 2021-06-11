#pragma once

#include <functional>

class Service;

class ServiceBuilder {
 public:
  typedef std::function<Service*()> builder_type;

  template <typename Builder>
  ServiceBuilder(Builder&& builder)
      : builder_([builder = std::forward<Builder>(builder)]() -> Service* {
          return builder.Build();
        }) {}

  Service* Build() const { return builder_(); }

 private:
  builder_type builder_;
};
