#pragma once

#include <QObject>
#include <QThread>

#include <utility>

/// A thread that runs jobs one after another.
class Worker {
public:
    Worker() {
        context_.moveToThread(&thread_);
        thread_.start();
    }
    /// Waits for the running job. Jobs that have not started are dropped.
    ~Worker() {
        thread_.quit();
        thread_.wait();
    }
    Worker(const Worker&) = delete;
    Worker& operator=(const Worker&) = delete;

    template <class Job>
    void post(Job&& job) {
        QMetaObject::invokeMethod(&context_, std::forward<Job>(job), Qt::QueuedConnection);
    }

private:
    QThread thread_;
    QObject context_;
};
