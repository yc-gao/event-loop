#include "ReactorService.h"

#include <errno.h>
#include <string.h>
#include <sys/epoll.h>
#include <unistd.h>

#include <functional>
#include <thread>

#include "ExecutorService.h"
#include "ServiceContext.h"
#include "logging.h"

ReactorService::ReactorService(ServiceContext& context)
    : context_(context),
      executor_service_(context_.UseService<ExecutorService>()),
      epollfd_(epoll_create1(EPOLL_CLOEXEC)) {
  OnClosed([this] { executor_service_.Release(); });
  executor_service_.Post(std::bind(&ReactorService::Run, this));
}

ReactorService::~ReactorService() { close(epollfd_); }

void ReactorService::AddChannel(ReactorChannel* channel) {
  CHECK(IsWorking());
  struct epoll_event event;
  memset(&event, 0, sizeof(event));
  event.data.ptr = channel;

  if (channel->Events() | ReactorChannel::kRead) {
    event.events |= EPOLLIN;
  }
  if (channel->Events() | ReactorChannel::kWrite) {
    event.events |= EPOLLOUT;
  }

  CHECK_EQ(epoll_ctl(epollfd_, EPOLL_CTL_ADD, channel->Fd(), &event), 0)
      << strerror(errno);
  channel_count_++;
}

void ReactorService::RemoveChannel(ReactorChannel* channel) {
  CHECK(IsWorking());
  CHECK_EQ(epoll_ctl(epollfd_, EPOLL_CTL_DEL, channel->Fd(), NULL), 0)
      << strerror(errno);
  channel_count_--;
}

void ReactorService::RunInLoop(functor_type&& functor) {
  CHECK(IsWorking());
  functor_queue_.enqueue(std::move(functor));
}

void ReactorService::Run() {
  while (1) {
    struct epoll_event events[kMaxEvents];
    int num = epoll_wait(epollfd_, events, kMaxEvents, kEpollTimeout);
    if (num >= 0) {
      for (auto event = events; event != events + num; ++event) {
        ReactorChannel* channel = static_cast<ReactorChannel*>(event->data.ptr);
        if (event->events | EPOLLIN) {
          channel->Revents(ReactorChannel::kRead);
        } else if (event->events | EPOLLOUT) {
          channel->Revents(ReactorChannel::kWrite);
        } else if (event->events | (EPOLLRDHUP | EPOLLHUP)) {
          channel->Revents(ReactorChannel::kClose);
        } else {
          channel->Revents(ReactorChannel::kError);
        }
        channel->HandleEvent();
      }
    } else {
      CHECK_EQ(errno, EINTR) << strerror(errno);
    }
    while (!functor_queue_.empty()) {
      functor_queue_.dequeue()();
    }
    if (!IsWorking()) {
      CHECK_EQ(channel_count_, 0);
      while (!functor_queue_.empty()) {
        functor_queue_.dequeue()();
      }
      break;
    }
  }

  Close();
}
