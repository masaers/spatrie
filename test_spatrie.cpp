#include <spatrie.hpp>
#include <trie.hpp>

#include <cctype>
#include <cstring>
#include <iostream>
#include <string>


int main(int argc, const char** argv)
{
  using namespace com::masaers;

  std::size_t error_count = 0;
  
  trie::Trie<std::string> trie;
  for (const auto& [ key, value ] : trie.inorder()) {
    std::cout << key << "\t\"" << value << "\"" << std::endl;
    ++error_count;
  }

  for (int i = 1; i < argc; ++i) {
    trie.insert(argv[i], argv[i]);
  }
  for (const auto& [ key, value ] : trie.inorder()) {
    std::cout << key << "\t\"" << value << "\"" << std::endl;
    if (!value.empty() && key != value) {
      ++error_count;
    }
  }

  if (error_count) {
    std::cerr << "THERE WERE ERRORS!!! (" << error_count << ")" << std::endl;
  }

  const auto stats = trie.stats();
  LOGEX(stats.value_count);
  LOGEX(stats.read_count);
  LOGEX(stats.fork_count);
  LOGEX(stats.total_sequence);
  LOGEX(stats.prong_count);
  LOGEX(stats.max_prongs);
  LOGEX(stats.max_sequence);
  std::cout << "Predicted size: " << spatrie::SerializerV2().predicted_size(stats) << std::endl;
  auto spatrie = trie.template to_spatrie<spatrie::format::V2>();
  std::cout << "Actual size: " << spatrie.buffer().size() << std::endl;

  for (const auto& [ key, value ] : trie.inorder()) {
    auto value_ptr = spatrie.find(key);
    std::cout << key << std::endl;
    if (value_ptr) {
      std::cout << "\t\"" << value << "\"" << std::endl;
      std::cout << "\t\"" << *value_ptr << "\"" << std::endl;
    } else {
      std::cout << "\t\"" << value << "\", ERROR!" << std::endl;
      ++error_count;
    }
  }

  if (error_count) {
    std::cerr << "THERE WERE ERRORS!!! (" << error_count << ")" << std::endl;
  }
  
  return EXIT_SUCCESS;
}
