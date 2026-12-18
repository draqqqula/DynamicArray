#include "pch.h"
#include <gtest/gtest.h>

#include <string>
#include <utility>

#include "DynamicArray.h"

namespace {

    // Тип без конструктора по умолчанию.
    struct NonDefaultElement {
        explicit NonDefaultElement(int value) : value(value) {}

        int value;
    };

    // Тип, который можно только копировать.
    // Операторы присваивания также отсутствуют.
    struct CopyOnly {
        explicit CopyOnly(int value) noexcept : value(value) {}

        CopyOnly(const CopyOnly&) = default;
        CopyOnly(CopyOnly&&) = delete;

        CopyOnly& operator=(const CopyOnly&) = delete;
        CopyOnly& operator=(CopyOnly&&) = delete;

        int value;
    };

    // Тип для проверки количества перемещений и копирований.
    struct MoveCounter {
        static inline int copies = 0;
        static inline int moves = 0;

        explicit MoveCounter(int value) noexcept : value(value) {}

        MoveCounter(const MoveCounter& other) noexcept
            : value(other.value) {
            ++copies;
        }

        MoveCounter(MoveCounter&& other) noexcept
            : value(other.value) {
            ++moves;
            other.value = -1;
        }

        int value;
    };

    // Тип для проверки времени жизни объектов.
    struct LifetimeTracked {
        static inline int constructions = 0;
        static inline int destructions = 0;
        static inline int alive = 0;

        int value;

        explicit LifetimeTracked(int value) noexcept : value(value) {
            ++constructions;
            ++alive;
        }

        LifetimeTracked(const LifetimeTracked& other) noexcept
            : value(other.value) {
            ++constructions;
            ++alive;
        }

        LifetimeTracked(LifetimeTracked&& other) noexcept
            : value(other.value) {
            ++constructions;
            ++alive;
            other.value = -1;
        }

        ~LifetimeTracked() noexcept {
            ++destructions;
            --alive;
        }
    };

} // namespace


// --------------------------------------------------
// Array construction
// --------------------------------------------------

TEST(ArrayConstruction, DefaultConstructorCreatesEmptyArray) {
    const Array<int> array;

    EXPECT_EQ(array.size(), 0);
}

TEST(ArrayConstruction, CustomCapacityConstructorCreatesEmptyArray) {
    const Array<int> array(32);

    EXPECT_EQ(array.size(), 0);
}

TEST(ArrayConstruction, SupportsNonDefaultConstructibleElements) {
    Array<NonDefaultElement> array(4);

    array.insert(NonDefaultElement(42));

    ASSERT_EQ(array.size(), 1);
    EXPECT_EQ(array[0].value, 42);
}

// После исправления Allocate(0):
// if (capacity == 0) return nullptr;
TEST(ArrayConstruction, ZeroCapacityCanAcceptFirstElement) {
    Array<int> array(0);

    EXPECT_EQ(array.size(), 0);

    EXPECT_EQ(array.insert(42), 0);
    ASSERT_EQ(array.size(), 1);

    EXPECT_EQ(array[0], 42);
}


// --------------------------------------------------
// Insert
// --------------------------------------------------

TEST(ArrayInsertion, AppendElementsAndReturnCorrectIndices) {
    Array<int> array(4);

    EXPECT_EQ(array.insert(10), 0);
    EXPECT_EQ(array.insert(20), 1);
    EXPECT_EQ(array.insert(30), 2);

    ASSERT_EQ(array.size(), 3);

    EXPECT_EQ(array[0], 10);
    EXPECT_EQ(array[1], 20);
    EXPECT_EQ(array[2], 30);
}

TEST(ArrayInsertion, AppendCausesBufferGrowth) {
    Array<int> array(2);

    array.insert(10);
    array.insert(20);

    // Третий элемент требует увеличения буфера.
    EXPECT_EQ(array.insert(30), 2);

    ASSERT_EQ(array.size(), 3);

    EXPECT_EQ(array[0], 10);
    EXPECT_EQ(array[1], 20);
    EXPECT_EQ(array[2], 30);
}

TEST(ArrayInsertion, InsertAtBeginningMiddleAndEnd) {
    Array<int> array(4);

    array.insert(20);
    array.insert(40);

    EXPECT_EQ(array.insert(0, 10), 0);
    EXPECT_EQ(array.insert(2, 30), 2);
    EXPECT_EQ(array.insert(array.size(), 50), 4);

    ASSERT_EQ(array.size(), 5);

    EXPECT_EQ(array[0], 10);
    EXPECT_EQ(array[1], 20);
    EXPECT_EQ(array[2], 30);
    EXPECT_EQ(array[3], 40);
    EXPECT_EQ(array[4], 50);
}

TEST(ArrayInsertion, InsertFromSameArrayWithoutGrowth) {
    Array<std::string> array(4);

    array.insert("A");
    array.insert("B");

    array.insert(0, array[1]);

    ASSERT_EQ(array.size(), 3);

    EXPECT_EQ(array[0], "B");
    EXPECT_EQ(array[1], "A");
    EXPECT_EQ(array[2], "B");
}

