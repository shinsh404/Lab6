# ОТЧЁТ

**по лабораторной работе № 6 по курсу «Алгоритмизация и программирование»**

**Тема работы:** Изучение «умных» указателей.

**Вариант:** № 11 (задание общее для всех вариантов).

**Выполнил:** студент группы ИУ8-14/6, Калявкин Родион Алексеевич  
**Проверил:** преподаватель Барыкин Дмитрий Васильевич

Москва, МГТУ — 2026

---

## 1. ЦЕЛЬ РАБОТЫ

Изучение управления динамической памятью с помощью умных указателей, семантики копирования и перемещения, а также шаблонов с переменным числом параметров.

## 2. УСЛОВИЕ ЗАДАЧИ

**Часть 1.** Реализовать шаблон `MyUnique` по аналогии с `std::unique_ptr`. Запретить копирование, разрешить перемещение; реализовать конструктор, деструктор, операторы присваивания, методы `get`, `operator*` и `operator->`. Создать функцию `Make_MyUnique` с переменным числом параметров и продемонстрировать работу с собственным классом.

**Часть 2.** Аналогично реализовать шаблон `MyShared` по аналогии с `std::shared_ptr`, разрешающий копирование, и функцию `Make_MyShared`. Продемонстрировать все предусмотренные операции.

## 3. ОПИСАНИЕ РЕАЛИЗАЦИИ

Класс `MyUnique<T>` хранит один сырой указатель `p`. При уничтожении объекта вызывается `delete p`. При перемещении указатель передается новому владельцу, а у предыдущего обнуляется. Копирующий конструктор и копирующий оператор присваивания удалены с помощью `= delete`.

Класс `MyShared<T>` хранит сырой указатель и указатель на общий счетчик владельцев. При копировании счетчик увеличивается, при уничтожении или замене указателя уменьшается. Когда счетчик становится равным нулю, удаляются объект и счетчик. При перемещении счетчик не увеличивается. Учебная реализация предназначена для использования в одном потоке и не воспроизводит все возможности стандартных умных указателей.

Функции `Make_MyUnique` и `Make_MyShared` принимают произвольное число аргументов. С помощью `std::forward` они передают их конструктору объекта.

Для демонстрации создан класс `MyPoint`, содержащий две координаты. Конструктор и деструктор выводят сообщения о создании и удалении точки.

## 4. ТЕКСТ ПРОГРАММЫ С КОММЕНТАРИЯМИ

### 4.1. Файл `myunique.h`

```cpp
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
```

### 4.2. Файл `myshared.h`

```cpp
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
```

### 4.3. Файл `main.cpp`

