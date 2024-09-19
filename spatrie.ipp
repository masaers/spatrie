#include <algorithm>
#include <utility>


/******************************************************************************
 * FREE FUNCTIONS
 ******************************************************************************/

template<typename T>
inline const char* com::masaers::spatrie::read_pod(const char* first, const char* last, T& value)
{
  const char* result = first + sizeof(value);
  // if (last < result) {
  //   return result;
  // }
  std::copy(first, result, (char*)&value);
  return result;
}


/******************************************************************************
 * TRIE
 ******************************************************************************/

template<typename Value, com::masaers::spatrie::format Format>
inline Value* com::masaers::spatrie::Trie<Value, Format>::find(const std::string& key)
{
  bool found = false;
  std::size_t index = 0;
  if (Format == format::V1) {
    std::tie(found, index) = match_v1(buffer_m.data(),
				      buffer_m.data() + buffer_m.size(),
				      key.data(),
				      key.data() + key.size());
  } else if (Format == format::V2) {
    std::tie(found, index) = match_v2(buffer_m.data(),
				      buffer_m.data() + buffer_m.size(),
				      key.data(),
				      key.data() + key.size());
  }
  if (!found) {
    return nullptr;
  }
  return &values_m[index];
}


/******************************************************************************
 * SERIALIZER
 ******************************************************************************/

inline std::size_t com::masaers::spatrie::Serializer::value_index(std::size_t i) const
{
  return value_index_m.at(i);
}

inline std::vector<char> com::masaers::spatrie::Serializer::steal_buffer()
{
  std::vector<char> empty;
  return std::exchange(buffer_m, empty);
}

template<typename T>
inline void com::masaers::spatrie::Serializer::write(const T& value)
{
  buffer_m.insert(buffer_m.end(), (const char*)&value, (const char*)&value + sizeof(value));
}

inline void com::masaers::spatrie::Serializer::write_empty(std::size_t count)
{
  for (std::size_t i = 0; i < count; ++i) {
    buffer_m.emplace_back();
  }
}


/******************************************************************************
 * SERIALIZER V1
 ******************************************************************************/

inline void com::masaers::spatrie::SerializerV1::write_offset(Offset offset)
{
  write(Offset(buffer_m.size() + sizeof(offset) + offset));
}      
