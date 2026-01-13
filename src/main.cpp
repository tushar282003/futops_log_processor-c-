#include <iostream>
#include <fstream>
#include <string>
#include <queue>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <csignal>
#include <chrono>

// ---------- Shared Data ----------
std::queue<std::string> logQueue;
std::mutex queueMutex;
std::condition_variable queueCV;
std::atomic<bool> running(true);

// Counters
std::atomic<int> infoCount(0);
std::atomic<int> warningCount(0);
std::atomic<int> errorCount(0);
std::atomic<int> debugCount(0);


// ---------- Helper Function ----------
std::string extractLogLevel(const std::string& log) {
    // Expected format: [TIMESTAMP] [LEVEL] Message
    size_t levelStart = log.find("] ");
    if (levelStart == std::string::npos) return "";

    size_t levelEnd = log.find(" ", levelStart + 2);
    if (levelEnd == std::string::npos) return "";

    return log.substr(levelStart + 2, levelEnd - (levelStart + 2));
}

// ---------- Threads ----------
void logReaderThread() {
    std::ifstream logFile("logs/app.log");

    if (!logFile.is_open()) {
        std::cerr << "ERROR: app.log not found\n";
        running = false;
        return;
    }

    std::string line;
    while (running) {
        if (std::getline(logFile, line)) {
            std::lock_guard<std::mutex> lock(queueMutex);
            logQueue.push(line);
            queueCV.notify_one();
        } else {
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
        }
    }

    logFile.close();
}

void logProcessorThread() {
    std::ofstream errorFile("error.log", std::ios::app);

    while (running) {
        std::unique_lock<std::mutex> lock(queueMutex);
        queueCV.wait(lock, [] {
            return !logQueue.empty() || !running;
        });

        while (!logQueue.empty()) {
            std::string log = logQueue.front();
            logQueue.pop();
            lock.unlock();

            std::string level = extractLogLevel(log);

            if (level == "INFO") {
                infoCount++;
            } else if (level == "WARNING") {
                warningCount++;
            } else if (level == "ERROR") {
                errorCount++;
                errorFile << log << std::endl;
            } else if (level == "DEBUG") {
                debugCount++;
            } else {
                std::cerr << "Invalid log format: " << log << std::endl;
            }

            lock.lock();
        }
    }

    errorFile.close();
}


void summaryThread() {
    while (running) {
        std::this_thread::sleep_for(std::chrono::seconds(10));

        std::cout << "\n----- Log Summary -----\n";
        std::cout << "INFO: " << infoCount.load() << "\n";
        std::cout << "WARNING: " << warningCount.load() << "\n";
        std::cout << "ERROR: " << errorCount.load() << "\n";
        std::cout << "DEBUG: " << debugCount.load() << "\n";
        std::cout << "-----------------------\n";
    }
}



// ---------- Signal Handler ----------
void handleSignal(int sig) {
    if (sig == SIGINT) {
        std::cout << "\nSIGINT received. Shutting down...\n";
        running = false;
        queueCV.notify_all();
    }
}

// ---------- Main ----------
int main() {
    std::signal(SIGINT, handleSignal);

    std::cout << "Log Processing Service Started\n";

    std::thread reader(logReaderThread);
    std::thread processor(logProcessorThread);
    std::thread summary(summaryThread);

    reader.join();
    processor.join();
    summary.join();


    std::cout << "Service stopped.\n";
    return 0;
}

#ifdef _WIN32
#include <windows.h>
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
    return main();
}
#endif
