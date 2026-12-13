#ifndef DYNARRAY_HPP
#define DYNARRAY_HPP

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <memory>
#include <ostream>
#include <stdexcept>
#include <type_traits>
#include <utility>

template <typename T>
class Dynarray {
  static_assert(!std::is_reference_v<T>,
                "Dynarray cannot store reference types");
  static_assert(!std::is_const_v<T> && !std::is_volatile_v<T>,
                "Dynarray cannot store const- or volatile-qualified types");

public:
  using size_type = std::size_t;
  using value_type = T;
  using pointer = value_type *;
  using reference = value_type &;
  using const_pointer = const value_type *;
  using const_reference = const value_type &;
  using iterator = pointer;
  using const_iterator = const_pointer;
  using difference_type = typename std::iterator_traits<iterator>::difference_type;
  using reverse_iterator = std::reverse_iterator<iterator>;
  using const_reverse_iterator = std::reverse_iterator<const_iterator>;

private:
  pointer m_data;
  size_type m_size;

public:
  Dynarray() noexcept : m_data{nullptr}, m_size{0} {}

  explicit Dynarray(size_type n)
      : m_data{n ? new value_type[n]() : nullptr}, m_size{n} {}

  Dynarray(size_type n, const_reference value)
      : m_data{nullptr}, m_size{n} {
    if (m_size != 0) {
      std::unique_ptr<value_type[]> data{new value_type[m_size]};
      for (size_type i = 0; i < m_size; ++i) {
        data[i] = value;
      }
      m_data = data.release();
    }
  }

  template <
      typename ForwardIter,
      typename = std::enable_if_t<std::is_base_of_v<
          std::forward_iterator_tag,
          typename std::iterator_traits<ForwardIter>::iterator_category>>>
  Dynarray(ForwardIter first, ForwardIter last)
      : m_data{nullptr}, m_size{static_cast<size_type>(std::distance(first, last))} {
    if (m_size != 0) {
      std::unique_ptr<value_type[]> data{new value_type[m_size]};
      size_type index = 0;
      for (; first != last; ++first, ++index) {
        data[index] = *first;
      }
      m_data = data.release();
    }
  }

  Dynarray(const Dynarray &other)
      : m_data{nullptr}, m_size{other.m_size} {
    if (m_size != 0) {
      std::unique_ptr<value_type[]> data{new value_type[m_size]};
      for (size_type i = 0; i < m_size; ++i) {
        data[i] = other.m_data[i];
      }
      m_data = data.release();
    }
  }

  Dynarray(Dynarray &&other) noexcept
      : m_data{other.m_data}, m_size{other.m_size} {
    other.m_data = nullptr;
    other.m_size = 0;
  }

  Dynarray &operator=(const Dynarray &other) {
    if (this != &other) {
      Dynarray temp{other};
      swap(temp);
    }
    return *this;
  }

  Dynarray &operator=(Dynarray &&other) noexcept {
    if (this != &other) {
      delete[] m_data;
      m_data = other.m_data;
      m_size = other.m_size;
      other.m_data = nullptr;
      other.m_size = 0;
    }
    return *this;
  }

  ~Dynarray() { delete[] m_data; }

  void swap(Dynarray &other) noexcept {
    using std::swap;
    swap(m_data, other.m_data);
    swap(m_size, other.m_size);
  }

  size_type size() const noexcept { return m_size; }
  bool empty() const noexcept { return m_size == 0; }

  reference at(size_type index) {
    if (index >= m_size) {
      throw std::out_of_range{"Dynarray index out of range!"};
    }
    return m_data[index];
  }

  const_reference at(size_type index) const {
    if (index >= m_size) {
      throw std::out_of_range{"Dynarray index out of range!"};
    }
    return m_data[index];
  }

  reference operator[](size_type index) noexcept { return m_data[index]; }
  const_reference operator[](size_type index) const noexcept { return m_data[index]; }

  iterator begin() noexcept { return m_data; }
  const_iterator begin() const noexcept { return m_data; }
  const_iterator cbegin() const noexcept { return m_data; }

  iterator end() noexcept { return m_size == 0 ? m_data : m_data + m_size; }
  const_iterator end() const noexcept {
    return m_size == 0 ? m_data : m_data + m_size;
  }
  const_iterator cend() const noexcept {
    return m_size == 0 ? m_data : m_data + m_size;
  }

  reverse_iterator rbegin() noexcept { return reverse_iterator{end()}; }
  const_reverse_iterator rbegin() const noexcept {
    return const_reverse_iterator{end()};
  }
  const_reverse_iterator crbegin() const noexcept {
    return const_reverse_iterator{cend()};
  }

  reverse_iterator rend() noexcept { return reverse_iterator{begin()}; }
  const_reverse_iterator rend() const noexcept {
    return const_reverse_iterator{begin()};
  }
  const_reverse_iterator crend() const noexcept {
    return const_reverse_iterator{cbegin()};
  }

  friend bool operator==(const Dynarray &lhs, const Dynarray &rhs) {
    if (lhs.m_size != rhs.m_size) {
      return false;
    }
    for (size_type i = 0; i < lhs.m_size; ++i) {
      if (!(lhs.m_data[i] == rhs.m_data[i])) {
        return false;
      }
    }
    return true;
  }

  friend bool operator!=(const Dynarray &lhs, const Dynarray &rhs) {
    return !(lhs == rhs);
  }

  friend bool operator<(const Dynarray &lhs, const Dynarray &rhs) {
    return std::lexicographical_compare(lhs.begin(), lhs.end(), rhs.begin(),
                                        rhs.end());
  }

  friend bool operator>(const Dynarray &lhs, const Dynarray &rhs) {
    return rhs < lhs;
  }

  friend bool operator<=(const Dynarray &lhs, const Dynarray &rhs) {
    return !(rhs < lhs);
  }

  friend bool operator>=(const Dynarray &lhs, const Dynarray &rhs) {
    return !(lhs < rhs);
  }

  friend std::ostream &operator<<(std::ostream &os, const Dynarray &array) {
    os << '[';
    for (size_type i = 0; i < array.m_size; ++i) {
      if (i != 0) {
        os << ", ";
      }
      os << array.m_data[i];
    }
    return os << ']';
  }
};

template <typename ForwardIter>
Dynarray(ForwardIter, ForwardIter)
    -> Dynarray<typename std::iterator_traits<ForwardIter>::value_type>;

#endif // DYNARRAY_HPP
