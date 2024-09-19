#include <spatrie.hpp>

#include <iostream>
#include <tuple>


/******************************************************************************
 * FREE FUNCTIONS
 ******************************************************************************/

std::ostream& com::masaers::spatrie::operator<<(std::ostream& out, const format& x)
{
  switch(x) {
#define X(name) case format:: name: return out << #name;
    FORMAT_LIST();
#undef X
  default:
    return out << "UNKNOWN";
  }
}

std::ostream& com::masaers::spatrie::operator<<(std::ostream& out, const instruction& x)
{
  switch(x) {
#define X(name) case instruction:: name: return out << #name;
    INSTRUCTION_LIST();
#undef X
  default:
    return out << "UNKNOWN";
  }
}

std::pair<bool, std::size_t> com::masaers::spatrie::match_v1(const char* data_first, const char* data_last, const char* key_first, const char* key_last)
{
  std::size_t result = std::numeric_limits<std::size_t>::max();
  const char* i = data_first;
  const char* j = data_first;
  const char* key_mid = key_first;
  while (i < data_last) {
    switch (instruction(*i++)) {
    case instruction::STOP:
      if (key_first == key_last) {
	read_pod(i, data_last, result);
	return { true, result };
      }
      i += sizeof(result);
      break;
    case instruction::READ:
      i = read_pod(i, data_last, result);
      j = data_first + result;
      std::tie(i, key_mid) = std::mismatch(i, j, key_first, key_last);
      if (i != j) {
	// Failed to match the required sequence
	return { false, std::numeric_limits<std::size_t>::max() };
      }
      key_first = key_mid;
      break;
    case instruction::SPARSE_FORK:
      i = read_pod(i, data_last, result);
      j = data_first + result;
      // Find the fork key
      while (i != j && *i++ != *key_first) {
	i += sizeof(result);
      }
      if (i == j) {
	// No fork key found
	return { false, std::numeric_limits<std::size_t>::max() };
      }
      ++key_first;
      read_pod(i, data_last, result);
      i = data_first + result;
      break;
    default:
      return { false, std::numeric_limits<std::size_t>::max() };
    }
  }
  return { false, std::numeric_limits<std::size_t>::max() };
}


std::pair<bool, std::size_t> com::masaers::spatrie::match_v2(const char* data_first, const char* data_last, const char* key_first, const char* key_last)
{
  uint32_t result = std::numeric_limits<uint32_t>::max();
  uint32_t offset = 0;
  const char* i = data_first;
  const char* j = data_first;
  const char* key_mid = key_first;
  while (i < data_last) {
    switch (instruction(*i++)) {
    case instruction::STOP:
      if (key_first == key_last) [[unlikely]] {
	read_pod(i, data_last, result);
	return { true, result };
      }
      i += sizeof(result);
      break;
    case instruction::READ:
      i = read_pod(i, data_last, offset);
      j = i + offset;
      std::tie(i, key_mid) = std::mismatch(i, j, key_first, key_last);
      if (i != j) [[unlikely]] {
	// Failed to match the required sequence
	return { false, result };
      }
      key_first = key_mid;
      break;
    case instruction::SPARSE_FORK:
      i = read_pod(i, data_last, offset);
      j = i + offset;
      // Find the fork key
      while (i != j && *i != *key_first) {
	i += 1 + sizeof(offset);
      }
      ++i;
      ++key_first;
      if (i == j) [[unlikely]] {
	// No fork key found
	return { false, result };
      }
      i = read_pod(i, data_last, offset);
      i += offset;
      break;
    case instruction::DENSE_FORK:
      if (*i++ < *key_first) [[unlikely]] {
	// Key exceeds the max in the table
	return { false, result };
      }
      // Consume the min while calculating the correct entry
      i += (*key_first++ - *i++) * sizeof(offset);
      i = read_pod(i, data_last, offset);
      i += offset;
      break;
    default:
      return { false, result };
    }
  }
  return { false, result };
}


/******************************************************************************
 * SERIALIZER V1
 ******************************************************************************/

void com::masaers::spatrie::SerializerV1::sequence(const std::string& key)
{
  write(instruction::READ);
  write_offset(key.size());
  buffer_m.insert(buffer_m.end(), key.begin(), key.end());
}

void com::masaers::spatrie::SerializerV1::value(std::size_t vindex, BlobFromVindex)
{
  write(instruction::STOP);
  write(ValueIndex(value_index_m.size()));
  value_index_m.emplace_back(vindex);
}

