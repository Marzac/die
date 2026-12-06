/**
    DIE ENGINE
    Depth Integration Engine / A modern ray-caster
    (c) Fred's Lab 2024-2026
    Frédéric Meslin / info@fredslab.net
    SPDX-License-Identifier: MIT
    If used commercially, contributions, donations are highly appreciated.

    pool of reusable threads
*/

#ifndef WORKERPOOL_H
#define WORKERPOOL_H

#include <vector>
#include <thread>
#include <functional>
#include <mutex>
#include <condition_variable>

/*****************************************************************************/
/**
    \brief Fixed pool of reusable worker threads
*/
class WorkerPool
{
public:
    static constexpr unsigned WorkersMax = 8; ///< thread cap, also sizes the renderer contexts

    /// \brief One thread per hardware thread, up to WorkersMax
    WorkerPool();
    /// \brief Finish the queued jobs, then join the threads
    ~WorkerPool();

    /// \brief Add a job to the pool (jobs may run in any order)
    void enqueue(std::function<void()> job);

    /// \brief Block until all enqueued jobs have completed
    void waitAll();

    /// \brief Number of worker threads in the pool
    int workerCount() const {return activeWorkers;}

private:
    std::vector<std::thread> workers;
    std::vector<std::function<void()>> jobs; ///< queued, taken from the back

    std::mutex queueMutex; ///< guards the jobs and the counters

    std::condition_variable jobCV; ///< wakes a worker: a job or stop
    std::condition_variable waitCV; ///< wakes waitAll(): all jobs done

    bool stop; ///< set by the destructor
    int jobsPrepared; ///< queued, not started
    int jobsUnfinished; ///< queued or running
    int activeWorkers; ///< threads started
};

#endif // WORKERPOOL_H
