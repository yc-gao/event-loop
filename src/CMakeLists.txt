add_library(EventLoop DeadlineTimerService.cc ExecutorService.cc ReactorService.cc RosTopicService.cc ServiceContext.cc ServiceRegistry.cc Timer.cc)
target_link_libraries(EventLoop Folly::folly ${Boost_LIBRARIES} ${catkin_LIBRARIES})
