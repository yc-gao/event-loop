#include "RosTopicService.h"

#include <functional>

#include "ExecutorService.h"
#include "ServiceContext.h"

namespace ros {
void atexitCallback();
}

RosTopicService::RosTopicService(ServiceContext& context)
    : context_(context), executor_(context_.UseService<ExecutorService>()) {
  executor_.Post(std::bind(&RosTopicService::SpinThread, this));
}

void RosTopicService::SpinThread() {
  ros::M_string remappings;
  std::string name = "RosTopicService";
  uint32_t options = 0;

  OnShutdown(ros::atexitCallback);
  ros::init(remappings, name, options);

  while (IsWorking()) {
    ros::spinOnce();
  }

  topic2pub_.clear();
  topic2sub_.clear();

  Close();
}
