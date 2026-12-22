// Host implementation of os.h: threads, mutexes and condition variables from the C++ library.
// Priorities are accepted but not used (the host scheduler decides); that is a known limit.
#include "os.h"
#include "os_host.h"

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstring>
#include <deque>
#include <mutex>
#include <thread>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#include <timeapi.h>
#pragma comment(lib, "winmm.lib")
// The default Windows timer ticks every ~15 ms. At 50x speed that is most of a simulated
// second, so ask for 1 ms.
static const bool g_timer_set = (timeBeginPeriod(1), true);
#endif

using clk = std::chrono::steady_clock;

static std::atomic<double> g_speed{1.0};
static const clk::time_point g_start = clk::now();

extern "C" void os_host_set_speed(double s) { g_speed = s > 0 ? s : 1.0; }
extern "C" double os_host_speed(void) { return g_speed; }

// A wait of `ms` simulated milliseconds is ms/speed of real time.
static std::chrono::microseconds real_us(uint32_t ms) {
    return std::chrono::microseconds((long long)(ms * 1000.0 / g_speed));
}

extern "C" uint32_t os_now_ms(void) {
    double real_ms = std::chrono::duration<double, std::milli>(clk::now() - g_start).count();
    return (uint32_t)(real_ms * g_speed);
}

extern "C" void os_delay_ms(uint32_t ms) {
    auto wait = real_us(ms);
    if (wait < std::chrono::microseconds(1500)) {
        // too short for a reliable sleep: give the CPU away until the time is up
        auto end = clk::now() + wait;
        while (clk::now() < end) std::this_thread::yield();
    } else {
        std::this_thread::sleep_for(wait);
    }
}

// ---- queue ------------------------------------------------------------------
struct os_queue {
    size_t item_size, length;
    std::deque<std::vector<uint8_t>> items;
    std::mutex m;
    std::condition_variable not_empty, not_full;
};

extern "C" os_queue_t *os_queue_create(size_t item_size, size_t length) {
    auto *q = new os_queue();
    q->item_size = item_size;
    q->length = length;
    return q;
}

static void push(os_queue_t *q, const void *item) {
    const uint8_t *p = (const uint8_t *)item;
    q->items.emplace_back(p, p + q->item_size);
    q->not_empty.notify_one();
}

extern "C" bool os_queue_send(os_queue_t *q, const void *item, uint32_t timeout_ms) {
    std::unique_lock<std::mutex> lk(q->m);
    auto has_room = [&] { return q->items.size() < q->length; };
    if (!has_room()) {
        if (timeout_ms == OS_NO_WAIT) return false;
        if (timeout_ms == OS_WAIT_FOREVER) q->not_full.wait(lk, has_room);
        else if (!q->not_full.wait_for(lk, real_us(timeout_ms), has_room)) return false;
    }
    push(q, item);
    return true;
}

extern "C" bool os_queue_send_drop_oldest(os_queue_t *q, const void *item) {
    std::lock_guard<std::mutex> lk(q->m);
    bool dropped = false;
    if (q->items.size() >= q->length) { q->items.pop_front(); dropped = true; }
    push(q, item);
    return dropped;
}

extern "C" void os_queue_overwrite(os_queue_t *q, const void *item) {
    std::lock_guard<std::mutex> lk(q->m);
    q->items.clear();
    push(q, item);
}

extern "C" bool os_queue_recv(os_queue_t *q, void *item, uint32_t timeout_ms) {
    std::unique_lock<std::mutex> lk(q->m);
    auto has_item = [&] { return !q->items.empty(); };
    if (!has_item()) {
        if (timeout_ms == OS_NO_WAIT) return false;
        if (timeout_ms == OS_WAIT_FOREVER) q->not_empty.wait(lk, has_item);
        else if (!q->not_empty.wait_for(lk, real_us(timeout_ms), has_item)) return false;
    }
    std::memcpy(item, q->items.front().data(), q->item_size);
    q->items.pop_front();
    q->not_full.notify_one();
    return true;
}

extern "C" bool os_queue_peek(os_queue_t *q, void *item) {
    std::lock_guard<std::mutex> lk(q->m);
    if (q->items.empty()) return false;
    std::memcpy(item, q->items.front().data(), q->item_size);
    return true;
}

// ---- mutex ------------------------------------------------------------------
struct os_mutex { std::timed_mutex m; };

extern "C" os_mutex_t *os_mutex_create(void) { return new os_mutex(); }

extern "C" bool os_mutex_lock(os_mutex_t *m, uint32_t timeout_ms) {
    if (timeout_ms == OS_WAIT_FOREVER) { m->m.lock(); return true; }
    if (timeout_ms == OS_NO_WAIT) return m->m.try_lock();
    return m->m.try_lock_for(real_us(timeout_ms));
}

extern "C" void os_mutex_unlock(os_mutex_t *m) { m->m.unlock(); }

// ---- event bits -------------------------------------------------------------
struct os_events { std::mutex m; uint32_t bits = 0; };

extern "C" os_events_t *os_events_create(void) { return new os_events(); }

extern "C" void os_events_set(os_events_t *e, uint32_t bits) {
    std::lock_guard<std::mutex> lk(e->m);
    e->bits |= bits;
}

extern "C" uint32_t os_events_take(os_events_t *e) {
    std::lock_guard<std::mutex> lk(e->m);
    uint32_t b = e->bits;
    e->bits = 0;
    return b;
}

// ---- tasks and notifications ---------------------------------------------------
struct os_task {
    std::mutex m;
    std::condition_variable cv;
    bool pending = false;
};

static thread_local os_task *t_self = nullptr;

extern "C" os_task_t *os_task_create(const char *, os_task_fn fn, void *arg, int, size_t) {
    auto *t = new os_task();
    std::thread([t, fn, arg] { t_self = t; fn(arg); }).detach();
    return t;
}

extern "C" void os_task_notify(os_task_t *t) {
    std::lock_guard<std::mutex> lk(t->m);
    t->pending = true;
    t->cv.notify_one();
}

extern "C" bool os_task_notify_wait(uint32_t timeout_ms) {
    if (!t_self) return false;
    std::unique_lock<std::mutex> lk(t_self->m);
    auto got = [&] { return t_self->pending; };
    if (!got()) {
        if (timeout_ms == OS_NO_WAIT) return false;
        if (timeout_ms == OS_WAIT_FOREVER) t_self->cv.wait(lk, got);
        else if (!t_self->cv.wait_for(lk, real_us(timeout_ms), got)) return false;
    }
    t_self->pending = false;
    return true;
}

// ---- atomics ----------------------------------------------------------------
extern "C" uint32_t os_atomic_inc(volatile uint32_t *v) {
    return std::atomic_ref<uint32_t>(*const_cast<uint32_t *>(v)).fetch_add(1) + 1;
}
