
#include "../include/parser.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <iostream>
#include <memory>
#include <string_view>
#include <utility>
#include <charconv>

namespace rev_index {

Tokenizer::Tokenizer(std::string_view input) :
    input_(input), position_(input.cbegin()) {}

std::optional<Token> Tokenizer::parseWordToken() {
  auto start = ++position_;
  bool error = false;
  while(*position_ != '"') {
    if (position_ == input_.cend() || std::isspace(*position_)) {
      return (Token) {std::string_view (start, position_), TokenType::INVALID};
    }
    error = error || !std::isalpha(*position_);
    position_++;
  }
  if (start == position_) { //if empty word
    ++position_;
    return (Token) {{}, TokenType::INVALID};
  }
  std::string_view word(start, position_);
  ++position_;
  return (Token) {word, error ? TokenType::INVALID : TokenType::WORD};
}


std::optional<Token> Tokenizer::parseNumberToken(){
  auto start = position_;
  while (std::isdigit(*position_) && position_ != input_.cend()) ++position_;

  return (Token) {std::string_view (start, position_), TokenType::NUMBER};

}


std::optional<Token> Tokenizer::parseSymbolToken() {
  ++position_;
  switch (*(position_ - 1)) {
    case '(': return (Token) {std::string_view (position_ - 1, position_), TokenType::LEFT_PAREN};
    case ')': return (Token) {std::string_view (position_ - 1, position_), TokenType::RIGHT_PAREN};
    case ',': return (Token) {std::string_view (position_ - 1, position_), TokenType::COMMA};
    default: break; 
  }
  return (Token) {std::string_view (position_ - 1, position_), TokenType::INVALID};
}



std::optional<Token> Tokenizer::parseKeywordToken() {
  std::string_view word;
  TokenType possibleToken;
  auto start = position_;
  switch (*start) {
    case 'n': 
      word = "not";
      possibleToken = TokenType::NOT;
      break;
    case 'o': 
      word = "or";
      possibleToken = TokenType::OR;
      break;
    case 'd': 
      word = "descending";
      possibleToken = TokenType::ORDER_SPECIFIER;
      break;
    case 'a':
      word = *(start + 1) == 'n' ? "and" : "ascending";
      possibleToken = *(start + 1) == 'n' ? TokenType::AND : TokenType::ORDER_SPECIFIER;
      break;
    default: word = {}; break;
  }
  if (word.empty()) {
    movePointerToNextToken();
    return (Token) {std::string_view (start, position_), TokenType::INVALID};
  }
  auto test_it = word.cbegin();
  while (test_it != word.cend()) {
    if (*(test_it++) != *position_) {
      movePointerToNextToken();
      return (Token) {std::string_view (start, position_), TokenType::INVALID};
    }
    ++position_;
  }
  return (Token) {std::string_view(start, position_), possibleToken};
}


std::optional<Token> Tokenizer::next_token() {
    while (position_ <= input_.cend() && std::isspace(*position_)) ++position_;
    if (position_ == input_.cend()) return {};
    auto start = position_;
    std::optional<Token> result;
    if (*start == '"') {
      result = parseWordToken();
    } else if (std::isdigit(*start)) {
      result = parseNumberToken();
    } else if (std::isalpha(*start)) {
      result = parseKeywordToken();
    } else if (*start == '\0') {
      result = {};
    } else {
      result = parseSymbolToken();
    }

    return result;
    
}

size_t Tokenizer::token_position(std::optional<Token> token) const {
    if (token) {
        return token->value.cbegin() - input_.begin();
    } else {
        return position_ - input_.begin();
    }
}


Parser::Parser(Tokenizer&& tokenizer):
    current_token_(), tokenizer_(std::move(tokenizer)) {}

ParsedQuery Parser::parse() {
    advance();
    if (!current_token_) {
      expect(TokenType::WORD); // Indicate an empty input
    }
    auto expr = parse_expr();
    std::optional<OrderRequirements> reqs = {};
    if (current_token_) {
      expect(TokenType::ORDER_SPECIFIER);
      bool ascending = *current_token_->value.cbegin() == 'a';
      advance();
      expect(TokenType::LEFT_PAREN); advance();
      expect(TokenType::WORD);
      std::string_view word = current_token_->value;
      advance();
      if (current_token_ && current_token_->type == TokenType::COMMA) {
        advance();
        expect(TokenType::NUMBER);
        uint32_t start;
        std::string_view number1 = current_token_->value;
        auto [ptr, ec] =std::from_chars(number1.data(), number1.data() + number1.size(), start);
        if (ec != std::errc()) {
          auto position = tokenizer_.token_position(current_token_);
          throw ParseException(
            "Parsing error: expected an integer in range 0-4,294,967,295, but got: " 
            + std::string(current_token_->value), position);
        }
        advance();
        expect(TokenType::COMMA);
        advance();
        expect(TokenType::NUMBER);
        uint32_t end;
        std::string_view number2 = current_token_->value;
        auto [ptr2, ec2]= std::from_chars(number2.data(), number2.data() + number2.size(), end);
        if (ec2 != std::errc()) {
          auto position = tokenizer_.token_position(current_token_);
          throw ParseException(
            "Parsing error: expected an integer in range 0-4,294,967,295, but got: " 
            + std::string(current_token_->value), position);        
        }
        reqs = OrderRequirements{ascending, word, std::pair{start, end}};
        advance();
      }
      expect(TokenType::RIGHT_PAREN);
      advance();
      if (current_token_) {
        std::cerr << "Expected end of the line, but got: " << token_type_to_string(current_token_->type) << "\n";
        return ParsedQuery{{}, {}};
      }
      if (!reqs) {
        reqs = OrderRequirements{ascending, word, {}};
      }
   }
    return ParsedQuery{std::move(expr), std::move(reqs)};
}

std::unique_ptr<Expr> Parser::parse_expr() {
    auto result = parse_not();
    if (current_token_) {
      if (current_token_->type == TokenType::AND) {
        result = parse_partial_and(std::move(result));
      } else if (current_token_->type == TokenType::OR) {
        result = parse_partial_or(std::move(result));
      }
    }
    return result;
}

std::unique_ptr<Expr> Parser::parse_not() {
    
    if (current_token_ && current_token_->type == TokenType::NOT) {
      advance();
      return std::make_unique<NotExpr>(parse_not());
    }
    return parse_parenthesed();
}

std::unique_ptr<Expr> Parser::parse_parenthesed() { 
    if (current_token_ && current_token_->type == TokenType::LEFT_PAREN) {
      advance();
      auto expr = parse_expr();
      expect(TokenType::RIGHT_PAREN);
      advance();
      return expr;  
    }
    expect(TokenType::WORD);
    auto word = std::make_unique<Word>(Word(current_token_->value));
    advance();
    return word;
}

std::unique_ptr<Expr> Parser::parse_partial_and(std::unique_ptr<Expr>&& left) {
    expect(TokenType::AND);
    advance();
    auto right_part = parse_not();
    if (current_token_ && current_token_->type == TokenType::AND) {
      return parse_partial_and(std::make_unique<AndExpr>(std::move(left), std::move(right_part)));
    } else if (current_token_ && current_token_->type == TokenType::OR) {
      expect(TokenType::AND); 
    }
    return std::make_unique<AndExpr>(std::move(left), std::move(right_part));
}

std::unique_ptr<Expr> Parser::parse_partial_or(std::unique_ptr<Expr>&& left) {
    expect(TokenType::OR);
    advance();
    auto right_part = parse_not();
    if (current_token_ && current_token_->type == TokenType::OR) {
      return parse_partial_or(std::make_unique<OrExpr>(std::move(left), std::move(right_part)));
    } else if (current_token_ && current_token_->type == TokenType::AND) {
      expect(TokenType::OR);
    }
    return std::make_unique<OrExpr>(std::move(left), std::move(right_part));
}

void Parser::expect(TokenType type) {
    if (!current_token_ || current_token_->type != type) {
        size_t position = tokenizer_.token_position(current_token_);
        throw ParseException(
            "Parsing error: expected " + token_type_to_string(type) +
            ", but got: " + (current_token_ ? token_to_string(current_token_.value()) : "(end of input)"),
            position);
    } // DELETED ADVANCE FOR ITS USELESSNESS
}

void Parser::advance() {
    current_token_ = tokenizer_.next_token();
}


ParsedQuery parse_input(std::string_view input) {
    Tokenizer tokenizer(input);
    return Parser(std::move(tokenizer)).parse();
}

std::string token_type_to_string(TokenType t) {
    switch (t) {
        case TokenType::NOT: return "not";
        case TokenType::AND: return "and";
        case TokenType::OR: return "or";
        case TokenType::LEFT_PAREN: return "left_paren";
        case TokenType::RIGHT_PAREN: return "right_paren";
        case TokenType::WORD: return "word";
        case TokenType::ORDER_SPECIFIER: return "order_specifier";
        case TokenType::COMMA: return "comma";
        case TokenType::NUMBER: return "number";
        case TokenType::INVALID: return "invalid";
        default: return "Unknown Token";
    }
}

std::string token_to_string(Token t) {
    return "{" + token_type_to_string(t.type) + ", \"" + std::string(t.value) + "\"}";
}

}
