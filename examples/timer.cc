#include <boost/signals2/signal.hpp>
#include <chrono>
#include <csignal>
#include <functional>
#include <iostream>
#include <memory>
#include <thread>

#include "EventLoop.h"

boost::signals2::signal<void(int)> signal_entry;

void signal_handler(int signal) { signal_entry(signal); }

int main(int argc, char const *argv[]) {
  std::signal(SIGINT, signal_handler);

  ServiceContext ctx;
  signal_entry.connect([&](int) { ctx.Shutdown(); });

  std::make_shared<Timer>(
      std::chrono::milliseconds(10),
      [] {
        auto now = std::chrono::steady_clock::now();
        std::cout << "From repeated timer, duration: "
                  << std::chrono::duration_cast<std::chrono::milliseconds>(
                         now.time_since_epoch())
                         .count()
                  << '\n';
      },
      true)
      ->Attach(ctx);

  std::make_shared<Timer>(
      std::chrono::milliseconds(100),
      [] {
        auto now = std::chrono::steady_clock::now();
        std::cout << "From repeated timer, duration: "
                  << std::chrono::duration_cast<std::chrono::milliseconds>(
                         now.time_since_epoch())
                         .count()
                  << '\n';
      },
      true)
      ->Attach(ctx);

  ctx.Run();

  return 0;
}
