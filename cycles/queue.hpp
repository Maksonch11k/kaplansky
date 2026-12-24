#pragma once
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>

// Queue entries are independent of all arenas and caches. A worker
// reconstructs its prefix, including the growth order and waiting mask.
struct Prefix64 {
    int length, width, girth, core, family;
    __uint128_t waiting;
    std::vector<int> raw;
};
class Queue64 {
    std::mutex guard;
    std::condition_variable signal;
    std::deque<Prefix64> work;
    size_t waitingLimit;
    std::atomic<size_t> waitingCount{0};
    size_t active=0;
    bool sealed=false;
public:
    std::atomic<bool> failed{false};
    uint64_t posted=0,taken=0,finished=0,peak=0;
    explicit Queue64(size_t n):waitingLimit(n*4) {}
    bool capacity() const {return waitingCount.load(std::memory_order_relaxed)<waitingLimit;}
    bool offer(const int* raw,int d,int w,int girth,int core,int family,__uint128_t waiting){
        std::unique_lock<std::mutex> lock(guard);
        if(work.size()>=waitingLimit||failed.load())return false;
        work.push_back({d,w,girth,core,family,waiting,std::vector<int>(raw,raw+d*4)});
        ++posted;
        peak=std::max<uint64_t>(peak,work.size());
        waitingCount.store(work.size(),std::memory_order_relaxed);
        lock.unlock();
        signal.notify_one();
        return true;
    }
    void close(bool abort=false){
        std::lock_guard<std::mutex> lock(guard);
        sealed=true;
        if(abort)failed=true;
        signal.notify_all();
    }
    bool take(Prefix64& p){
        std::unique_lock<std::mutex> lock(guard);
        signal.wait(lock,[&]{return failed.load()||!work.empty()||(sealed&&!active);});
        if(work.empty()||failed.load())return false;
        p=std::move(work.front());
        work.pop_front();
        waitingCount.store(work.size(),std::memory_order_relaxed);
        ++taken;++active;
        return true;
    }
    void complete(){
        std::lock_guard<std::mutex> lock(guard);
        if(!active)throw std::logic_error("unbalanced worker queue");
        --active;++finished;
        if(!active&&sealed&&work.empty())signal.notify_all();
    }
};