TEST(ArrayInsertion, InsertFromSameArrayWithGrowth) {
    Array<std::string> array(2);

    array.insert("First long string");
    array.insert("Second long string");

    // Буфер заполнен. Вставка вызовет Grow().
    // Источник значения находится внутри этого же массива.
    array.insert(0, array[1]);

    ASSERT_EQ(array.size(), 3);

    EXPECT_EQ(array[0], "Second long string");
    EXPECT_EQ(array[1], "First long string");
    EXPECT_EQ(array[2], "Second long string");
}

TEST(ArrayInsertion, LongStringsSurviveRepeatedGrowth) {
    Array<std::string> array(1);

    for (int i = 0; i < 10; ++i) {
        std::string value(
            128,
            static_cast<char>('a' + i)
        );

        EXPECT_EQ(array.insert(value), i);
    }

    ASSERT_EQ(array.size(), 10);

    for (int i = 0; i < 10; ++i) {
        EXPECT_EQ(
            array[i],
            std::string(128, static_cast<char>('a' + i))
        );
    }
}

TEST(ArrayInsertion, SupportsCopyOnlyElements) {
    Array<CopyOnly> array(3);

    array.insert(CopyOnly(10));
    array.insert(CopyOnly(30));

    // Сдвиг внутри существующего буфера.
    array.insert(1, CopyOnly(20));

    EXPECT_EQ(array[0].value, 10);
    EXPECT_EQ(array[1].value, 20);
    EXPECT_EQ(array[2].value, 30);

    array.insert(CopyOnly(40));

    // Вставка из собственного массива с увеличением буфера.
    array.insert(0, array[2]);

    ASSERT_EQ(array.size(), 5);

    EXPECT_EQ(array[0].value, 30);
    EXPECT_EQ(array[1].value, 10);
    EXPECT_EQ(array[2].value, 20);
    EXPECT_EQ(array[3].value, 30);
    EXPECT_EQ(array[4].value, 40);
}


// --------------------------------------------------
// Remove
// --------------------------------------------------

TEST(ArrayRemoval, RemoveFromMiddle) {
    Array<int> array(4);

    array.insert(10);
    array.insert(20);
    array.insert(30);

    array.remove(1);

    ASSERT_EQ(array.size(), 2);

    EXPECT_EQ(array[0], 10);
    EXPECT_EQ(array[1], 30);
}

TEST(ArrayRemoval, RemoveFirstElement) {
    Array<int> array;

    array.insert(10);
    array.insert(20);
    array.insert(30);

    array.remove(0);

    ASSERT_EQ(array.size(), 2);

    EXPECT_EQ(array[0], 20);
    EXPECT_EQ(array[1], 30);
}

TEST(ArrayRemoval, RemoveLastElement) {
    Array<int> array;

    array.insert(10);
    array.insert(20);
    array.insert(30);

    array.remove(2);

    ASSERT_EQ(array.size(), 2);

    EXPECT_EQ(array[0], 10);
    EXPECT_EQ(array[1], 20);
}

TEST(ArrayRemoval, RemoveOnlyElement) {
    Array<int> array;

    array.insert(42);
    array.remove(0);

    EXPECT_EQ(array.size(), 0);
}

TEST(ArrayRemoval, RemoveSeveralElements) {
    Array<int> array;

    for (int i = 1; i <= 5; ++i) {
        array.insert(i);
    }

    array.remove(0);
    array.remove(1);
    array.remove(array.size() - 1);

    ASSERT_EQ(array.size(), 2);

    EXPECT_EQ(array[0], 2);
    EXPECT_EQ(array[1], 4);
}

TEST(ArrayRemoval, RemoveSupportsCopyOnlyElements) {
    Array<CopyOnly> array(3);

    array.insert(CopyOnly(10));
    array.insert(CopyOnly(20));
    array.insert(CopyOnly(30));

    array.remove(0);

    ASSERT_EQ(array.size(), 2);

    EXPECT_EQ(array[0].value, 20);
    EXPECT_EQ(array[1].value, 30);

    array.remove(array.size() - 1);

    ASSERT_EQ(array.size(), 1);
    EXPECT_EQ(array[0].value, 20);
}


// --------------------------------------------------
// Copying
// --------------------------------------------------

TEST(ArrayCopy, CopyConstructorCreatesIndependentArray) {
    Array<std::string> original;

    original.insert("First long string");
    original.insert("Second long string");

    Array<std::string> copy(original);

    ASSERT_EQ(copy.size(), 2);

    EXPECT_EQ(copy[0], "First long string");
    EXPECT_EQ(copy[1], "Second long string");

    // Изменение копии не должно менять оригинал.
    copy[0] = "Changed";

    EXPECT_EQ(original[0], "First long string");
    EXPECT_EQ(copy[0], "Changed");
}

