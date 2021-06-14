#pragma once

#include <map>
#include <string>

#include "Service.h"
#include "ros/ros.h"

class ServiceContext;
class ExecutorService;

class RosTopicService : public ServiceAdapter<RosTopicService> {
 public:
  typedef ros::Publisher pub_type;
  typedef ros::Subscriber sub_type;

  RosTopicService(ServiceContext&);

  void SpinThread();

 private:
  ServiceContext& context_;
  ExecutorService& executor_;

  std::map<std::string, pub_type> topic2pub_;
  std::map<std::string, sub_type> topic2sub_;
};
