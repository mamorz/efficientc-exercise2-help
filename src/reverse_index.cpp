
#include "../include/reverse_index.hpp"
#include <algorithm>
#include <bit>
#include <cctype>
#include <cstddef>
#include <numeric>
#include <string_view>
#include <vector>


namespace rev_index {

  using size_tuple = std::pair<std::size_t, std::size_t>;

  LineEntry::LineEntry(std::string_view word, std::size_t count, std::size_t line) :
    count_(count), line_(line) {}

  RevIndexEntry::RevIndexEntry(std::string&& w) : word(w) {
    line_nums.reserve(8); //arbitrary value, best to be power of 2
  }
  
  std::optional<std::size_t> RevIndexEntry::add_line(size_t number) {
    if (line_nums.size() == 0 || line_nums.back().get_line() != number) {
      line_nums.push_back(LineEntry(std::string_view (word), 1, number)); //we use the linear processing of the input
      return line_nums.size() - 1;
    } else {
      line_nums.back().add_count();
      return {};
    }
  }
  std::pair<RevIndexEntry *, std::size_t> RevIndex::add_wordline(std::string&& word, std::size_t line_num) {
    if (table.find(word) == table.end()) {
      auto word_copy = word;
      auto result = table.insert({word, RevIndexEntry(std::move(word))}); 
      return std::pair<RevIndexEntry *, std::size_t> {&(result.first->second), result.first->second.add_line(line_num).value()};
    } else {
      auto index = table.find(word)->second.add_line(line_num);
      if (index.has_value()) return {&(table.find(word)->second), index.value()};
    }
    return {nullptr, 0};
  }

  RevIndex::RevIndex(std::string_view input) : table() {
    auto separator = '\n';
    auto end_file = input.cend();
    auto pos = input.cbegin();
    while (std::isspace(*pos) && *pos != separator) ++pos;//If the Line starts with whitespaces
    while (pos != end_file) {
      std::string current_word = "";
      while (std::isalpha(*pos)) {
        current_word.push_back(std::tolower(*pos));
        ++pos;
      }
      //Assume input consists only of letters and whitespaces
      if (current_word.size() != 0) {
        add_wordline(std::move(current_word), lines_number);
      }
      while (pos != end_file && !std::isalpha(*pos) && *pos != separator) ++pos;
      if (*pos == separator) {
        ++lines_number;
        ++pos;
        while (*pos != separator && std::isspace(*pos)) ++pos;
      }
    }
  }

  static inline void view_tolower(std::string_view word, std::string& output) {
    if (word.size() == 0) {
      return;
    }
    auto pos = word.cbegin();
    output = "";
    for (char c : word) {
      output.push_back(static_cast<char>(
            std::tolower(static_cast<unsigned char>(c))));
    }
  }
  //
  // void RevIndex::query_word(std::string_view word, std::vector<std::size_t>& out) const {
  //   out.clear();
  //   std::string strword;
  //   view_tolower(word, strword);
  //   if (table.find(strword) == table.end()) {return;}
  //   auto entries = table.find(strword)->second.get_lines();
  //   for (const auto& entry : entries) {
  //     out.push_back(entry.get_line());
  //   }
  // }
  //
  // static inline void transfer_lines(const std::vector<EvalResult>& eval, std::vector<std::size_t>& output) {
  //   output.clear();
  //   output.reserve(eval.size());
  //   for (const auto& e : eval) {
  //     output.push_back(e.line_);
  //   }
  // }

  void RevIndex::query_single_word(std::string_view word, std::vector<std::size_t>& output) {
    output.clear();
    std::string strword;
    view_tolower(word, strword);
    auto find_res = table.find(strword);
    if (find_res == table.end()) {return;}
    auto entries = find_res->second.get_lines();
    output.reserve(entries.size());
    for (const auto& entry : entries) {
      output.push_back(entry.get_line());
    }
  }

  // void intersect_lines(std::vector<std::size_t>& eval, std::vector<LineEntry>& lines) {
  //   auto e_it = eval.begin();
  //
  // }

