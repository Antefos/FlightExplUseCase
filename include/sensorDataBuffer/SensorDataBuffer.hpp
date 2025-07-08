#pragma once
#include <shared_mutex>
#include <span>
#include <utility>
#include <algorithm>

namespace sensorDataBuffer
{
   template <typename T>
   class SensorDataBuffer {
   public:
      SensorDataBuffer(int size) : m_size(size), m_cursor(0) {
         m_buffer = new T[size];
      }

      ~SensorDataBuffer() {
         delete[] m_buffer;
      }

      // Delete copy operations to avoid double-delete
      SensorDataBuffer(const SensorDataBuffer& other){
         m_size = other.m_size;
         m_cursor = other.m_cursor;
         m_buffer = new T[m_size];
         std::copy(other.m_buffer, other.m_buffer + m_size, m_buffer);
      }
      SensorDataBuffer& operator=(const SensorDataBuffer&other){
         if (this != &other) {
            delete[] m_buffer;
            m_size = other.m_size;
            m_cursor = other.m_cursor;
            m_buffer = new T[m_size];
            std::copy(other.m_buffer, other.m_buffer + m_size, m_buffer);
         }
         return *this;
      }

      // Move constructor
      SensorDataBuffer(SensorDataBuffer&& other) noexcept
         : m_buffer(other.m_buffer), m_size(other.m_size), m_cursor(other.m_cursor) {
         other.m_buffer = nullptr;
         other.m_size = 0;
         other.m_cursor = 0;
      }

      // Move assignment
      SensorDataBuffer& operator=(SensorDataBuffer&& other) noexcept {
         if (this != &other) {
            delete[] m_buffer;
            
            m_buffer = other.m_buffer;
            m_size = other.m_size;
            m_cursor = other.m_cursor;
            
            other.m_buffer = nullptr;
            other.m_size = 0;
            other.m_cursor = 0;
         }
         return *this;
      }

      void push(T const& value) {
         std::unique_lock<std::shared_mutex> lock{m_mutex};
         if (m_buffer && m_size > 0) {
            m_buffer[m_cursor] = value;
            m_cursor = (m_cursor + 1) % m_size;
         }
      }

      int size() const { return m_size; }

      std::span<T> read(std::span<T> buffer) {
         std::shared_lock<std::shared_mutex> lock{m_mutex};

         if (!m_buffer) return {buffer.data(), 0};

         size_t num = std::min<size_t>(m_size, buffer.size());
         for (int i = 0; i < static_cast<int>(num); ++i) {
            buffer[i] = m_buffer[(i + m_cursor) % m_size];
         }
         return {buffer.data(), num};
      }

   private:
      mutable std::shared_mutex m_mutex{};
      T* m_buffer{};
      int m_size{};
      int m_cursor{};
   };

} // namespace sensorDataBuffer