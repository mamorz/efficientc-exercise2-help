#ifndef REVERSE_INDEX_H
#define REVERSE_INDEX_H

#include <cstddef>
#include <cwchar>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "ast.hpp"


namespace rev_index {




class LineEntry {
  public:
    LineEntry(std::string_view word, std::size_t count, std::size_t line);
    void add_count() {++count_;}
    std::size_t get_count() const {return count_;}
    std::size_t get_line() const {return line_;}
  private:
    std::size_t count_;
    const std::size_t line_;
};

class RevIndexEntry {
  public:
    RevIndexEntry(std::string&& word);

    bool is_word(std::string_view w) const {
      return word == w;    
    }
    
    std::vector<LineEntry> get_lines() const {
      return line_nums;
    }

    LineEntry get_entry(std::size_t index) const {
      if (index >= line_nums.size()) return {{}, 0, 0};
      return line_nums[index];
    }

    std::optional<std::size_t> add_line(size_t number);
  private:
    std::string word;
    std::vector<LineEntry> line_nums;
};


class RevIndex {
  public:
    RevIndex(std::string_view input);

   
    std::size_t get_line_number() const {
      return lines_number;
    }

    // void query_word(std::string_view word, std::vector<EvalResult>& out) const;

    void query_single_word(std::string_view word, std::vector<std::size_t>& output);

    void query(const ParsedQuery& query, std::vector<std::size_t>& output);

    

  private:
    std::unordered_map<std::string, RevIndexEntry> table;
    std::size_t lines_number;
    std::pair<RevIndexEntry *, std::size_t> add_wordline(std::string&& word, std::size_t line_num);
};
}

#endif
