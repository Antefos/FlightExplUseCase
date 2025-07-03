#include "Scheduler/BaseScheduler.hpp"
#include <thread>
#include <iostream>

namespace Scheduler
{
    void BaseScheduler::addTask(const Task &task)
    {
        tasks.push(task);
    }

    void BaseScheduler::run()
    {
        std::vector<std::thread> threads;

        while (true)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(50)); // polling interval

            std::lock_guard<std::mutex> lock(queueMutex);
            if (!tasks.empty())
            {
                Task task = tasks.top();

                if (Clock::now() >= task.runAt)
                {
                    tasks.pop();

                    threads.emplace_back([task]()
                                         {
                        std::cout << "[RUNNING] " << task.name
                                  << " | Priority: " << task.priority << "\n";
                        task.execute(); });

                    // Increment runCount for repeating tasks
                    Task updatedTask = task;
                    updatedTask.runCount++;
                    // Reschedule if repeating and stopAfter not reached
                    if (updatedTask.repeatInterval.count() > 0 &&
                        (updatedTask.stopAfter != 0 && updatedTask.runCount < updatedTask.stopAfter))
                    {
                        updatedTask.runAt = Clock::now() + updatedTask.repeatInterval;
                        addTask(updatedTask);
                    }
                }
            }
            else
            {
                break; // all tasks done
            }
        }

        // Join all threads before exiting
        for (auto &t : threads)
        {
            if (t.joinable())
                t.join();
        }
    }
    
} // namespace Scheduler