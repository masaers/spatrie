/******************************************************************************
 * NODE READ
 ******************************************************************************/

inline com::masaers::trie::NodeRead::NodeRead(std::string key)
  : key_m(std::move(key))
{
}

inline com::masaers::trie::NodeRead::NodeRead(std::string key, std::size_t vindex)
  : key_m(std::move(key))
  , vindex_m(vindex)
{
}

inline std::pair<com::masaers::trie::Node*, std::size_t&> com::masaers::trie::NodeRead::extend(const char* first, const char* last)
{
  if (first == last) {
    return { this, this->vindex_m };
  }
  if (next_m == nullptr) {
    NodeRead* next = new NodeRead(std::string(first, last));
    if (key_m.empty()) {
      return { next, next->vindex_m };
    }
    next_m = next;
    return { this, next->vindex_m };
  } else {
    auto [ next, vindex ] = next_m->insert(first, last);
    if (next != next_m) {
      delete next_m;
    }
    if (key_m.empty()) {
      next_m = nullptr;
      return { next, vindex };
    }
    next_m = next;
    return { this, vindex };
  }
}

inline std::pair<com::masaers::trie::Node*, std::size_t&> com::masaers::trie::NodeRead::split(KeyIter key_first, KeyIter key_last)
{
  NodeRead* next = new NodeRead(std::string(key_first, key_last));
  next->vindex_m = vindex_m;
  next->next_m = next_m;
  key_m.erase(key_first, key_last);
  next_m = next;
  vindex_m = MISSING_VALUE;
  return { this, vindex_m };
}

inline std::pair<com::masaers::trie::Node*, std::size_t&> com::masaers::trie::NodeRead::splice(KeyIter key_first, KeyIter key_mid, KeyIter key_last, const char* first, const char* last)
{
  // pre-condition key_mid < key_last
  // Create a fork with the current continuation as only prong.
  NodeFork* fork = new NodeFork();
  if (key_mid+1 == key_last) {
    fork->fork_m.emplace(*key_mid, std::forward_as_tuple(next_m, vindex_m));
    // fork->add(*key_mid, next_m, vindex_m);
  } else {
    NodeRead* suffix = new NodeRead(std::string(key_mid+1, key_last));
    suffix->vindex_m = vindex_m;
    suffix->next_m = next_m;
    fork->fork_m.emplace(*key_mid, std::forward_as_tuple(suffix, MISSING_VALUE));
    // fork->add(*key_mid, suffix, MISSING_VALUE);
  }
  next_m = nullptr;
  vindex_m = MISSING_VALUE;
  // Insert the rest of the key into the fork.
  auto [ next, vindex ] = fork->insert(first, last);
  if (next != fork) {
    delete fork;
  }
  if (key_first == key_mid) {
    return { next, vindex };
  } else {
    key_m.erase(key_mid, key_last);
    next_m = next;
    return { this, vindex };
  }
}


/******************************************************************************
 * TRIE
 ******************************************************************************/

template<typename Value>
template<typename... Args>
inline void com::masaers::trie::Trie<Value>::insert(const std::string& key, Args&&... args)
{
  const char* first = key.data();
  const char* last = key.data() + key.size();
  if (!root_m) [[unlikely]] {
    root_m = new NodeRead(key, values_m.size());
    values_m.emplace_back(std::forward<Args>(args)...);
  } else [[likely]] {
    auto [ node, vindex ] = root_m->insert(first, last);
    if (node != root_m) {
      delete root_m;
      root_m = node;
    }
    if (vindex == Node::MISSING_VALUE) {
      vindex = values_m.size();
      values_m.emplace_back(std::forward<Args>(args)...);
    } else {
      values_m[vindex] = Value(std::forward<Args>(args)...);
    }
  }
}

template<typename Value>
inline com::masaers::Generator<std::pair<std::string, Value> > com::masaers::trie::Trie<Value>::inorder()
{
  if (root_m == nullptr) {
    co_return;
  }
  for (const auto& p : root_m->inorder("")) {
    if (p.second < values_m.size()) {
      co_yield { p.first, values_m[p.second] };
    }
  }
}

template<typename Value>
template<com::masaers::spatrie::format Format>
inline com::masaers::spatrie::Trie<Value, Format> com::masaers::trie::Trie<Value>::to_spatrie() const
{
  com::masaers::spatrie::Trie<Value, Format> result{};
  spatrie::BlobFromVindex blob_from_vindex = [&](std::size_t) -> std::pair<const char*, const char*> {
    return { nullptr, nullptr };
  };
  if (Format == spatrie::format::V1) {
    com::masaers::spatrie::SerializerV1 state{};
    if (root_m) {
      root_m->serialize_to(&state, blob_from_vindex);
      for (std::size_t i = 0; i < values_m.size(); ++i) {
	result.values().push_back(values_m[state.value_index(i)]);
      }
    }
    result.buffer() = state.steal_buffer();
  } else if (Format == spatrie::format::V2) {
    com::masaers::spatrie::SerializerV2 state{};
    if (root_m) {
      root_m->serialize_to(&state, blob_from_vindex);
      for (std::size_t i = 0; i < values_m.size(); ++i) {
	result.values().push_back(values_m[state.value_index(i)]);
      }
    }
    result.buffer() = state.steal_buffer();
  }
  return result;
}
