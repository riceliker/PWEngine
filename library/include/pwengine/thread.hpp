#pragma once

#include <shared_mutex>
#include <atomic>

namespace PWEngine 
{
    struct MutexReadWrite
    {
        std::shared_mutex rw_mtx;
        std::atomic<bool> is_stop = false;

        template<typename F> void read(F&& func)
        {
            while (!is_stop.load()) {
                if (rw_mtx.try_lock_shared()) {
                    func();
                    rw_mtx.unlock_shared();
                    return;
                }
            }
        }

        template<typename F> void write(F&& func)
        {
            while (!is_stop.load()) {
                if (rw_mtx.try_lock()) {
                    func();
                    rw_mtx.unlock();
                    return;
                }
            }
        }

        void stop()
        {
            is_stop = true;
        }
    };
}