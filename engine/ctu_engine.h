// Cờ tướng úp engine (C++17). Same search as the JavaScript engine in index.html, plus several threads
// sharing one transposition table (lazy SMP). Requests and replies are the JSON messages the page's
// Web Worker uses, so every app shell only has to pass strings through.
#pragma once
#include <atomic>
#include <functional>
#include <string>

namespace ctu {
// Handle one request (the object the page posts to the worker). `emit` receives each reply line:
// progress lines {id,info:true,...} in analysis mode, then the final {id,m,ty,depth,score,nodes}.
// Setting *stop makes the search return early with the best move found so far.
void handle(const std::string& requestJson, const std::function<void(const std::string&)>& emit,
            std::atomic<bool>* stop = nullptr);
int hardwareThreads();
}
