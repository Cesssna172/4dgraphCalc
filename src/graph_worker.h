#pragma once
#include "scene.h"
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <optional>
#include <thread>

// CPU sampling only. OpenGL and publishing geometry remain on the UI thread.
class GraphWorker {
public:
    GraphWorker() : thread_([this] { Run(); }) {}
    ~GraphWorker() {
        { std::lock_guard<std::mutex> lock(mutex_);stopping_=true; }
        changed_.notify_one();
        thread_.join();
    }
    GraphWorker(const GraphWorker&)=delete;
    GraphWorker& operator=(const GraphWorker&)=delete;
    void Reset(Scene::Sampler sampler) {
        std::lock_guard<std::mutex> lock(mutex_);
        ++revision_;sampler_=std::move(sampler);
        pending_.reset();completed_.reset();
    }
    void Request(double parameter) {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if(!sampler_) return;
            pending_=parameter; // Replace pending work, never accumulate old frames.
        }
        changed_.notify_one();
    }
    std::optional<Scene::GraphData> Poll() {
        std::lock_guard<std::mutex> lock(mutex_);
        auto result=std::move(completed_);completed_.reset();return result;
    }
private:
    std::mutex mutex_;
    std::condition_variable changed_;
    Scene::Sampler sampler_;
    std::optional<double> pending_;
    std::optional<Scene::GraphData> completed_;
    std::atomic<bool> stopping_{false};
    std::atomic<uint64_t> revision_{0};
    std::thread thread_;
    void Run() {
        for(;;) {
            std::unique_lock<std::mutex> lock(mutex_);
            changed_.wait(lock,[this] { return stopping_||pending_.has_value(); });
            if(stopping_) return;
            const auto sampler=sampler_;
            const auto revision=revision_.load();
            const double parameter=*pending_;pending_.reset();
            lock.unlock();
            const Scene::Cancel cancelled=[this,revision] { return stopping_||revision_!=revision; };
            try {
                auto result=sampler(parameter,cancelled);
                lock.lock();
                if(!cancelled()) completed_=std::move(result);
            } catch(const std::exception&) {
                // A cancelled or failed job must not replace the last valid graph.
            }
        }
    }
};
