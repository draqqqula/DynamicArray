#pragma once

#include <cstdlib>
#include <new>
#include <utility>
#include <stdexcept>
#include <climits>

using namespace std;

template<typename T>
class Array final
{
	private:
		static constexpr int DefaultCapacity = 8;
		static constexpr int GrowthFactor = 2;

		T* data_;
		int size_;
		int capacity_;

		static T* Allocate(int capacity)
		{
			if (capacity == 0) {
				return nullptr;
			}

			void* memory = malloc(sizeof(T) * capacity);
			if (memory == nullptr) {
				throw bad_alloc();
			}
			return static_cast<T*>(memory);
		}

		static void MoveOrCopy(T* destination, T& source)
		{
			new (destination) T(std::move_if_noexcept(source));
		}

		void ThrowIfOutOfRange(int index) const
		{
			if (index < 0 || index >= size_)
			{
				throw out_of_range("Array index out of range");
			}
		}

		void Grow()
		{
			if (capacity_ > INT_MAX / GrowthFactor) {
				throw length_error("Array capacity overflow");
			}

			const int new_capacity = capacity_ > 0 ? capacity_ * GrowthFactor : DefaultCapacity;
			T* new_data = Allocate(new_capacity);
			int constructed = 0;

			try
			{
				for (int i = 0; i < size_; ++i)
				{
					MoveOrCopy(new_data + i, data_[i]);
					++constructed;
				}
			}
			catch (...)
			{
				for (int i = 0; i < constructed; ++i)
				{
					new_data[i].~T();
				}

				free(new_data);
				throw;
			}

			for (int i = 0; i < size_; i++)
			{
				data_[i].~T();
			}

			free(data_);
			data_ = new_data;
			capacity_ = new_capacity;
		}

		void Swap(Array& other) noexcept
		{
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

	public:

		Array(int capacity) : 
			data_(nullptr),
			size_(0),
			capacity_(0)
		{
			if (capacity < 0)
			{
				throw range_error("Negative capacity");
			}
			data_ = Allocate(capacity);
			capacity_ = capacity;
		}

		Array() : Array(DefaultCapacity) { }


		~Array()
		{
			for (int i = 0; i < size_; i++)
			{
				data_[i].~T();
			}
			free(data_);
		}

		Array(const Array& other) :
			data_(Allocate(other.capacity_)), 
			size_(0),
			capacity_(other.capacity_)
		{
			try {
				for (; size_ < other.size_; ++size_) {
					::new (static_cast<void*>(data_ + size_))
						T(other.data_[size_]);
				}
			}
			catch (...) {
				for (int i = 0; i < size_; ++i) {
					data_[i].~T();
				}

				free(data_);
				throw;
			}
		}

		Array(Array&& other) noexcept
			: data_(other.data_),
			size_(other.size_),
			capacity_(other.capacity_)
		{
			other.data_ = nullptr;
			other.size_ = 0;
			other.capacity_ = 0;
		}

		int insert(const T& value)
		{
			return insert(size_, value);
		}

		int insert(int index, const T& value)
		{
			if (index < 0 || index > size_)
			{
				throw out_of_range("Array index out of range");
			}

			T value_copy(value);

			if (size_ == capacity_)
			{
				Grow();
			}

			for (int i = size_; i > index; --i)
			{
				MoveOrCopy(data_ + i, data_[i - 1]);
				data_[i - 1].~T();
			}
			MoveOrCopy(data_ + index, value_copy);

			++size_;
			return index;
		}

		void remove(int index)
		{
			ThrowIfOutOfRange(index);

			data_[index].~T();

			for (int i = index; i < size_ - 1; ++i)
			{
				MoveOrCopy(data_ + i, data_[i + 1]);
				data_[i + 1].~T();
			}

			--size_;
		}

		const T& operator[](int index) const
		{
			ThrowIfOutOfRange(index);
			return data_[index];
		}

		T& operator[](int index)
		{
			ThrowIfOutOfRange(index);
			return data_[index];
		}

		Array& operator=(Array other)
		{
			// идиома copy and swap
			Swap(other);
			return *this;
		}

		int size() const
		{
			return size_;
		}
};