#ifndef MYSHARED_H
#define MYSHARED_H

#include <utility>

// Указатель с общим счетчиком владельцев
template<class T>
class MyShared {
private:
    T* p;
    int* count;

    void release() {
        if (count != nullptr) {
            --(*count);
            if (*count == 0) {
                delete p;
                delete count;
            }
        }
        p = nullptr;
        count = nullptr;
    }

public:
    explicit MyShared(T* p = nullptr) : p(p), count(nullptr) {
        if (p != nullptr) {
            try {
                count = new int(1);
            } catch (...) {
                delete p;
                throw;
            }
        }
    }

    ~MyShared() {
        release();
    }

    // При копировании оба указателя владеют одним объектом
    MyShared(const MyShared& other) : p(other.p), count(other.count) {
        if (count != nullptr) {
            ++(*count);
        }
    }

    MyShared& operator=(const MyShared& other) {
        if (this != &other) {
            release();
            p = other.p;
            count = other.count;
            if (count != nullptr) {
                ++(*count);
            }
        }
        return *this;
    }

    // При перемещении количество владельцев не увеличивается
    MyShared(MyShared&& other) noexcept : p(other.p), count(other.count) {
        other.p = nullptr;
        other.count = nullptr;
    }

    MyShared& operator=(MyShared&& other) noexcept {
        if (this != &other) {
            release();
            p = other.p;
            count = other.count;
            other.p = nullptr;
            other.count = nullptr;
        }
        return *this;
    }

    T* get() const {
        return p;
    }

    T& operator*() {
        return *p;
    }

    T* operator->() {
        return p;
    }

    int use_count() const {
        return count == nullptr ? 0 : *count;
    }
};

template<class T, class... Args>
MyShared<T> Make_MyShared(Args&&... args) {
    return MyShared<T>(new T(std::forward<Args>(args)...));
}

#endif
