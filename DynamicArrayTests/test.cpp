#include "pch.h"
#include "../Dynamic Array/Array.h"
#include <gtest/gtest.h>
#include <string>
#include <utility>

TEST(ArrayTest, DefaultAndZeroCapacity) {
    Array<int> a;
    EXPECT_EQ(a.size(), 0);
    for (int i = 0; i < 20; ++i) {
        EXPECT_EQ(a.insert(i), i);
    }
    ASSERT_EQ(a.size(), 20);
    for (int i = 0; i < a.size(); ++i) {
        EXPECT_EQ(a[i], i);
    }
    Array<int> empty(0);
    empty.insert(42);
    EXPECT_EQ(empty[0], 42);
}

TEST(ArrayTest, StringGrowth) {
    // Длинные строки обычно хранят свои символы в динамической памяти.
    Array<std::string> a(2);
    const std::string first(100, 'a');
    const std::string second(100, 'b');
    const std::string third(100, 'c');
    a.insert(first);
    a.insert(second);
    a.insert(third);  // Третья вставка точно вызывает Grow().
    ASSERT_EQ(a.size(), 3);
    EXPECT_EQ(a[0], first);
    EXPECT_EQ(a[1], second);
    EXPECT_EQ(a[2], third);
}

TEST(ArrayTest, InsertAndRemoveAtDifferentPositions) {
    Array<std::string> a(8);
    a.insert("B");
    a.insert(0, "A");
    a.insert(1, "X");
    a.insert(a.size(), "C");
    ASSERT_EQ(a.size(), 4);
    EXPECT_EQ(a[0], "A");
    EXPECT_EQ(a[1], "X");
    EXPECT_EQ(a[2], "B");
    EXPECT_EQ(a[3], "C");

    a.remove(1);
    ASSERT_EQ(a.size(), 3);
    EXPECT_EQ(a[0], "A");
    EXPECT_EQ(a[1], "B");
    EXPECT_EQ(a[2], "C");
    a.remove(0);
    EXPECT_EQ(a[0], "B");
    a.remove(a.size() - 1);
    ASSERT_EQ(a.size(), 1);
    EXPECT_EQ(a[0], "B");
    a.remove(0);
    EXPECT_EQ(a.size(), 0);
    a.insert("again");
    EXPECT_EQ(a[0], "again");
}

TEST(ArrayTest, InsertOwnElement) {
    Array<std::string> a(2);
    a.insert(std::string(100, 'a'));
    a.insert(std::string(100, 'b'));
    // Ссылка на элемент массива не должна испортиться при росте.
    a.insert(0, a[1]);
    ASSERT_EQ(a.size(), 3);
    EXPECT_EQ(a[0], std::string(100, 'b'));
    EXPECT_EQ(a[1], std::string(100, 'a'));
    EXPECT_EQ(a[2], std::string(100, 'b'));
    // Здесь рост уже не нужен, но сдвиг всё равно важен.
    a.insert(0, a[1]);
    ASSERT_EQ(a.size(), 4);
    EXPECT_EQ(a[0], std::string(100, 'a'));
    EXPECT_EQ(a[1], std::string(100, 'b'));
    EXPECT_EQ(a[2], std::string(100, 'a'));
    EXPECT_EQ(a[3], std::string(100, 'b'));
}

TEST(ArrayTest, DeepCopyAndAssignment) {
    Array<std::string> a;
    a.insert(std::string(100, 'a'));
    a.insert("second");
    Array<std::string> b(a);
    b[0] = "changed";
    EXPECT_EQ(a[0], std::string(100, 'a'));
    EXPECT_EQ(b[0], "changed");

    Array<std::string> c;
    c.insert("old");
    c = a;
    ASSERT_EQ(c.size(), 2);
    EXPECT_EQ(c[0], a[0]);
    EXPECT_EQ(c[1], "second");
    c[1] = "other";
    EXPECT_EQ(a[1], "second");
    const auto& same = a;
    a = same;
    EXPECT_EQ(a.size(), 2);
    EXPECT_EQ(a[0], std::string(100, 'a'));
}

