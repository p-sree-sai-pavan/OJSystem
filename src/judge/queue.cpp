#include "queue.h"

JudgeQueue::JudgeQueue(int workers, std::function<void(JudgeJob)> handler)
    : handler_(std::move(handler)) {
    for (int i = 0; i < workers; i++)
        workers_.emplace_back(&JudgeQueue::worker_loop, this);
}

JudgeQueue::~JudgeQueue() {
    { std::unique_lock<std::mutex> lk(mu_); stop_ = true; }
    cv_.notify_all();
    for (auto& t : workers_) t.join();
}

void JudgeQueue::push(JudgeJob job) {
    { std::unique_lock<std::mutex> lk(mu_); queue_.push(std::move(job)); }
    cv_.notify_one();
}

void JudgeQueue::worker_loop() {
    while (true) {
        JudgeJob job;
        {
            std::unique_lock<std::mutex> lk(mu_);
            cv_.wait(lk, [&]{ return stop_ || !queue_.empty(); });
            if (stop_ && queue_.empty()) return;
            job = std::move(queue_.front());
            queue_.pop();
        }
        handler_(job);
    }
}