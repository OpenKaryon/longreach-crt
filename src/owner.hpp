// SPDX-License-Identifier: MIT
#pragma once

// Only adopt valid or null handles. Explicit release transfers ownership.
namespace {
template<class T, auto close>
class Owner final {
    T* pointer;
public:
    explicit Owner(T* value) noexcept : pointer(value) {}
    Owner(const Owner&) = delete;
    Owner& operator=(const Owner&) = delete;

    ~Owner() noexcept {
        if (pointer)
            close(pointer);
    }

    [[nodiscard]] T* get() const noexcept { return pointer; }
    [[nodiscard]] T* release() noexcept {
        T* value = pointer;
        pointer = nullptr;
        return value;
    }
};
}