TEST(ArrayTest, MoveAndReuse) {
    Array<std::string> a(2);
    a.insert("hello");
    const std::string* old_address = &a[0];
    Array<std::string> b(std::move(a));
    EXPECT_EQ(a.size(), 0);
    ASSERT_EQ(b.size(), 1);
    EXPECT_EQ(&b[0], old_address);
    EXPECT_EQ(b[0], "hello");
    a.insert("new");
    EXPECT_EQ(a[0], "new");
    Array<std::string> c;
    c.insert("old");
    c = std::move(b);
    EXPECT_EQ(b.size(), 0);
    ASSERT_EQ(c.size(), 1);
    EXPECT_EQ(&c[0], old_address);
    EXPECT_EQ(c[0], "hello");
}

TEST(ArrayTest, Iterators) {
    Array<int> a(3);
    EXPECT_FALSE(a.iterator().hasNext());
    EXPECT_FALSE(a.reverseIterator().hasNext());
    a.insert(1);
    auto single = a.iterator();
    ASSERT_TRUE(single.hasNext());
    EXPECT_EQ(single.get(), 1);
    single.next();
    EXPECT_FALSE(single.hasNext());
    a.insert(2);
    a.insert(3);
    int count = 0;
    for (auto it = a.iterator(); it.hasNext(); it.next()) {
        EXPECT_EQ(it.get(), count + 1);
        it.set(it.get() * 2);
        ++count;
    }
    EXPECT_EQ(count, 3);
    count = 0;
    for (auto it = a.reverseIterator(); it.hasNext(); it.next()) {
        EXPECT_EQ(it.get(), 6 - 2 * count);
        ++count;
    }
    EXPECT_EQ(count, 3);
    const Array<int>& read_only = a;
    count = 0;
    for (auto it = read_only.iterator(); it.hasNext(); it.next()) {
        EXPECT_EQ(it.get(), 2 * (++count));
    }
    EXPECT_EQ(count, 3);
    count = 0;
    for (auto it = read_only.reverseIterator(); it.hasNext(); it.next()) {
        EXPECT_EQ(it.get(), 6 - 2 * count);
        ++count;
    }
    EXPECT_EQ(count, 3);
    EXPECT_EQ(read_only[2], 6);
}

namespace {
    // Этот тип нельзя присваивать. Массив должен уметь сдвигать его
    // элементы конструкторами и корректно завершать время их жизни.
    struct Tracked {
        inline static int alive = 0;
        inline static int moves = 0;
        int value;

        explicit Tracked(int v) : value(v) { ++alive; }
        Tracked(const Tracked& other) : value(other.value) { ++alive; }
        Tracked(Tracked&& other) noexcept : value(other.value) {
            ++alive;
            ++moves;
        }
        Tracked& operator=(const Tracked&) = delete;
        Tracked& operator=(Tracked&&) = delete;
        ~Tracked() { --alive; }
    };

    struct CopyOnly {
        int value;
        explicit CopyOnly(int v) : value(v) {}
        CopyOnly(const CopyOnly&) = default;
        CopyOnly(CopyOnly&&) = delete;
    };
}  // namespace

TEST(ArrayTest, LifetimeAndMoveConstruction) {
    ASSERT_EQ(Tracked::alive, 0);
    Tracked::moves = 0;
    {
        Array<Tracked> a(2);
        EXPECT_EQ(Tracked::alive, 0);  // malloc не вызвал конструкторы.
        a.insert(Tracked(10));
        a.insert(Tracked(20));
        int moves_before = Tracked::moves;
        a.insert(1, Tracked(30));
        EXPECT_GT(Tracked::moves - moves_before, 1);
        ASSERT_EQ(Tracked::alive, 3);
        EXPECT_EQ(a[0].value, 10);
        EXPECT_EQ(a[1].value, 30);
        EXPECT_EQ(a[2].value, 20);
        a.remove(0);
        EXPECT_EQ(Tracked::alive, 2);
        EXPECT_EQ(a[0].value, 30);
        EXPECT_EQ(a[1].value, 20);
    }
    EXPECT_EQ(Tracked::alive, 0);
}

TEST(ArrayTest, CopyFallback) {
    Array<CopyOnly> a(1);
    a.insert(CopyOnly(10));
    a.insert(0, CopyOnly(20));
    ASSERT_EQ(a.size(), 2);
    EXPECT_EQ(a[0].value, 20);
    EXPECT_EQ(a[1].value, 10);
    a.remove(0);
    EXPECT_EQ(a[0].value, 10);
}
