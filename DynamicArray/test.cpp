#include <gtest/gtest.h>
#include "pch.h"

#include <string>
#include <vector>
#include <utility>

#include "DynamicArray.h"


// --------------------------------------------------
// Тесты для int
// --------------------------------------------------

TEST(ArrayIntTest, InsertAtBeginningMiddleAndEnd)
{
    Array<int> array(2);

    // Вставка в конец
    EXPECT_EQ(array.insert(10), 0);

    // Вставка в начало
    EXPECT_EQ(array.insert(0, 5), 0);

    // Вставка в середину.
    // Здесь также происходит увеличение буфера.
    EXPECT_EQ(array.insert(1, 7), 1);

    // Вставка в конец
    EXPECT_EQ(array.insert(array.size(), 20), 3);

    EXPECT_EQ(array.size(), 4);

    EXPECT_EQ(array[0], 5);
    EXPECT_EQ(array[1], 7);
    EXPECT_EQ(array[2], 10);
    EXPECT_EQ(array[3], 20);
}


TEST(ArrayIntTest, RemoveFromBeginningMiddleAndEnd)
{
    Array<int> array(5);

    array.insert(10);
    array.insert(20);
    array.insert(30);
    array.insert(40);
    array.insert(50);

    // Удаление первого элемента
    array.remove(0);

    ASSERT_EQ(array.size(), 4);
    EXPECT_EQ(array[0], 20);
    EXPECT_EQ(array[1], 30);
    EXPECT_EQ(array[2], 40);
    EXPECT_EQ(array[3], 50);

    // Удаление элемента из середины
    array.remove(1);

    ASSERT_EQ(array.size(), 3);
    EXPECT_EQ(array[0], 20);
    EXPECT_EQ(array[1], 40);
    EXPECT_EQ(array[2], 50);

    // Удаление последнего элемента
    array.remove(array.size() - 1);

    ASSERT_EQ(array.size(), 2);
    EXPECT_EQ(array[0], 20);
    EXPECT_EQ(array[1], 40);
}


TEST(ArrayIntTest, GrowFromZeroCapacity)
{
    Array<int> array(0);

    EXPECT_EQ(array.size(), 0);

    // Проверяем увеличение буфера с нулевой ёмкости
    array.insert(42);

    ASSERT_EQ(array.size(), 1);
    EXPECT_EQ(array[0], 42);
}


// --------------------------------------------------
// Тесты для std::string
// --------------------------------------------------

TEST(ArrayStringTest, GrowPreservesStrings)
{
    // Начальная ёмкость равна 2.
    Array<std::string> array(2);

    array.insert("alpha");
    array.insert("gamma");

    ASSERT_EQ(array.size(), 2);

    // Буфер заполнен.
    // Вставка в середину должна вызвать Grow().
    // После роста должны сохраниться обе старые строки.
    array.insert(1, std::string("beta"));

    ASSERT_EQ(array.size(), 3);

    EXPECT_EQ(array[0], "alpha");
    EXPECT_EQ(array[1], "beta");
    EXPECT_EQ(array[2], "gamma");

    // Дозаполняем буфер до ёмкости 4.
    array.insert("delta");

    // Повторный рост буфера: 4 -> 8.
    array.insert("epsilon");

    // Проверяем все строки после двух увеличений буфера.
    ASSERT_EQ(array.size(), 5);

    EXPECT_EQ(array[0], "alpha");
    EXPECT_EQ(array[1], "beta");
    EXPECT_EQ(array[2], "gamma");
    EXPECT_EQ(array[3], "delta");
    EXPECT_EQ(array[4], "epsilon");
}


TEST(ArrayStringTest, RemoveStrings)
{
    Array<std::string> array;

    array.insert("first");
    array.insert("second");
    array.insert("third");
    array.insert("fourth");

    // Удаление первого элемента
    array.remove(0);

    ASSERT_EQ(array.size(), 3);
    EXPECT_EQ(array[0], "second");
    EXPECT_EQ(array[1], "third");
    EXPECT_EQ(array[2], "fourth");

    // Удаление элемента из середины
    array.remove(1);

    ASSERT_EQ(array.size(), 2);
    EXPECT_EQ(array[0], "second");
    EXPECT_EQ(array[1], "fourth");

    // Удаление последнего элемента
    array.remove(1);

    ASSERT_EQ(array.size(), 1);
    EXPECT_EQ(array[0], "second");
}


