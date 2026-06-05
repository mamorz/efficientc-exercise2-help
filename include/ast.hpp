#ifndef AST_H
#define AST_H

#include <memory>
#include <optional>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "parser_definitions.hpp"


namespace rev_index {

class RevIndex;

// class EvalResult {
//   public:
//     EvalResult(std::size_t line, std::size_t count, std::string_view word);
//     void concat(EvalResult&& right);
//     void add_word(std::string_view word, std::size_t count) {
//       words_.push_back(word);
//       counts_.push_back(count);
//     }
//     const std::size_t line_;
//   private:
//
//     std::vector<std::string_view> words_;
//     std::vector<std::size_t> counts_;
// };


class Expr: public ASTNode {
    // allows to define additonal methods that are common to all expressions

  public:
    virtual ~Expr() = default;
    virtual std::vector<std::size_t> evaluate(RevIndex& rev_idx) const = 0;
};

struct OrderRequirements {
    std::string to_string() const;

    bool ascending;
    std::string_view word;
    std::optional<std::pair<uint32_t, uint32_t>> range;
};

struct ParsedQuery: public ASTNode {
    ParsedQuery(std::unique_ptr<Expr> e, std::optional<OrderRequirements> o);
    std::string to_string() const override;
    std::size_t depth() const override;

    std::unique_ptr<Expr> expression;
    std::optional<OrderRequirements> order;
};


struct NotExpr: public Expr {
    NotExpr(std::unique_ptr<Expr> v);
    ~NotExpr() override = default;
    std::vector<std::size_t> evaluate(RevIndex &rev_idx) const override;
    std::string to_string() const override;
    std::size_t depth() const override;

    std::unique_ptr<Expr> value;
};

struct AndExpr: public Expr {
    AndExpr(std::unique_ptr<Expr> l, std::unique_ptr<Expr> r);
    ~AndExpr() override = default;
    std::vector<std::size_t> evaluate(RevIndex &rev_idx) const override;
    std::string to_string() const override;
    std::size_t depth() const override;

    std::unique_ptr<Expr> left;
    std::unique_ptr<Expr> right;
};

struct OrExpr: public Expr {
    OrExpr(std::unique_ptr<Expr> l, std::unique_ptr<Expr> r);
    ~OrExpr() override = default;
    std::vector<std::size_t> evaluate(RevIndex &rev_idx) const override;
    std::string to_string() const override;
    std::size_t depth() const override;

    std::unique_ptr<Expr> left;
    std::unique_ptr<Expr> right;
};

struct Word: public Expr {
    Word(std::string_view v);
    ~Word() override = default;
    std::vector<std::size_t> evaluate(RevIndex &rev_idx) const override;
    std::string to_string() const override;
    std::size_t depth() const override;

    std::string_view value;
};

}

#endif
