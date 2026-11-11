#pragma once

#include <vector>
#include <cstddef>
#include <stdexcept>
#include <new>

namespace apex::core {

template <typename T, size_t Capacity = 1'000'000>
class MemoryPool {
public:
    MemoryPool() {
        m_storage.resize(Capacity);
        m_freeList.reserve(Capacity);
        for (size_t i = Capacity; i > 0; --i) {
            m_freeList.push_back(&m_storage[i - 1]);
        }
    }

    ~MemoryPool() = default;

    MemoryPool(const MemoryPool&) = delete;
    MemoryPool& operator=(const MemoryPool&) = delete;
    MemoryPool(MemoryPool&&) noexcept = default;
    MemoryPool& operator=(MemoryPool&&) noexcept = default;

    template <typename... Args>
    [[nodiscard]] T* allocate(Args&&... args) {
        if (m_freeList.empty()) [[unlikely]] {
            throw std::bad_alloc();
        }
        T* ptr = m_freeList.back();
        m_freeList.pop_back();
        return ::new (static_cast<void*>(ptr)) T(std::forward<Args>(args)...);
    }

    void deallocate(T* ptr) noexcept {
        if (ptr == nullptr) [[unlikely]] return;
        ptr->~T();
        m_freeList.push_back(ptr);
    }

    [[nodiscard]] size_t available() const noexcept {
        return m_freeList.size();
    }

    [[nodiscard]] size_t capacity() const noexcept {
        return Capacity;
    }

private:
    std::vector<T> m_storage;
    std::vector<T*> m_freeList;
};

} // namespace apex::core
