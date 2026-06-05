
#include "../include/ast.hpp"
#include "../include/reverse_index.hpp"
#include <algorithm>
#include <iterator>
#include <string>
#include <format>
#include <string_view>

namespace rev_index {



ParsedQuery::ParsedQuery(std::unique_ptr<Expr> e, std::optional<OrderRequirements> o) :
    expression(std::move(e)), order(o) {};

std::string ParsedQuery::to_string() const {
    auto reqs = order.has_value() ? " " + order->to_string() : ""; 
    return expression->to_string() + reqs;
}

std::size_t ParsedQuery::depth() const {
    return expression->depth();
}

std::string OrderRequirements::to_string() const {
    std::string sort = ascending ? "ascending" : "descending";
    std::string range_string = range.has_value() 
      ? std::format(", {}, {}", range->first, range->second)
      : "";
    return sort + " (\"" + std::string(word) + "\"" + range_string + ")";
}

NotExpr::NotExpr(std::unique_ptr<Expr> v) :
    value(std::move(v)) {};

std::string NotExpr::to_string() const {
    return "(not " + value->to_string() + ")";
}

std::size_t NotExpr::depth() const {
    return 1 + value->depth();
}

std::vector<std::size_t> NotExpr::evaluate(RevIndex& rev_idx) const {
    auto eval = value->evaluate(rev_idx);
    for (std::size_t index{0}; index < eval.size(); ++index) {
      eval[index] = ~eval[index];
    }
    return eval;


    // std::vector<std::size_t> output;
    // output.reserve(universe.size());
    //
    // auto u_it = universe.begin();
    // auto e_it = eval.begin();
    //
    // while (u_it != universe.end()) {
    //     std::size_t line = u_it->get_line();
    //
    //     if (e_it != eval.end() && *e_it == line) {
    //         // excluded line 
    //         while (u_it != universe.end() && u_it->get_line() == line) ++u_it;
    //         ++e_it;
    //     } else {
    //         output.push_back(u_it->get_line());
    //         ++u_it;
    //         while (u_it != universe.end() && u_it->get_line() == line) {
    //             ++u_it;
    //         }
    //     }
    // }
    // return output;
}

AndExpr::AndExpr(std::unique_ptr<Expr> l, std::unique_ptr<Expr> r) :
    left(std::move(l)), right(std::move(r)) {};

std::string AndExpr::to_string() const {
    return "(" + left->to_string() + " and " + right->to_string() + ")";
}

std::size_t AndExpr::depth() const {
    return  1 + std::max(left->depth(), right->depth());
}

std::vector<std::size_t> AndExpr::evaluate(RevIndex& rev_idx) const {
  auto left_eval = left->evaluate(rev_idx);
  auto right_eval = right->evaluate(rev_idx);
  //Intersect the gotten vectors given the evaluate returns a correct bitmap of all the lines
  for (std::size_t index{0}; index < left_eval.size(); ++index) {
    left_eval[index] &= right_eval[index];
  }
  return left_eval;



  // std::vector<std::size_t> result;
  // result.reserve(std::min(left_eval.size(), right_eval.size()));
  // std::set_intersection(left_eval.begin(), left_eval.end(),
  //     right_eval.begin(), right_eval.end(),
  //     std::back_inserter(result));
}

OrExpr::OrExpr(std::unique_ptr<Expr> l, std::unique_ptr<Expr> r) :
    left(std::move(l)), right(std::move(r)) {};

std::string OrExpr::to_string() const {
    return "(" + left->to_string() + " or " + right->to_string() + ")";
}

std::size_t OrExpr::depth() const {
    return 1 + std::max(left->depth(), right->depth());
}

std::vector<std::size_t> OrExpr::evaluate(RevIndex& rev_idx) const {
  auto left_eval = left->evaluate(rev_idx);
  auto right_eval = right->evaluate(rev_idx);
  //Unite the gotten vectors assuming evaluate returns same sized arrays
  for (std::size_t index{0}; index < left_eval.size(); ++index) {
    left_eval[index] |= right_eval[index];
  }
  return left_eval;


  // std::vector<std::size_t> result;
  // result.reserve(left_eval.size() + right_eval.size());
  // std::set_union(left_eval.begin(), left_eval.end(),
  //     right_eval.begin(), right_eval.end(),
  //     std::back_inserter(result));
  //
  // return result;
}

Word::Word(std::string_view v) :
    value(v) {}

std::string Word::to_string() const {
    return "\"" + std::string(value) + "\"";
}

std::size_t Word::depth() const {
    return 1;
}

std::vector<std::size_t> Word::evaluate(RevIndex& rev_idx) const {
    
    std::vector<std::size_t> table_res;
    rev_idx.query_single_word(value, table_res);
    auto table_it = table_res.cbegin();
    const std::size_t lines = (rev_idx.get_line_number() + 63) >> 6;
    std::vector<std::size_t> res(lines + 1, 0);
    for (std::size_t line : table_res) {
        res[line >> 6] |= std::size_t{1} << (line & std::size_t{63});
    }
    return res;
}

}
