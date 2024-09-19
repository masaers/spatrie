#include <spatrie.hpp>
#include <stopwatch.hpp>
#include <trie.hpp>

#include <iostream>
#include <map>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>


std::vector<std::string> generate_data(std::size_t count, std::size_t min_len, std::size_t max_len)
{
  static const std::string tokens("0123456789"
				  "abcdefghijklmnopqrstuvwxyz"
				  "ABCDEFGHIJKLMNOPQRSTUVWXYZ");
  thread_local static std::random_device dev{};
  thread_local static std::mt19937 gen{ dev() };
  thread_local static std::uniform_int_distribution<std::size_t> pick_token(0, tokens.size()-1);
  thread_local static std::uniform_int_distribution<std::size_t> pick_len(min_len, max_len);

  std::vector<std::string> result{};
  result.reserve(count);
  for (std::size_t i = 0; i < count; ++i) {
    std::size_t len = pick_len(gen);
    result.emplace_back();
    result.back().reserve(len);
    for (std::size_t j = 0; j < len; ++j) {
      result.back().push_back(tokens[pick_token(gen)]);
    }
  }
  return result;
}

int main(int argc, char** argv)
{
  using namespace com::masaers;
  LOGEX(sizeof(spatrie::SerializerV1::Offset));
  LOGEX(sizeof(spatrie::SerializerV2::Offset));
  TimeTrial trial{};
  std::size_t errors = 0;
  std::size_t data_size = 0;
  std::size_t s1 = 0;
  std::size_t s2 = 0;
  std::vector<std::string> data;
  std::map<std::string, std::string> omap;
  std::unordered_map<std::string, std::string> umap;
  trie::Trie<std::string> trie;
  spatrie::Trie<std::string, spatrie::format::V1> spatrie1;
  spatrie::Trie<std::string, spatrie::format::V2> spatrie2;

  {
    auto ttimer = trial.timer("Total");
    {
      auto timer = trial.timer("Generating data");
      data = generate_data(1000000, 1, 8);
    }
    {
      auto timer = trial.timer("Calculating data size");
      data_size = 0;
      for (const auto& s : data) {
	data_size += s.size();
      }
    }
    {
      auto timer = trial.timer("Building STL-containers");
      for (const auto& s : data) {
	omap.emplace(s, s);
	umap.emplace(s, s);
      }
    }
    { 
      auto timer = trial.timer("Building trie");
      for (const auto& s : data) {
	trie.insert(s, s);
      }
    }
    {
      auto timer = trial.timer("Converting trie -> spatrie");
      spatrie1 = trie.template to_spatrie<spatrie::format::V1>();
      spatrie2 = trie.template to_spatrie<spatrie::format::V2>();
    }
    {
      auto timer = trial.timer("Checking size estimate");
      const auto stats = trie.stats();
      s1 = spatrie::SerializerV1().predicted_size(stats);
      s2 = spatrie::SerializerV2().predicted_size(stats);
      // s1 = spatrie.buffer().size();
      if (s1 != spatrie1.buffer().size()) {
	std::cout << "Expected s1=" << s1 << " and spatrie1=" << spatrie1.buffer().size() << " to be equal!" << std::endl;
	++errors;
      }
      if (s2 < spatrie2.buffer().size()) {
	std::cout << "Expected s2=" << s2 << " to be smaller than spatrie2=" << spatrie2.buffer().size() << std::endl;
	++errors;
      }
    }
    {
      auto timer = trial.timer("Orderd map lookup");
      for (const auto& s : data) {
	auto i = omap.find(s);
	if (i == omap.end() || i->second != s) {
	  ++errors;
	}
      }      
    }
    {
      auto timer = trial.timer("Unordered map lookup");
      for (const auto& s : data) {
	auto i = umap.find(s);
	if (i == umap.end() || i->second != s) {
	  ++errors;
	}
      }      
    }
    {
      auto timer = trial.timer("Matching spatrie1");
      for (const auto& s : data) {
	auto i = spatrie1.find(s);
	if (!i || *i != s) {
	  ++errors;
	}
      }
    }
    {
      auto timer = trial.timer("Matching spatrie2");
      for (const auto& s : data) {
	auto i = spatrie2.find(s);
	if (!i || *i != s) {
	  ++errors;
	}
      }
    }
  }

  std::cout << "Raw data size.........: " << data_size << std::endl;
  std::cout << "Spatrie1 index size...: " << s1 << std::endl;
  std::cout << "Spatrie2 index size...: " << s2 << std::endl;
  std::cout << "Error count: " << errors << std::endl;
}
