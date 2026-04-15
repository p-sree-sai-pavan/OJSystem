#include "judge_engine.h"
#include "comparator.h"
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/resource.h>
#include <sys/time.h>
#include <unistd.h>
#include <fcntl.h>
#include <signal.h>
#include <time.h>
#include <fstream>
#include <filesystem>
#include <nlohmann/json.hpp>

namespace fs = std::filesystem;

static std::string sig_name(int sig) {
    switch(sig) {
        case SIGSEGV: return "SIGSEGV";
        case SIGABRT: return "SIGABRT";
        case SIGFPE:  return "SIGFPE";
        case SIGBUS:  return "SIGBUS";
        default:      return "SIG" + std::to_string(sig);
    }
}

static TCResult run_testcase(const std::string& binary,
                             const TestCase& tc,
                             int time_limit_ms,
                             int memory_limit_mb,
                             const std::string& work_dir,
                             const CompareConfig& cmp_cfg) {
    TCResult res;
    res.tc_index = tc.tc_order;

    // write input/expected to tmp files
    std::string in_file  = work_dir + "/tc_in.txt";
    std::string exp_file = work_dir + "/tc_exp.txt";
    std::string out_file = work_dir + "/tc_out.txt";

    { std::ofstream f(in_file);  f << tc.input;    }
    { std::ofstream f(exp_file); f << tc.expected; }

    // measure wall time
    struct timespec t_start, t_end;
    clock_gettime(CLOCK_MONOTONIC, &t_start);

    pid_t pid = fork();
    if (pid == 0) {
        // --- child ---
        // set CPU time limit
        struct rlimit rl_cpu;
        rl_cpu.rlim_cur = rl_cpu.rlim_max =
            (time_limit_ms / 1000) + 1; // +1 for ceil
        setrlimit(RLIMIT_CPU, &rl_cpu);

        // set address space limit
        struct rlimit rl_as;
        rl_as.rlim_cur = rl_as.rlim_max =
            (rlim_t)memory_limit_mb * 1024 * 1024;
        setrlimit(RLIMIT_AS, &rl_as);

        // redirect stdin
        int fd_in = open(in_file.c_str(), O_RDONLY);
        dup2(fd_in, STDIN_FILENO);
        close(fd_in);

        // redirect stdout
        int fd_out = open(out_file.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
        dup2(fd_out, STDOUT_FILENO);
        close(fd_out);

        // suppress stderr
        int fd_null = open("/dev/null", O_WRONLY);
        dup2(fd_null, STDERR_FILENO);
        close(fd_null);

        execl(binary.c_str(), binary.c_str(), nullptr);
        _exit(1); // exec failed
    }

    // --- parent ---
    // wait with timeout
    int status;
    int elapsed_ms = 0;
    const int poll_interval_ms = 50;

    while (elapsed_ms < time_limit_ms + 500) {
        pid_t r = waitpid(pid, &status, WNOHANG);
        if (r == pid) break;
        usleep(poll_interval_ms * 1000);
        elapsed_ms += poll_interval_ms;
    }

    // if still running → TLE
    if (waitpid(pid, &status, WNOHANG) != pid) {
        kill(pid, SIGKILL);
        waitpid(pid, &status, 0);
        res.verdict    = "TLE";
        res.runtime_ms = time_limit_ms;
        return res;
    }

    clock_gettime(CLOCK_MONOTONIC, &t_end);
    res.runtime_ms = (t_end.tv_sec  - t_start.tv_sec)  * 1000.0 +
                     (t_end.tv_nsec - t_start.tv_nsec) / 1e6;

    if (res.runtime_ms > time_limit_ms) {
        res.verdict = "TLE";
        return res;
    }

    if (WIFSIGNALED(status)) {
        int sig = WTERMSIG(status);
        if (sig == SIGXCPU) {
            res.verdict = "TLE";
        } else {
            res.verdict     = "RE";
            res.signal_name = sig_name(sig);
        }
        return res;
    }

    if (WIFEXITED(status) && WEXITSTATUS(status) != 0) {
        // check if memory-related (AS limit hit often causes bad_alloc → exit 1)
        res.verdict = "RE";
        return res;
    }

    // compare output
    bool ac = compare_output(in_file, exp_file, out_file, cmp_cfg);
    res.verdict = ac ? "AC" : "WA";
    return res;
}

JudgeResult judge(const std::string& binary,
                  const Problem& problem,
                  const std::vector<TestCase>& test_cases,
                  const std::string& sandbox_dir) {
    fs::create_directories(sandbox_dir);

    CompareConfig cmp;
    if (!problem.checker_path.empty()) {
        cmp.mode         = CompareMode::CUSTOM;
        cmp.checker_path = problem.checker_path;
    } else if (problem.use_float_eps) {
        cmp.mode    = CompareMode::FLOAT_EPS;
        cmp.epsilon = problem.float_epsilon;
    }

    JudgeResult result;
    result.max_runtime_ms = 0;

    std::string worst = "AC";
    // priority: RE > MLE > TLE > WA > AC
    auto priority = [](const std::string& v) {
        if (v == "RE")  return 5;
        if (v == "MLE") return 4;
        if (v == "TLE") return 3;
        if (v == "WA")  return 2;
        return 1;
    };

    for (auto& tc : test_cases) {
        TCResult r = run_testcase(binary, tc,
                                  problem.time_limit_ms,
                                  problem.memory_limit_mb,
                                  sandbox_dir, cmp);
        result.tc_results.push_back(r);
        if (r.runtime_ms > result.max_runtime_ms)
            result.max_runtime_ms = r.runtime_ms;
        if (priority(r.verdict) > priority(worst))
            worst = r.verdict;
    }

    result.final_verdict = worst;
    return result;
}