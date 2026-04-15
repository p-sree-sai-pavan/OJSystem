-- Run once: psql -U postgres -f schema.sql

CREATE USER oj_user WITH PASSWORD 'oj_pass';
CREATE DATABASE online_judge OWNER oj_user;
\c online_judge
GRANT ALL PRIVILEGES ON DATABASE online_judge TO oj_user;
GRANT ALL ON SCHEMA public TO oj_user;

CREATE TABLE problems (
    id              SERIAL PRIMARY KEY,
    title           VARCHAR(255) NOT NULL,
    description     TEXT NOT NULL,
    difficulty      VARCHAR(10) CHECK (difficulty IN ('Easy', 'Medium', 'Hard')),
    time_limit_ms   INTEGER NOT NULL DEFAULT 1000,
    memory_limit_mb INTEGER NOT NULL DEFAULT 256,
    tags            TEXT[],
    checker_path    VARCHAR(512),
    use_float_eps   BOOLEAN DEFAULT FALSE,
    float_epsilon   DOUBLE PRECISION DEFAULT 1e-6,
    created_at      TIMESTAMP DEFAULT NOW()
);

CREATE TABLE test_cases (
    id          SERIAL PRIMARY KEY,
    problem_id  INTEGER REFERENCES problems(id) ON DELETE CASCADE,
    input       TEXT NOT NULL,
    expected    TEXT NOT NULL,
    is_hidden   BOOLEAN DEFAULT TRUE,
    tc_order    INTEGER NOT NULL
);
CREATE INDEX idx_tc_problem ON test_cases(problem_id);

CREATE TABLE submissions (
    id           SERIAL PRIMARY KEY,
    problem_id   INTEGER REFERENCES problems(id),
    file_path    VARCHAR(512),
    file_hash    VARCHAR(64),
    verdict      VARCHAR(10) CHECK (verdict IN ('AC','WA','TLE','MLE','CE','RE','PENDING')),
    runtime_ms   DOUBLE PRECISION,
    tc_results   JSONB,
    ce_output    TEXT,
    status       VARCHAR(20) DEFAULT 'pending',
    submitted_at TIMESTAMP(3) DEFAULT NOW()
);
CREATE INDEX idx_sub_problem ON submissions(problem_id);
CREATE INDEX idx_sub_time    ON submissions(submitted_at DESC);

GRANT ALL PRIVILEGES ON ALL TABLES IN SCHEMA public TO oj_user;
GRANT ALL PRIVILEGES ON ALL SEQUENCES IN SCHEMA public TO oj_user;