// --------------------------------------------------
// Копирование и перемещение
// --------------------------------------------------

TEST(ArrayStringTest, CopyConstructorAndAssignment)
{
    Array<std::string> original(2);

    original.insert("one");
    original.insert("two");
    original.insert("three");

    // Проверяем конструктор копирования
    Array<std::string> copy(original);

    ASSERT_EQ(copy.size(), 3);

    EXPECT_EQ(copy[0], "one");
    EXPECT_EQ(copy[1], "two");
    EXPECT_EQ(copy[2], "three");

    // Проверяем независимость копии от оригинала
    copy[0] = "changed";

    EXPECT_EQ(copy[0], "changed");
    EXPECT_EQ(original[0], "one");

    // Проверяем оператор присваивания
    Array<std::string> assigned(1);
    assigned.insert("old");

    assigned = original;

    ASSERT_EQ(assigned.size(), 3);

    EXPECT_EQ(assigned[0], "one");
    EXPECT_EQ(assigned[1], "two");
    EXPECT_EQ(assigned[2], "three");

    // Изменение присвоенного массива не должно
    // влиять на оригинал
    assigned[1] = "modified";

    EXPECT_EQ(assigned[1], "modified");
    EXPECT_EQ(original[1], "two");
}


TEST(ArrayStringTest, MoveConstructor)
{
    Array<std::string> original;

    original.insert("one");
    original.insert("two");

    Array<std::string> moved(std::move(original));

    ASSERT_EQ(moved.size(), 2);

    EXPECT_EQ(moved[0], "one");
    EXPECT_EQ(moved[1], "two");

    // После перемещения исходный массив пуст
    EXPECT_EQ(original.size(), 0);
}


// --------------------------------------------------
// Итераторы
// --------------------------------------------------

TEST(ArrayIntTest, ForwardIteratorVisitsEveryElement)
{
    Array<int> array;

    array.insert(1);
    array.insert(2);
    array.insert(3);

    auto iterator = array.iterator();

    // Проверяем метод set()
    iterator.set(10);

    std::vector<int> result;

    // Обход должен включать последний элемент
    while (iterator.canMove())
    {
        result.push_back(iterator.get());
        iterator.next();
    }

    const std::vector<int> expected = { 10, 2, 3 };

    EXPECT_EQ(result, expected);
}


TEST(ArrayIntTest, ConstIteratorVisitsEveryElement)
{
    Array<int> array;

    array.insert(10);
    array.insert(20);
    array.insert(30);

    const Array<int>& constArray = array;

    auto iterator = constArray.iterator();

    std::vector<int> result;

    while (iterator.canMove())
    {
        result.push_back(iterator.get());
        iterator.next();
    }

    const std::vector<int> expected = { 10, 20, 30 };

    EXPECT_EQ(result, expected);
}


TEST(ArrayIntTest, ReverseIteratorVisitsEveryElement)
{
    Array<int> array;

    array.insert(10);
    array.insert(20);
    array.insert(30);

    auto iterator = array.reverseIterator();

    std::vector<int> result;

    while (iterator.canMove())
    {
        result.push_back(iterator.get());
        iterator.next();
    }

    const std::vector<int> expected = { 30, 20, 10 };

    EXPECT_EQ(result, expected);
}


TEST(ArrayIntTest, ConstReverseIteratorVisitsEveryElement)
{
    Array<int> array;

    array.insert(10);
    array.insert(20);
    array.insert(30);

    const Array<int>& constArray = array;

    auto iterator = constArray.reverseIterator();

    std::vector<int> result;

    while (iterator.canMove())
    {
        result.push_back(iterator.get());
        iterator.next();
    }

    const std::vector<int> expected = { 30, 20, 10 };

    EXPECT_EQ(result, expected);
}


// --------------------------------------------------
// Проверка некорректных индексов
// --------------------------------------------------

TEST(ArrayIntTest, ThrowsOnInvalidIndexes)
{
    Array<int> array;

    EXPECT_THROW(array.insert(-1, 10), std::out_of_range);
    EXPECT_THROW(array.insert(1, 10), std::out_of_range);

    EXPECT_THROW(array.remove(0), std::out_of_range);

    EXPECT_THROW(array[0], std::out_of_range);
    EXPECT_THROW(array[-1], std::out_of_range);

    EXPECT_THROW((Array<int>(-1)), std::range_error);
}