  void RevIndex::query(const ParsedQuery& query, std::vector<std::size_t>& output) {
    auto eval = query.expression->evaluate(*this);
    output.clear();
    output.reserve(lines_number);
    if (query.order) {
      auto sort_word = table.find(std::string(query.order->word));
      if (sort_word != table.end()) {
        auto word_lines = sort_word->second.get_lines();
        std::vector<size_tuple> pairs;
        pairs.reserve(lines_number);

        std::size_t min = 0;
        auto max = ~std::size_t(0);
        if (query.order->range.has_value()) {
          min = query.order->range->first;
          max = query.order->range->second;
        }


        std::size_t position{0};
        auto word_it = word_lines.cbegin();
        auto word_end = word_lines.cend();
        while (position <= lines_number) { // create pairs with first as count of word and second as line number
          if (eval[position >> 6] == 0) {
            position = (position | std::size_t{63}) + 1; 
          } else { //logic to find next set bit in eval
            position = (position & (~std::size_t{63})) + std::countr_zero(eval[position >> 6]);
            eval[position >> 6] &= ~(std::size_t{1} << std::countr_zero(eval[position >> 6]));
            while (word_it != word_end && word_it->get_line() < position) ++word_it;
            if (word_it != word_end && word_it->get_line() == position) {
              if (word_it->get_count() >= min && word_it->get_count() <= max){
                pairs.push_back({word_it->get_count(), position});
              }
              ++word_it;
            } else if (0 >= min && 0 <= max) {
              pairs.push_back({0, position});
            }
          }
        }

        
        bool ascending = query.order->ascending;
        std::sort(pairs.begin(), pairs.end(),
            [ascending](const auto& x, const auto& y) {
            return ascending ? x.first < y.first : x.first > y.first;
            });
        for (const auto& pair : pairs) {
          output.push_back(pair.second);
        }
        return;
      }
    }
    std::size_t position{0};
    while (position <= lines_number) { // create pairs with first as count of word and second as line number
      if (eval[position >> 6] == 0) {
        position = (position | std::size_t{63}) + 1;
      } else { //logic to find next set bit in eval
        position = (position & (~std::size_t{63})) + std::countr_zero(eval[position >> 6]);
        eval[position >> 6] &= ~(std::size_t{1} << std::countr_zero(eval[position >> 6]));
        output.push_back(position);
      }
    }
  }

}
// if (query.order) {
//       std::size_t min = 0;
//       auto max = ~std::size_t(0);
//       if (query.order->range.has_value()) {
//         min = query.order->range->first;
//         max = query.order->range->second;
//       }
//       auto word_entry = table.find(std::string (query.order->word));
//       if (word_entry == table.end()) {
//         if (min == 0) {
//           output = eval;
//         }
//         return;
//       }
//       auto lines_list = min == 0 ? lines_universal : word_entry->second.get_lines();
//       std::vector<std::pair<std::size_t, std::size_t>> result_intersect;
//       auto lines_it = lines_list.begin();
//       auto eval_it = eval.begin();
//       while (lines_it != lines_list.end() && eval_it != eval.end()) {
//         if (lines_it->get_line() < *eval_it) {
//           ++lines_it;
//         } else if (lines_it->get_line() > *eval_it) {
//           ++eval_it;
//         } else {
//           if (lines_it->get_count() >= min && lines_it->get_count() <= max) 
//             result_intersect.push_back(std::pair<std::size_t, std::size_t>(lines_it->get_count(), lines_it->get_line()));
//           ++eval_it;
//           ++lines_it;
//         }
//       }
//       bool ascending = query.order->ascending;
//       std::sort(result_intersect.begin(), result_intersect.end(),
//           [ascending](const auto& x, const auto& y) {
//           return ascending ? x.first < y.first : x.first > y.first;
//           });
//       for (const auto& e : result_intersect) {
//         output.push_back(e.second);
//       }
//       return;
//     }

