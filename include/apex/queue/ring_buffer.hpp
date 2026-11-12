#pragma once

#include <atomic>
#include <vector>
#include <cstddef>
#include <optional>
#include <new>

namespace apex::queue {

#if defined(__cpp_lib_hardware_interference_size)
    constexpr size_t CacheLineSize = std::hardware_destructive_interference_size;
#else
    constexpr size_t CacheLineSize = 64;
#endif

template <typename T, size_t Capacity = 65536>
class SpscRingBuffer {
    static_assert((Capacity & (Capacity - 1)) == 0, "Capacity must be a power of two");

public:
    SpscRingBuffer() : m_buffer(Capacity) {}

    ~SpscRingBuffer() = default;

    SpscRingBuffer(const SpscRingBuffer&) = delete;
    SpscRingBuffer& operator=(const SpscRingBuffer&) = delete;

    template <typename... Args>
    bool try_emplace(Args&&... args) noexcept {
        const size_t currentTail = m_tail.load(std::memory_order_relaxed);
        const size_t currentHead = m_headCached;

        if (currentTail - currentHead >= Capacity) {
            m_headCached = m_head.load(std::memory_order_acquire);
            if (currentTail - m_headCached >= Capacity) {
                return false; // Queue is full
            }
        }

        m_buffer[currentTail & BufferMask] = T(std::forward<Args>(args)...);
        m_tail.store(currentTail + 1, std::memory_order_release);
        return true;
    }

    bool try_push(const T& item) noexcept {
        return try_emplace(item);
    }

    bool try_push(T&& item) noexcept {
        return try_emplace(std::move(item));
    }

    [[nodiscard]] std::optional<T> try_pop() noexcept {
        const size_t currentHead = m_head.load(std::memory_order_relaxed);
        const size_t currentTail = m_tailCached;

        if (currentHead == currentTail) {
            m_tailCached = m_tail.load(std::memory_order_acquire);
            if (currentHead == m_tailCached) {
                return std::nullopt; // Queue is empty
            }
        }

        T item = std::move(m_buffer[currentHead & BufferMask]);
        m_head.store(currentHead + 1, std::memory_order_release);
        return item;
    }

    [[nodiscard]] bool empty() const noexcept {
        return m_head.load(std::memory_order_relaxed) == m_tail.load(std::memory_order_relaxed);
    }

    [[nodiscard]] size_t size() const noexcept {
        const size_t head = m_head.load(std::memory_order_relaxed);
        const size_t tail = m_tail.load(std::memory_order_relaxed);
        return (tail >= head) ? (tail - head) : 0;
    }

private:
    static constexpr size_t BufferMask = Capacity - 1;

    std::vector<T> m_buffer;

    // Cache-line aligned pointers to prevent false sharing between producer and consumer
    alignas(CacheLineSize) std::atomic<size_t> m_tail{0};
    alignas(CacheLineSize) size_t m_headCached{0};

    alignas(CacheLineSize) std::atomic<size_t> m_head{0};
    alignas(CacheLineSize) size_t m_tailCached{0};
};

} // namespace apex::queue