std::size_t com::masaers::spatrie::SerializerV1::reserve_fork_index(std::size_t count, char min, char max)
{
  write(instruction::SPARSE_FORK);
  write_offset(count * (sizeof(char) + sizeof(Offset)));
  std::size_t result = buffer_m.size();
  write_empty(count * (sizeof(char) + sizeof(Offset)));
  return result;
}

void com::masaers::spatrie::SerializerV1::populate_fork_index(std::size_t handle, std::size_t index, char key)
{
  std::size_t i = handle + index * (sizeof(char) + sizeof(Offset));
  Offset offset = buffer_m.size();
  buffer_m[i++] = key;
  for (const char* j = (const char*)&offset; j != (const char*)&offset + sizeof(offset); ++j) {
    buffer_m[i++] = *j;
  }
}

std::size_t com::masaers::spatrie::SerializerV1::predicted_size(const TrieStats& stats) const
{
  std::size_t result = 0;
  result += stats.value_count * (1 + sizeof(ValueIndex));
  result += stats.read_count * (1 + sizeof(Offset));
  result += stats.fork_count * (1 + sizeof(Offset));
  result += stats.prong_count * (1 + sizeof(Offset));
  result += stats.total_sequence;
  return result;
}


/******************************************************************************
 * SERIALIZER V2
 ******************************************************************************/

com::masaers::spatrie::SerializerV2::~SerializerV2()
{
}

void com::masaers::spatrie::SerializerV2::sequence(const std::string& key)
{
  write(instruction::READ);
  write(Offset(key.size()));
  buffer_m.insert(buffer_m.end(), key.begin(), key.end());
}

void com::masaers::spatrie::SerializerV2::value(std::size_t vindex, BlobFromVindex)
{
  write(instruction::STOP);
  write(ValueIndex(value_index_m.size()));
  value_index_m.emplace_back(vindex);
}

std::size_t com::masaers::spatrie::SerializerV2::reserve_fork_index(std::size_t count, char min, char max)
{
  std::size_t result = buffer_m.size();
  std::size_t fork_header = sizeof(Offset);
  std::size_t fork_size = count * (sizeof(char) + sizeof(Offset));
  std::size_t table_header = 2 * sizeof(char);
  std::size_t table_size = (1l + max - min) * sizeof(Offset);
  if ((fork_header + fork_size) < (table_header + table_size)) {
    write(instruction::SPARSE_FORK);
    write(Offset(fork_size));
    write_empty(fork_size);
  } else {
    write(instruction::DENSE_FORK);
    write(max);
    write(min);
    write_empty(table_size);
  }
  return result;
}

void com::masaers::spatrie::SerializerV2::populate_fork_index(std::size_t handle, std::size_t index, char key)
{
  std::size_t first = handle;
  switch (instruction(buffer_m[first])) {
  case instruction::SPARSE_FORK: {
    first += sizeof(instruction) + sizeof(Offset);
    std::size_t i = first + index * (sizeof(char) + sizeof(Offset));
    Offset offset = buffer_m.size() - (first + (index+1) * (sizeof(char) + sizeof(Offset)));
    buffer_m[i++] = key;
    std::copy((const char*)&offset, (const char*)&offset + sizeof(offset), buffer_m.data() + i);
    break; }
  case instruction::DENSE_FORK: {
    first += sizeof(instruction);
    first += sizeof(char); // Ignore max
    std::size_t min = buffer_m[first]; first += sizeof(char);
    std::size_t i = first + (key - min) * sizeof(Offset);
    Offset offset = buffer_m.size() - (first + (1 + key - min) * sizeof(Offset));
    std::copy((const char*)&offset, (const char*)&offset + sizeof(Offset), buffer_m.data() + i);
    break; }
  default:
    throw std::runtime_error("Tried to populate unreserved fork");
  }
}

std::size_t com::masaers::spatrie::SerializerV2::predicted_size(const TrieStats& stats) const
{
  std::size_t result = 0;
  result += stats.value_count * (1 + sizeof(ValueIndex));
  result += stats.read_count * (1 + sizeof(Offset));
  result += stats.fork_count * (1 + sizeof(Offset));
  result += stats.prong_count * (1 + sizeof(Offset));
  result += stats.total_sequence;
  return result;
}
