add_library(EventLoop ServiceContext.cc Timer.cc DeadlineTimerService.cc ServiceRegistry.cc ReactorService.cc ExecutorService.cc)
target_link_libraries(EventLoop Folly::folly)