TEST(ArrayCopy, CopyAssignmentReplacesExistingElements) {
    Array<std::string> original;

    original.insert("Hello");
    original.insert("World");

    Array<std::string> copy;

    copy.insert("Old value");

    copy = original;

    ASSERT_EQ(copy.size(), 2);

    EXPECT_EQ(copy[0], "Hello");
    EXPECT_EQ(copy[1], "World");

    copy[0] = "Changed";

    EXPECT_EQ(original[0], "Hello");
}

TEST(ArrayCopy, SelfCopyAssignment) {
    Array<int> array;

    array.insert(10);
    array.insert(20);
    array.insert(30);

    array = array;

    ASSERT_EQ(array.size(), 3);

    EXPECT_EQ(array[0], 10);
    EXPECT_EQ(array[1], 20);
    EXPECT_EQ(array[2], 30);
}

TEST(ArrayCopy, CopyEmptyArray) {
    Array<int> original(0);

    Array<int> copy(original);

    EXPECT_EQ(copy.size(), 0);
}


// --------------------------------------------------
// Moving
// --------------------------------------------------

TEST(ArrayMove, MoveConstructorTransfersBuffer) {
    Array<std::string> original;

    original.insert("First long string");
    original.insert("Second long string");

    const std::string* originalAddress = &original[0];

    Array<std::string> moved(std::move(original));

    ASSERT_EQ(moved.size(), 2);

    EXPECT_EQ(&moved[0], originalAddress);

    EXPECT_EQ(moved[0], "First long string");
    EXPECT_EQ(moved[1], "Second long string");

    EXPECT_EQ(original.size(), 0);
}

TEST(ArrayMove, MovedFromArrayCanBeUsedAgain) {
    Array<int> original;

    original.insert(10);
    original.insert(20);

    Array<int> moved(std::move(original));

    EXPECT_EQ(original.size(), 0);

    original.insert(100);

    ASSERT_EQ(original.size(), 1);
    EXPECT_EQ(original[0], 100);
}

TEST(ArrayMove, MoveAssignmentReplacesOldElements) {
    Array<std::string> original;

    original.insert("First long string");
    original.insert("Second long string");

    const std::string* originalAddress = &original[0];

    Array<std::string> destination;

    destination.insert("Old value");

    destination = std::move(original);

    ASSERT_EQ(destination.size(), 2);

    EXPECT_EQ(&destination[0], originalAddress);

    EXPECT_EQ(destination[0], "First long string");
    EXPECT_EQ(destination[1], "Second long string");

    EXPECT_EQ(original.size(), 0);
}

TEST(ArrayMove, SelfMoveAssignment) {
    Array<int> array;

    array.insert(42);
    array.insert(100);

    array = std::move(array);

    ASSERT_EQ(array.size(), 2);

    EXPECT_EQ(array[0], 42);
    EXPECT_EQ(array[1], 100);
}


// --------------------------------------------------
// Move semantics
// --------------------------------------------------

TEST(ArrayMoveSemantics, GrowthUsesMoveConstructorWhenPossible) {
    MoveCounter::copies = 0;
    MoveCounter::moves = 0;

    Array<MoveCounter> array(4);

    for (int i = 0; i < 4; ++i) {
        MoveCounter value(i);
        array.insert(value);
    }

    // Не учитываем операции первоначального заполнения.
    MoveCounter::copies = 0;
    MoveCounter::moves = 0;

    MoveCounter fifth(4);

    // Рост буфера: перемещение четырёх существующих элементов.
    // Дополнительно копируется value_copy и перемещается
    // новый вставляемый элемент.
    array.insert(fifth);

    EXPECT_EQ(MoveCounter::copies, 1);
    EXPECT_EQ(MoveCounter::moves, 5);

    ASSERT_EQ(array.size(), 5);

    for (int i = 0; i < 5; ++i) {
        EXPECT_EQ(array[i].value, i);
    }
}


// --------------------------------------------------
// Object lifetime
// --------------------------------------------------

TEST(ArrayLifetime, AllObjectsAreDestroyedExactlyOnce) {
    LifetimeTracked::constructions = 0;
    LifetimeTracked::destructions = 0;
    LifetimeTracked::alive = 0;

    {
        Array<LifetimeTracked> array(1);

        {
            LifetimeTracked first(10);
            array.insert(first);
        }

        EXPECT_EQ(LifetimeTracked::alive, 1);

        {
            LifetimeTracked second(20);
            array.insert(second);
        }

        EXPECT_EQ(LifetimeTracked::alive, 2);

        {
            LifetimeTracked middle(15);
            array.insert(1, middle);
        }

        EXPECT_EQ(LifetimeTracked::alive, 3);

        array.remove(1);

        EXPECT_EQ(LifetimeTracked::alive, 2);

        {
            Array<LifetimeTracked> copy(array);

            EXPECT_EQ(LifetimeTracked::alive, 4);
        }

        EXPECT_EQ(LifetimeTracked::alive, 2);
    }

    EXPECT_EQ(LifetimeTracked::alive, 0);

    EXPECT_EQ(
        LifetimeTracked::constructions,
        LifetimeTracked::destructions
    );
}
