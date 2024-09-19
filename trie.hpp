#pragma once
#include <spatrie.hpp>
#include <generator.hpp>

#include <cstddef>
#include <limits>
#include <map>
#include <string>
#include <tuple>
#include <vector>


namespace com::masaers
{
  namespace trie
  {
    class Node
    {
    public:
      static constexpr std::size_t MISSING_VALUE = std::numeric_limits<std::size_t>::max();

      virtual ~Node() {};
      virtual std::pair<Node*, std::size_t&> insert(const char* first, const char* last) = 0;
      virtual Generator<std::pair<std::string, std::size_t> > inorder(const std::string prefix) const = 0;
      virtual void serialize_to(com::masaers::spatrie::Serializer* state, spatrie::BlobFromVindex) const = 0;
      virtual void stats(spatrie::TrieStats& data) const = 0;
    };

    class NodeRead;
    class NodeFork;

    class NodeRead : public Node
    {
    public:
      using KeyIter = std::string::iterator;
      NodeRead(std::string key);
      NodeRead(std::string key, std::size_t vindex);
      virtual ~NodeRead();
      std::pair<Node*, std::size_t&> insert(const char* first, const char* last) override;
      Generator<std::pair<std::string, std::size_t> > inorder(const std::string prefix) const override;
      void serialize_to(com::masaers::spatrie::Serializer* state, spatrie::BlobFromVindex) const override;
      void stats(spatrie::TrieStats& stats) const override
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
    protected:
      friend class NodeFork;
      std::pair<Node*, std::size_t&> extend(const char* first, const char* last);
      std::pair<Node*, std::size_t&> split(KeyIter key_first, KeyIter key_last);
      std::pair<Node*, std::size_t&> splice(KeyIter key_first, KeyIter key_mid, KeyIter key_last,
					    const char* first, const char* last);
      std::string key_m{};
      std::size_t vindex_m{MISSING_VALUE};
      Node* next_m{nullptr};
    }; // NodeRead

    class NodeFork : public Node
    {
    public:
      virtual ~NodeFork();
      std::pair<Node*, std::size_t&> insert(const char* first, const char* last) override;
      Generator<std::pair<std::string, std::size_t> > inorder(const std::string prefix) const override;
      void serialize_to(com::masaers::spatrie::Serializer* state, spatrie::BlobFromVindex) const override;
      void stats(spatrie::TrieStats& data) const override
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
    protected:
      friend class NodeRead;
      std::map<char, std::tuple<Node*, std::size_t> > fork_m{};
    }; // NodeFork

    template<typename Value>
    class Trie
    {
    public:
      template<typename... Args> void insert(const std::string& key, Args&&... args);
      Generator<std::pair<std::string, Value> > inorder();
      template<spatrie::format Format=spatrie::format::V1> com::masaers::spatrie::Trie<Value, Format> to_spatrie() const;
      spatrie::TrieStats stats() const
      {
	spatrie::TrieStats result{};
	if (root_m) {
	  root_m->stats(result);
	}
	return result;
      }
    private:
      Node* root_m{nullptr};
      std::vector<Value> values_m{};
    }; // Trie
    
  } // namespace trie
} // com::masaers

#include <trie.ipp>
