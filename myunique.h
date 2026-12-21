#ifndef MYUNIQUE_H
#define MYUNIQUE_H

#include <utility>

// Указатель с единственным владельцем объекта
template<class T>
class MyUnique {
private:
    T* p;

public:
    explicit MyUnique(T* p = nullptr) : p(p) {}

    ~MyUnique() {
        delete p;
    }

    // Копирование запрещено
    MyUnique(const MyUnique&) = delete;
    MyUnique& operator=(const MyUnique&) = delete;

    // Передаем владение объектом
    MyUnique(MyUnique&& other) noexcept : p(other.p) {
        other.p = nullptr;
    }

    MyUnique& operator=(MyUnique&& other) noexcept {
        if (this != &other) {
            delete p;
            p = other.p;
            other.p = nullptr;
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
};

// Создаем объект с параметрами его конструктора
template<class T, class... Args>
MyUnique<T> Make_MyUnique(Args&&... args) {
    return MyUnique<T>(new T(std::forward<Args>(args)...));
}

#endif
