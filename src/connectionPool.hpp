#pragma once
#include <mutex>
#include <condition_variable>
#include <deque>
#include <memory>
#include <functional>
#include <chrono>

template<typename T>
class ConnectionPool {
public:
    using CreateFn = std::function<std::shared_ptr<T>()>;

    ConnectionPool(CreateFn factory, size_t max_size = 8)
        : factory_(factory), max_size_(max_size) {}

    std::shared_ptr<T> acquire(std::chrono::milliseconds timeout = std::chrono::milliseconds(5000)) {
        std::unique_lock<std::mutex> lk(mutex_);
        auto deadline = std::chrono::steady_clock::now() + timeout;

        while (pool_.empty() && (live_count_ >= max_size_)) {
            if (cv_.wait_until(lk, deadline) == std::cv_status::timeout)
                return nullptr;
        }

        if (!pool_.empty()) {
            auto conn = pool_.front(); pool_.pop_front();
            return conn;
        }

        auto conn = factory_();
        if (conn) ++live_count_;
        return conn;
    }

    void release(std::shared_ptr<T> conn) {
        std::lock_guard<std::mutex> lk(mutex_);
        pool_.push_back(conn);
        cv_.notify_one();
    }

private:
    CreateFn factory_;
    size_t max_size_;
    size_t live_count_ = 0;
    std::deque<std::shared_ptr<T>> pool_;
    std::mutex mutex_;
    std::condition_variable cv_;
};
