#include "ctu_capi.h"

#include <atomic>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <string>
#include <thread>
#include <utility>

#include "ctu_engine.h"

namespace {
std::mutex mu;
std::condition_variable cv;
std::deque<std::pair<int, std::string>> queue;
ctu_callback callback = nullptr;
void* cbUser = nullptr;
int running = 0;  // channel of the search in progress, 0 if none
std::atomic<bool> stopFlag{false};
bool started = false;

void loop() {
  for (;;) {
    std::pair<int, std::string> job;
    {
      std::unique_lock<std::mutex> lk(mu);
      cv.wait(lk, [] { return !queue.empty(); });
      job = std::move(queue.front()); queue.pop_front();
      running = job.first; stopFlag = false;
    }
    int ch = job.first;
    try {
      ctu::handle(job.second, [ch](const std::string& line) { if (callback) callback(ch, line.c_str(), cbUser); }, &stopFlag);
    } catch (...) {
      if (callback) callback(ch, "{\"m\":-1,\"error\":true}", cbUser);
    }
    std::lock_guard<std::mutex> lk(mu); running = 0;
  }
}
}  // namespace

extern "C" {
void ctu_init(ctu_callback cb, void* user) {
  std::lock_guard<std::mutex> lk(mu);
  callback = cb; cbUser = user;
  if (!started) { started = true; std::thread(loop).detach(); }
}
void ctu_post(int channel, const char* request) {
  { std::lock_guard<std::mutex> lk(mu); queue.emplace_back(channel, request ? request : ""); }
  cv.notify_one();
}
void ctu_stop(int channel) {
  std::lock_guard<std::mutex> lk(mu);
  for (auto it = queue.begin(); it != queue.end();) it = it->first == channel ? queue.erase(it) : it + 1;
  if (running == channel) stopFlag = true;
}
int ctu_threads(void) { return ctu::hardwareThreads(); }
}
