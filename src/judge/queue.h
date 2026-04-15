#pragma once
#include <functional>
#include <string>
#include <queue>
#include <thread>
#include <vector>
#include <mutex>
#include <condition_variable>

struct JudgeJob {
    int         submission_id;
    int         problem_id;
    std::string file_path;
    std::string file_hash;
};

class JudgeQueue {
public:
    JudgeQueue(int workers, std::function<void(JudgeJob)> handler);
    ~JudgeQueue();
    void push(JudgeJob job);

private:
    void worker_loop();
    std::queue<JudgeJob>      queue_;
    std::mutex                mu_;
    std::condition_variable   cv_;
    bool                      stop_ = false;
    std::function<void(JudgeJob)> handler_;
    std::vector<std::thread>  workers_;
};