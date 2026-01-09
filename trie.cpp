#include <trie.hpp>


/******************************************************************************
 * NODE READ
 ******************************************************************************/

com::masaers::trie::NodeRead::~NodeRead()
{
  if (next_m != nullptr) {
    delete next_m;
  }
}

std::pair<com::masaers::trie::Node*, std::size_t&> com::masaers::trie::NodeRead::insert(const char* first, const char* last)
{
  if (first == last) {
    return { this, vindex_m };
  }
  const auto [ key_mid, mid ] = std::mismatch(key_m.begin(), key_m.end(), first, last);
  if (mid == last) {
    // node already contains the inserted key
    if (key_mid == key_m.end()) {
      return { this, vindex_m };
    } else {
      // node contains more than the inserted key
      return split(key_mid, key_m.end());
    }
  } else {
    // node does not contain the whole inserted key
    if (key_mid < key_m.end()) {
      return splice(key_m.begin(), key_mid, key_m.end(), mid, last);
    } else {
      return extend(mid, last);
    }
  }
}

com::masaers::Generator<std::pair<std::string, std::size_t> > com::masaers::trie::NodeRead::inorder(const std::string prefix) const
{
  co_yield { prefix + key_m, vindex_m };
  if (next_m) {
    for (const auto& result : next_m->inorder(prefix + key_m)) {
      co_yield result;
    }
  }
}

void com::masaers::trie::NodeRead::stats(com::masaers::spatrie::TrieStats& stats) const
{
  stats.read_count += 1;
  stats.total_sequence += key_m.size();
  stats.max_sequence = std::max(stats.max_sequence, key_m.size());
  if (vindex_m != MISSING_VALUE) {
    stats.value_count += 1;
  }
  if (next_m) {
    next_m->stats(stats);
  }
}

void com::masaers::trie::NodeRead::serialize_to(com::masaers::spatrie::Serializer* state, spatrie::BlobFromVindex blob_from_vindex) const
{
  state->sequence(key_m);
  if (vindex_m != MISSING_VALUE) {
    state->value(vindex_m, blob_from_vindex);
  }
  if (next_m) {
    next_m->serialize_to(state, blob_from_vindex);
  }
}


/******************************************************************************
 * NODE FORK
 ******************************************************************************/

com::masaers::trie::NodeFork::~NodeFork()
{
  for (auto& [ key, value ] : fork_m) {
    delete std::get<0>(value);
    std::get<0>(value) = nullptr;
  }
}

std::pair<com::masaers::trie::Node*, std::size_t&> com::masaers::trie::NodeFork::insert(const char* first, const char* last)
{
  // precondition: first < last
  const auto [ i, inserted ] = fork_m.emplace(*first++, std::tuple(nullptr, MISSING_VALUE));
  auto& [ key, value ] = *i;
  auto& [ next, key_vindex ] = value;
  if (first == last) {
    return { this, key_vindex };
  }
  if (!inserted && next) {
    const auto [ node, vindex ] = next->insert(first, last);
    if (node != next) {
      delete next;
      next = node;
    }
    return { this, vindex };
  }
  NodeRead* node = new NodeRead(std::string(first, last));
  next = node;
  return { this, node->vindex_m };
}

void com::masaers::trie::NodeFork::serialize_to(com::masaers::spatrie::Serializer* state, com::masaers::spatrie::BlobFromVindex blob_from_vindex) const
{
  auto handle = state->reserve_fork_index(fork_m.size(), fork_m.begin()->first, fork_m.rbegin()->first);
  std::size_t i = 0;
  for (const auto& [ key, value ] : fork_m) {
    const auto& [ next, vindex ] = value;
    state->populate_fork_index(handle, i++, key);
    if (vindex != MISSING_VALUE) {
      state->value(vindex, blob_from_vindex);
    }
    if (next) {
      next->serialize_to(state, blob_from_vindex);
    }
  }
}

com::masaers::Generator<std::pair<std::string, std::size_t> > com::masaers::trie::NodeFork::inorder(const std::string prefix) const
{
  for (const auto& [ key, value ] : fork_m) {
    const auto& [ next, vindex ] = value;
    co_yield { prefix + key, vindex };
    if (next) {
      // co_yield std::ranges::elements_of(next->inorder(prefix + key));
      for (const auto& result : next->inorder(prefix + key)) {
	co_yield result;
      }
    }
  }
}

void com::masaers::trie::NodeFork::stats(com::masaers::spatrie::TrieStats& data) const
{
  data.fork_count += 1;
  data.prong_count += fork_m.size();
  data.max_prongs = std::max(data.max_prongs, fork_m.size());
  for (const auto& [ key, value ] : fork_m) {
    const auto& [ next, vindex ] = value;
    if (vindex != MISSING_VALUE) {
      data.value_count += 1;
    }
    if (next) {
      next->stats(data);
    }
  }
}
