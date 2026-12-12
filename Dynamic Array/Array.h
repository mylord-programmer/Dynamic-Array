#ifndef DYNAMIC_ARRAY_ARRAY_H_
#define DYNAMIC_ARRAY_ARRAY_H_

#include <cassert>
#include <climits>
#include <cstddef>
#include <cstdlib>
#include <new>
#include <utility>

template <typename T>
class Array final {
 public:
  Array() : Array(8) {}

  explicit Array(int capacity)
      : data_(Allocate(capacity)), size_(0), capacity_(capacity) {}

  ~Array() {
    DestroyElements();
    std::free(data_);
  }

  // Глубокая копия: у нового массива свой блок памяти.
  Array(const Array& other)
      : Array(other.capacity_) {
    for (int i = 0; i < other.size_; ++i) {
      ::new (data_ + i) T(other.data_[i]);
      ++size_;
    }
  }

  // Перемещение массива: передаём владение буфером, а не его элементы.
  Array(Array&& other) noexcept
      : data_(other.data_), size_(other.size_), capacity_(other.capacity_) {
    other.data_ = nullptr;
    other.size_ = 0;
    other.capacity_ = 0;
  }

  /* Copy - and -swap: параметр создаётся копированием или перемещением.
  После обмена other уничтожит старый буфер текущего массива.*/
  Array& operator=(Array other) {
    Swap(other);
    return *this;
  }

  int insert(const T& value) {
    return insert(size_, value);
  }

  int insert(int index, const T& value) {
    assert(index >= 0 && index <= size_);

    // value может ссылаться на элемент этого же массива.
    // Сохраняем копию до расширения или сдвига элементов.
    T saved(value);
    if (size_ == capacity_) {
      Grow();
    }

    // Сдвигаем с конца: справа всегда есть место без живого объекта.
    for (int i = size_; i > index; --i) {
      ::new (data_ + i) T(std::move_if_noexcept(data_[i - 1]));
      data_[i - 1].~T();
    }

    // В освободившейся ячейке создаём новый объект.
    ::new (data_ + index) T(std::move_if_noexcept(saved));
    ++size_;
    return index;
  }

  void remove(int index) {
    assert(index >= 0 && index < size_);
    data_[index].~T();

    // Сдвигаем влево: после каждого переноса уничтожаем источник.
    for (int i = index; i < size_ - 1; ++i) {
      ::new (data_ + i) T(std::move_if_noexcept(data_[i + 1]));
      data_[i + 1].~T();
    }
    --size_;  // Ёмкость и выделенный блок не меняются.
  }

  const T& operator[](int index) const {
    assert(index >= 0 && index < size_);
    return data_[index];
  }

  T& operator[](int index) {
    assert(index >= 0 && index < size_);
    return data_[index];
  }

  int size() const {
    return size_;
  }

  // step_ задаёт направление: 1 вперёд, -1 назад.
  // После изменения структуры массива старые итераторы не используем.
  class Iterator {
   public:
    const T& get() const {
      assert(hasNext());
      return array_[index_];
    }

    void set(const T& value) {
      assert(hasNext());
      array_[index_] = value;  // Здесь объект уже существует.
    }

    void next() {
      assert(hasNext());
      index_ += step_;
    }

    // проверяем, есть ли текущий элемент.
    // Иначе цикл с hasNext() пропустил бы последний элемент.
    bool hasNext() const {
      return index_ >= 0 && index_ < array_.size();
    }

   private:
    friend class Array;

    Iterator(Array& array, int index, int step)
        : array_(array), index_(index), step_(step) {}

    Array& array_;
    int index_;
    int step_;
  };

  class ConstIterator {
   public:
    const T& get() const {
      assert(hasNext());
      return array_[index_];
    }

    void next() {
      assert(hasNext());
      index_ += step_;
    }

    bool hasNext() const {
      return index_ >= 0 && index_ < array_.size();
    }

   private:
    friend class Array;

    ConstIterator(const Array& array, int index, int step)
        : array_(array), index_(index), step_(step) {}

    const Array& array_;
    int index_;
    int step_;
  };

  Iterator iterator() {
    return Iterator(*this, 0, 1);
  }

  ConstIterator iterator() const {
    return ConstIterator(*this, 0, 1);
  }

  Iterator reverseIterator() {
    return Iterator(*this, size_ - 1, -1);
  }

  ConstIterator reverseIterator() const {
    return ConstIterator(*this, size_ - 1, -1);
  }

 private:
  // malloc подходит для типов с обычным выравниванием.
  static_assert(alignof(T) <= alignof(std::max_align_t),
                "Over-aligned types are not supported");

  static T* Allocate(int capacity) {
    if (capacity < 0 || static_cast<std::size_t>(capacity) >
                            static_cast<std::size_t>(-1) / sizeof(T)) {
      std::abort();
    }
    if (capacity == 0) {
      return nullptr;
    }

    // Выделяем байты, но пока не создаём объекты T.
    T* data = static_cast<T*>(std::malloc(sizeof(T) * capacity));
    if (data == nullptr) {
      std::abort();
    }
    return data;
  }

  void DestroyElements() {
    for (int i = 0; i < size_; ++i) {
      data_[i].~T();
    }
  }

  void Grow() {
    if (capacity_ > INT_MAX / 2) {
      std::abort();
    }
    // Учитываем нулевую ёмкость, например после перемещения массива.
    int new_capacity = capacity_ == 0 ? 1 : capacity_ * 2;
    T* new_data = Allocate(new_capacity);

    // move_if_noexcept выбирает перемещение, если оно noexcept,
    // или копирование, когда оно доступно и move может бросить исключение.
    for (int i = 0; i < size_; ++i) {
      ::new (new_data + i) T(std::move_if_noexcept(data_[i]));
      data_[i].~T();
    }
    std::free(data_);
    data_ = new_data;
    capacity_ = new_capacity;
  }

  void Swap(Array& other) noexcept {
    // Обмениваем только три поля, сами элементы не копируются.
    T* old_data = data_;
    int old_size = size_;
    int old_capacity = capacity_;

    data_ = other.data_;
    size_ = other.size_;
    capacity_ = other.capacity_;

    other.data_ = old_data;
    other.size_ = old_size;
    other.capacity_ = old_capacity;
  }

  T* data_;
  int size_;      // Количество живых объектов.
  int capacity_;  // Количество мест в выделенном блоке.
};

#endif  
