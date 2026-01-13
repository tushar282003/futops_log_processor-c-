# Multi-Threaded Log Processing Service (C++)

## Overview
This project is a Linux-style multi-threaded log processing service written in C++.
It continuously monitors a log file, processes logs in real time, categorizes them,
and provides periodic summaries.

The project demonstrates:
- C++ multithreading
- Thread synchronization
- File handling
- Signal handling
- Docker-ready architecture

---

## Architecture
The application uses a producer-consumer model:

- Log Reader Thread:
  - Continuously reads new log entries from app.log
  - Pushes valid log lines into a thread-safe queue

- Log Processor Thread:
  - Consumes log entries from the queue
  - Categorizes logs by level (INFO, WARNING, ERROR, DEBUG)
  - Writes ERROR logs into error.log

- Summary Thread:
  - Prints log statistics every 10 seconds

---

## Thread Model
- std::thread for concurrency
- std::mutex and std::condition_variable for synchronization
- std::atomic counters for thread-safe statistics
- Graceful shutdown using SIGINT (Ctrl+C)

---

## Log Format
[TIMESTAMP] [LEVEL] Message

Example:
[2026-01-13 10:25:30] ERROR Database connection failed

## Build Instructions
```bash
make clean
make
./log_processor