//
// Created by User on 03.11.2026.
//


#pragma once

#include <queue>
#include <mutex>
#include <condition_variable>
#include <optional>

template<typename T>
class QueueThreadSafe {
    std::queue<T> q;
    mutable std::mutex mutex;
    std::condition_variable cv;

public:
    QueueThreadSafe() = default;

    QueueThreadSafe(const QueueThreadSafe&) = delete;
    QueueThreadSafe& operator=(const QueueThreadSafe&) = delete;

    [[nodiscard]] bool empty() const {
        std::lock_guard lock(mutex);
        return q.empty();
    }

    [[nodiscard]] size_t size() const {
        std::lock_guard lock(mutex);
        return q.size();
    }

    void push(T t) {
        {
            std::lock_guard lock(mutex);
            q.push(std::move(t));
        }
        cv.notify_one();
    }

    std::optional<T> peek () const {
        std::lock_guard lock(mutex);
        if (q.empty()) return std::nullopt;
        return q.front();
    }

    std::optional<T> pop() {
        std::lock_guard lock(mutex);
        if (q.empty()) return std::nullopt;
        auto t = std::move(q.front());
        q.pop();
        return t;
    }
};
