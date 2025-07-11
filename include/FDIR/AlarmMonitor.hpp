#pragma once
#include "BaseComponent.hpp"

namespace taskqueue
{
template <typename T>
class TaskQueue;
}

namespace fdir
{
class Alarm;
class AlarmMonitor : public BaseComponent
{
   public:
    AlarmMonitor(taskqueue::TaskQueue<fdir::Alarm>& alarmQueue);
    ~AlarmMonitor() override;

   private:
    void run() override;
    taskqueue::TaskQueue<fdir::Alarm>& m_alarmQueue;
    std::chrono::steady_clock::time_point m_startTime = std::chrono::steady_clock::now();
};

}  // namespace fdir