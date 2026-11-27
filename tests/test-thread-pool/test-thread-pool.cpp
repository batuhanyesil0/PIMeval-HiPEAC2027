// Regression tests for batch completion and worker-only execution.
#include "pimUtils.h"
#include <cassert>
#include <chrono>
#include <iostream>
#include <memory>

class countingWorker : public pimUtils::threadWorker {
public:
  countingWorker(std::thread::id caller, bool delay)
    : m_caller(caller), m_delay(delay) {}

  void execute() override
  {
    assert(std::this_thread::get_id() != m_caller);
    if (m_delay) {
      std::this_thread::sleep_for(std::chrono::microseconds(50));
    }
    ++calls;
  }

  std::atomic<unsigned> calls{0};

private:
  std::thread::id m_caller;
  bool m_delay;
};

int main()
{
  const auto caller = std::this_thread::get_id();
  // numThreads includes the caller: exercise 1, 3 and 7 actual workers.
  for (size_t numThreads : {2u, 4u, 8u}) {
    const size_t workerCount = numThreads - 1;
    {
      pimUtils::threadPool idlePool(numThreads);
    }
    pimUtils::threadPool pool(numThreads);
    const std::vector<size_t> sizes = {
      0, 1, workerCount - 1, workerCount, workerCount + 1, 512
    };
    for (unsigned batch = 0; batch < 100; ++batch) {
      for (size_t size : sizes) {
        std::vector<std::unique_ptr<countingWorker>> owned;
        std::vector<pimUtils::threadWorker*> jobs;
        for (size_t i = 0; i < size; ++i) {
          // Delay the last queued job to exercise an empty queue with
          // unfinished work, as well as batches of immediately ready work.
          owned.emplace_back(new countingWorker(caller, batch % 2 && i + 1 == size));
          jobs.push_back(owned.back().get());
        }
        pool.doWork(jobs);
        for (const auto& job : owned) {
          assert(job->calls.load() == 1);
        }
        // Immediately reuse the pool and verify completion again.
        pool.doWork(jobs);
        for (const auto& job : owned) {
          assert(job->calls.load() == 2);
        }
      }
    }
  }
  std::cout << "PASS: 3600 batches; each job completed once per submission; caller never executes jobs\n";
}
