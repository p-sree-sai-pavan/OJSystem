# Online Judge System
A terminal-based competitive programming judge engine built in C++ with PostgreSQL, mimicking core backend behavior of systems like Codeforces.

---

## Table of Contents
- [Overview](#overview)
- [Tech Stack](#tech-stack)
- [System Architecture](#system-architecture)
- [Features](#features)
- [Database Schema](#database-schema)
- [Judge Engine](#judge-engine)
- [Verdict Types](#verdict-types)
- [Commands & Terminal Interface](#commands--terminal-interface)
- [Folder Structure](#folder-structure)
- [Configuration](#configuration)
- [Scope & Boundaries](#scope--boundaries)
- [CV Highlights](#cv-highlights)

---

## Overview

This project is a fully functional, terminal-based online judge. The user browses problems, reads descriptions and visible test cases, submits a C++ source file by path, and receives a per-test-case verdict. All submissions are persisted in a PostgreSQL database and queryable via commands.

No web UI. No login system. No frameworks. Raw C++, POSIX APIs, and SQL.

---

## Tech Stack

| Layer | Technology |
|---|---|
| Language | C++17 |
| Database | PostgreSQL |
| DB Connector | libpqxx |
| Execution | POSIX — fork(), exec(), setrlimit() |
| Compiler (submissions) | g++ (invoked as subprocess) |
| Config | JSON config file (nlohmann/json) |

---

## System Architecture

```
User (Terminal)
      |
      v
 CLI Controller          ← renders menus, reads input, routes commands
      |
      +---> Problem Viewer     ← fetches from DB, displays question + visible TCs
      |
      +---> Submission Handler ← takes file path, hashes file, checks DB for duplicate
                  |
                  v
           Judge Queue (producer-consumer, threaded)
                  |
                  v
           Judge Engine
            |        |
       Compiler    Executor
       (g++ CE)    (fork+exec+setrlimit)
                  |
            Output Comparator
            |           |
       Strict Match   Custom Checker (per-problem, optional)
       + whitespace   + float epsilon
       tolerant
                  |
                  v
           Verdict Writer → PostgreSQL (submissions table)
                  |
                  v
           Terminal Output (per test case result)
```

---

## Features

### Problem Browser
- Lists all problems with ID, title, difficulty, and personal solve status
- Select by ID to open problem view
- Problem view shows: description, constraints, input format, output format, visible test cases
- Shows acceptance rate (computed live from submissions table)
- Shows per-problem tags, filterable via `/problems --tag <tag>`

### Submission System
- User provides path to a `.cpp` file
- File is hashed (SHA-256 or similar) before judging
- If identical hash + same problem exists in DB → verdict pulled directly, no rejudge
- Compilation errors captured from `stderr`, displayed to user with exact `g++` output
- Each test case judged independently, all results shown (not stopped at first failure)
- Submission status lifecycle: `pending → compiling → running → done`

### Judge Engine
- `fork()` creates child process per test case
- `exec()` runs compiled binary inside `/sandbox/` directory
- `setrlimit()` enforces:
  - `RLIMIT_CPU` → Time Limit (TLE)
  - `RLIMIT_AS` → Memory Limit (MLE)
- Signal detection: SIGSEGV, SIGABRT reported as RE with signal name
- Runtime measured with `clock_gettime()`

### Output Comparison (Three Modes)
1. **Strict with whitespace tolerance** — trims trailing spaces and newlines before comparison. Default for all problems.
2. **Float epsilon comparison** — for problems with decimal output, compares within a configurable epsilon (default `1e-6`). Enabled per-problem via DB flag.
3. **Custom checker** — per-problem executable validator. Accepts three arguments: input file, expected output file, user output file. Returns exit code 0 for AC, non-zero for WA. Used when multiple valid outputs exist.

### Submission History (`/submissions`)
- Shows: submission number, timestamp (ms precision), problem title, verdict, runtime
- Filterable: `/submissions --problem <id>`, `/submissions --verdict AC`

### Profile (`/profile`)
- Total problems attempted
- Total solved (unique AC problems)
- Acceptance rate
- Last active timestamp
- All derived from live DB queries, no separate profile table needed

### Judge Queue
- Main thread pushes submission job to a concurrent queue
- Worker thread picks and judges
- Demonstrates producer-consumer concurrency pattern
- Allows terminal to remain responsive during judging

---

## Database Schema

### `problems`
```sql
CREATE TABLE problems (
    id              SERIAL PRIMARY KEY,
    title           VARCHAR(255) NOT NULL,
    description     TEXT NOT NULL,
    difficulty      VARCHAR(10) CHECK (difficulty IN ('Easy', 'Medium', 'Hard')),
    time_limit_ms   INTEGER NOT NULL DEFAULT 1000,
    memory_limit_mb INTEGER NOT NULL DEFAULT 256,
    tags            TEXT[],
    checker_path    VARCHAR(512),        -- NULL means default comparator
    use_float_eps   BOOLEAN DEFAULT FALSE,
    float_epsilon   DOUBLE PRECISION DEFAULT 1e-6,
    created_at      TIMESTAMP DEFAULT NOW()
);
```

### `test_cases`
```sql
CREATE TABLE test_cases (
    id          SERIAL PRIMARY KEY,
    problem_id  INTEGER REFERENCES problems(id) ON DELETE CASCADE,
    input       TEXT NOT NULL,
    expected    TEXT NOT NULL,
    is_hidden   BOOLEAN DEFAULT TRUE,
    tc_order    INTEGER NOT NULL
);

CREATE INDEX idx_tc_problem ON test_cases(problem_id);
```

### `submissions`
```sql
CREATE TABLE submissions (
    id           SERIAL PRIMARY KEY,
    problem_id   INTEGER REFERENCES problems(id),
    file_path    VARCHAR(512),
    file_hash    VARCHAR(64),
    verdict      VARCHAR(10) CHECK (verdict IN ('AC','WA','TLE','MLE','CE','RE','PENDING')),
    runtime_ms   DOUBLE PRECISION,
    tc_results   JSONB,               -- per test case breakdown
    ce_output    TEXT,                -- compiler error if CE
    status       VARCHAR(20) DEFAULT 'pending',
    submitted_at TIMESTAMP(3) DEFAULT NOW()
);

CREATE INDEX idx_sub_problem ON submissions(problem_id);
CREATE INDEX idx_sub_time    ON submissions(submitted_at DESC);
```

---

## Judge Engine

### Compilation
```
g++ -O2 -o /sandbox/bin/sol /sandbox/src/<hash>.cpp 2> /sandbox/ce.txt
```
- Exit code non-zero → CE verdict, `ce.txt` content shown to user

### Execution Per Test Case
```
fork()
  → child: setrlimit(CPU, time_limit)
           setrlimit(AS,  memory_limit)
           exec("/sandbox/bin/sol") with stdin redirected from input file
  → parent: waitpid() with timeout
            read child stdout from pipe
            check exit status / signal
```

### Comparison Logic
```
if problem.checker_path is set:
    run checker(input, expected, user_output) → exit code decides AC/WA
else if problem.use_float_eps:
    tokenize both outputs, compare each token as double within epsilon
else:
    trim trailing whitespace on each line, compare line by line
```

---

## Verdict Types

| Verdict | Meaning |
|---|---|
| AC | All test cases passed |
| WA | Output mismatch on one or more test cases |
| TLE | Exceeded CPU time limit |
| MLE | Exceeded memory limit |
| CE | Compilation failed (error shown) |
| RE | Runtime error — crash, signal reported (e.g., SIGSEGV) |
| PENDING | In queue, not yet judged |

---

## Commands & Terminal Interface

```
(no args)           → show problem list
<number>            → open problem by ID
/submit <filepath>  → submit file for current problem
/submissions        → full submission history
/submissions --problem <id>
/submissions --verdict <AC|WA|TLE|...>
/profile            → personal stats
/problems --tag <tag>
/help               → list commands
/exit               → quit
```

---

## Folder Structure

```
online-judge/
├── src/
│   ├── main.cpp              ← entry point, CLI loop
│   ├── cli/
│   │   ├── menu.cpp          ← problem list rendering
│   │   ├── problem_view.cpp  ← problem display
│   │   └── commands.cpp      ← /submissions, /profile, routing
│   ├── judge/
│   │   ├── judge_engine.cpp  ← fork/exec/setrlimit logic
│   │   ├── comparator.cpp    ← strict, float, custom checker
│   │   ├── compiler.cpp      ← g++ invocation, CE capture
│   │   └── queue.cpp         ← producer-consumer judge queue
│   └── db/
│       ├── db_connection.cpp ← libpqxx pool
│       ├── problems_db.cpp   ← problem queries
│       └── submissions_db.cpp← submission insert/fetch
├── sandbox/
│   ├── src/                  ← submitted source files (by hash)
│   └── bin/                  ← compiled binaries
├── checkers/                 ← custom checker executables per problem
├── config.json               ← DB credentials, sandbox path, defaults
├── schema.sql                ← full DB schema, run once to initialize
├── problems/                 ← seed data: problem descriptions, test cases
└── README.md
```

---

## Configuration

`config.json`
```json
{
  "db": {
    "host": "localhost",
    "port": 5432,
    "name": "online_judge",
    "user": "oj_user",
    "password": "your_password"
  },
  "sandbox": {
    "src_dir": "./sandbox/src",
    "bin_dir": "./sandbox/bin",
    "default_time_limit_ms": 1000,
    "default_memory_limit_mb": 256
  },
  "judge": {
    "worker_threads": 2,
    "float_epsilon": 1e-6
  }
}
```

---

## Scope & Boundaries

| In Scope | Out of Scope |
|---|---|
| C++ submissions only | Multi-language support |
| File path submission | In-terminal code editor |
| Local machine execution | Cloud/distributed judging |
| PostgreSQL persistence | NoSQL or file-based storage |
| Terminal-only interface | Web UI or REST API |
| Single-user session | Auth, login, multi-user accounts |
| Personal submission history | Global leaderboard |

---

## CV Highlights

- **OS & Systems:** `fork()`, `exec()`, `setrlimit()`, signal handling, pipe-based I/O redirection
- **Concurrency:** Producer-consumer judge queue using C++ threads and mutex
- **DBMS:** Normalized schema, indexed queries, JSONB for structured verdict storage, live-computed statistics
- **Accuracy:** Whitespace-tolerant comparison, float epsilon matching, custom checker support
- **Software Design:** Config-driven, modular architecture, duplicate submission detection via file hashing
- **Real-world Mimicry:** Hidden test cases, per-test-case verdicts, CE output capture, multi-mode output comparison
