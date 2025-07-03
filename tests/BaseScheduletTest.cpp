#include <gtest/gtest.h>
#include "Scheduler/BaseScheduler.hpp"
#include "Scheduler/Task.hpp"
using Clock = std::chrono::steady_clock;
using TimePoint = Clock::time_point;

class BaseSchedulerTest : public ::testing::Test {
protected:
    // You can use SetUp() and TearDown() if needed
    void SetUp() override {
        // Initialize resources if needed
    }

    void TearDown() override {
        // Cleanup if needed
    }

    // Example scheduler instance, adjust constructor as needed
    Scheduler::BaseScheduler _scheduler;
};

TEST_F(BaseSchedulerTest, AddTaskIncreasesTaskCount) {
    // Example pseudo-code, adjust to your API
    // _scheduler.addTask({3, "LowPriorityDelayed",
    //                   Clock::now() + std::chrono::seconds(3),
    //                   []()
    //                   {
    //                      std::cout << "Low priority task done (after 3s)\n";
    //                   }});
    // EXPECT_EQ(_scheduler.getTaskCount(), 1);
}
