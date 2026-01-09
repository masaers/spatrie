#pragma once
#include <algorithm>
#include <cstddef>
#include <functional>
#include <iosfwd>
#include <iostream>
#include <limits>
#include <string>
#include <vector>


#define LOGEX(x) std::cerr << __FILE__ << ":" << __LINE__ << " " << #x << "=" << (x) << std::endl;

#define FORMAT_LIST()				\
  X(V1)						\
  X(V2)						\
  /* end of list */

#define INSTRUCTION_LIST()			\
  X(STOP)					\
  X(READ)					\
  X(SPARSE_FORK)				\
  X(DENSE_FORK)					\
  /* end of list */

namespace com::masaers
{
  namespace spatrie
  {
    enum class format : uint8_t {
#define X(name) , name
      UNKNOWN FORMAT_LIST()
#undef X
    }; // format
    
    enum class instruction : uint8_t {
#define X(name) , name
      UNKNOWN INSTRUCTION_LIST()
#undef X
    }; // instruction

    using BlobFromVindex = std::function<std::pair<const char*, const char*>(std::size_t)>;
    
    std::ostream& operator<<(std::ostream&, const format&);
    std::ostream& operator<<(std::ostream&, const instruction&);
    
    template<typename T> const char* read_pod(const char* first, const char* last, T& value);
    std::pair<bool, std::size_t> match_v1(const char* data_first, const char* data_last,
					  const char* key_first, const char* key_last);
    std::pair<bool, std::size_t> match_v2(const char* data_first, const char* data_last,
					  const char* key_first, const char* key_last);

    struct TrieStats
    {
      std::size_t value_count{};
      std::size_t read_count{};
      std::size_t fork_count{};
      std::size_t prong_count{};
      std::size_t total_sequence{};
      std::size_t max_prongs{};
      std::size_t max_sequence{};
    }; // TrieStats
    
    template<typename Value, format Format=format::V1>
    class Trie
    {
    public:
      std::vector<char>& buffer() { return buffer_m; }
      std::vector<Value>& values() { return values_m; }
      
      Value* find(const std::string& key);
    protected:
      std::vector<char> buffer_m{};
      std::vector<Value> values_m{};
    }; // Trie

    class Serializer
    {
    public:
      virtual ~Serializer() {}
      virtual void sequence(const std::string& key) = 0;
      virtual void value(std::size_t vindex, BlobFromVindex blob_from_vindex) = 0;
      virtual std::size_t reserve_fork_index(std::size_t count, char min, char max) = 0;
      virtual void populate_fork_index(std::size_t handle, std::size_t index, char key) = 0;
      virtual std::size_t predicted_size(const TrieStats& stats) const = 0;
      std::size_t value_index(std::size_t i) const;
      std::vector<char> steal_buffer();
    protected:
      template<typename T> void write(const T& value);
      void write_empty(std::size_t count);
      std::vector<char> buffer_m{};
      std::vector<std::size_t> value_index_m{};
    }; // Serializer

    /**
     * The version 1 format uses absolute indexing into the index
     * buffer. Thoretically this requires larger index values.
     */
    class SerializerV1 : public Serializer
    {
    public:
      using Offset = std::size_t;
      using ValueIndex = std::size_t;
      virtual ~SerializerV1() {}
      void sequence(const std::string& key) override;
      void value(std::size_t vindex, BlobFromVindex) override;
      std::size_t reserve_fork_index(std::size_t count, char min, char max) override;
      void populate_fork_index(std::size_t handle, std::size_t index, char key) override;
      std::size_t predicted_size(const TrieStats& stats) const override;
    protected:
      void write_offset(Offset offset);
    }; // SerializerV1

    /**
     * The version 2 format uses relative indexing (offsets from
     * current location) into the index buffer. Theoretically this
     * allows smaller index values.
     */
    class SerializerV2 : public Serializer
    {
    public:
      using Offset = uint32_t;
      using ValueIndex = uint32_t;
      virtual ~SerializerV2();
      void sequence(const std::string& key) override;
      void value(std::size_t vindex, BlobFromVindex) override;
      std::size_t reserve_fork_index(std::size_t count, char min, char max) override;
      void populate_fork_index(std::size_t handle, std::size_t index, char key) override;
      std::size_t predicted_size(const TrieStats& stats) const override;
    }; // SerializerV2
    
  } // namespace spatrie 
} // namespace com::masaers

#include <spatrie.ipp>
