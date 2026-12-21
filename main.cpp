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
