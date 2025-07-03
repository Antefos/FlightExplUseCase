
#include <iostream>
#include "Scheduler/BaseScheduler.hpp"
#include "Scheduler/Task.hpp"
using Clock = std::chrono::steady_clock;
using TimePoint = Clock::time_point;
int main()
{
   Scheduler::BaseScheduler scheduler;

   scheduler.addTask({3, "LowPriorityDelayed",
                      Clock::now() + std::chrono::seconds(3),
                      []()
                      {
                         std::cout << "Low priority task done (after 3s)\n";
                      }});

   scheduler.addTask({10, "ImmediateHighPriority",
                      Clock::now(),
                      []()
                      {
                         std::cout << "High priority task done (immediate)\n";
                      }});

   scheduler.addTask({5, "MediumPriorityDelayed",
                      Clock::now() + std::chrono::seconds(1),
                      []()
                      {
                         std::cout << "Medium priority task done (after 1s)\n";
                      },
                      std::chrono::milliseconds(1000),
                      5});

   scheduler.run();

   return 0;
}