```cpp
#include <iostream>
#include <type_traits>
#include <utility>
#ifdef _WIN32
#include <windows.h>
#endif
#include "myunique.h"
#include "myshared.h"

using namespace std;

class MyPoint {
private:
    int x, y;

public:
    MyPoint(int x, int y) : x(x), y(y) {
        cout << "Создана точка (" << x << ", " << y << ")" << endl;
    }

    void print() const {
        cout << "(" << x << ", " << y << ")" << endl;
    }

    ~MyPoint() {
        cout << "Удалена точка (" << x << ", " << y << ")" << endl;
    }
};

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    // Проверяем запрет копирования на этапе компиляции
    static_assert(!is_copy_constructible<MyUnique<int>>::value, "Copy forbidden");
    static_assert(!is_copy_assignable<MyUnique<int>>::value, "Copy forbidden");

    cout << "Часть 1. MyUnique" << endl;
    {
        MyUnique<int> number(new int(10));
        cout << "Значение через get: " << *number.get() << endl;
        cout << "Значение через *: " << *number << endl;

        auto p1 = Make_MyUnique<MyPoint>(5, 10);
        p1->print();
        (*p1).print();

        MyUnique<MyPoint> p2(move(p1));
        cout << "p1 после перемещения пуст: " << boolalpha
             << (p1.get() == nullptr) << endl;

        auto p3 = Make_MyUnique<MyPoint>(1, 2);
        p3 = move(p2);
        cout << "p2 после присваивания пуст: " << (p2.get() == nullptr) << endl;
        p3->print();
    }

    cout << endl << "Часть 2. MyShared" << endl;
    {
        MyShared<int> number(new int(20));
        cout << "Значение через get: " << *number.get() << endl;
        cout << "Значение через *: " << *number << endl;

        auto p1 = Make_MyShared<MyPoint>(3, 4);
        cout << "Владельцев: " << p1.use_count() << endl;
        p1->print();
        (*p1).print();

        {
            MyShared<MyPoint> p2(p1);
            cout << "После копирования: " << p1.use_count() << endl;

            auto p3 = Make_MyShared<MyPoint>(7, 8);
            p3 = p1;
            cout << "После копирующего присваивания: " << p1.use_count() << endl;

            MyShared<MyPoint> p4(move(p2));
            cout << "После перемещения: " << p4.use_count() << endl;
            cout << "p2 пуст: " << (p2.get() == nullptr) << endl;

            MyShared<MyPoint> p5;
            p5 = move(p3);
            cout << "После перемещающего присваивания: " << p5.use_count() << endl;
            cout << "p3 пуст: " << (p3.get() == nullptr) << endl;
            p5->print();
        }

        cout << "После выхода из блока: " << p1.use_count() << endl;
        p1->print();
    }
    cout << "Работа завершена." << endl;
    return 0;
}
```

## 5. КОНТРОЛЬНЫЙ ПРИМЕР И РЕЗУЛЬТАТЫ РАБОТЫ

Результат фактического запуска:

```text
Часть 1. MyUnique
Значение через get: 10
Значение через *: 10
Создана точка (5, 10)
(5, 10)
(5, 10)
p1 после перемещения пуст: true
Создана точка (1, 2)
Удалена точка (1, 2)
p2 после присваивания пуст: true
(5, 10)
Удалена точка (5, 10)

Часть 2. MyShared
Значение через get: 20
Значение через *: 20
Создана точка (3, 4)
Владельцев: 1
(3, 4)
(3, 4)
После копирования: 2
Создана точка (7, 8)
Удалена точка (7, 8)
После копирующего присваивания: 3
После перемещения: 3
p2 пуст: true
После перемещающего присваивания: 3
p3 пуст: true
(3, 4)
После выхода из блока: 1
(3, 4)
Удалена точка (3, 4)
Работа завершена.
```

При перемещении исходные указатели становятся пустыми. Запрет копирования проверяется при компиляции с помощью `static_assert`. Для общего указателя счетчик изменяется от 1 до 3, при перемещении остается прежним, после выхода из внутреннего блока равен 1. Каждая созданная точка удаляется один раз.

## 6. ВЫВОД

В ходе работы реализованы учебные аналоги уникального и разделяемого указателей. Освоены копирование, перемещение и автоматическое освобождение динамической памяти, а также передача аргументов через шаблоны с переменным числом параметров.

## 7. СБОРКА И ЗАПУСК ПРОГРАММЫ

Проект использует CMake и стандарт C++11. В CLion необходимо открыть папку проекта и запустить конфигурацию `Lab6_Variant11`.

Сборка из терминала:

```bash
cmake -S . -B build
cmake --build build
```

Программа выводит результаты в консоль. Пример вывода сохранен в файле `output.txt`. Для перенаправления вывода в файл в Linux можно выполнить:

```bash
./build/Lab6_Variant11 > output.txt
```

## 8. СОСТАВ ПРОЕКТА

| Файл | Назначение |
|---|---|
| `main.cpp` | Основная программа |
| `myunique.h` | Реализация шаблона MyUnique |
| `myshared.h` | Реализация шаблона MyShared |
| `output.txt` | Пример результатов работы |
| `CMakeLists.txt` | Настройки сборки проекта |
| `README.md` | Отчет по лабораторной работе |
