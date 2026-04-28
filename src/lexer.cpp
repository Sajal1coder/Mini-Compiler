#include "lexer.hpp"

#include <cctype>
#include <stdexcept>
#include <unordered_map>

namespace mc {

std::string to_string(TokenType t) {
  switch (t) {
  case TokenType::End: return "End";
  case TokenType::Identifier: return "Identifier";
  case TokenType::Number: return "Number";
  case TokenType::KwInt: return "KwInt";
  case TokenType::KwFloat: return "KwFloat";
  case TokenType::KwIf: return "KwIf";
  case TokenType::KwElse: return "KwElse";
  case TokenType::KwWhile: return "KwWhile";
  case TokenType::KwFor: return "KwFor";
  case TokenType::KwReturn: return "KwReturn";
  case TokenType::Plus: return "Plus";
  case TokenType::Minus: return "Minus";
  case TokenType::Star: return "Star";
  case TokenType::Slash: return "Slash";
  case TokenType::Percent: return "Percent";
  case TokenType::Assign: return "Assign";
  case TokenType::Eq: return "Eq";
  case TokenType::Ne: return "Ne";
  case TokenType::Lt: return "Lt";
  case TokenType::Gt: return "Gt";
  case TokenType::Le: return "Le";
  case TokenType::Ge: return "Ge";
  case TokenType::LParen: return "LParen";
  case TokenType::RParen: return "RParen";
  case TokenType::LBrace: return "LBrace";
  case TokenType::RBrace: return "RBrace";
  case TokenType::Comma: return "Comma";
  case TokenType::Semicolon: return "Semicolon";
  }
  return "Unknown";
}

bool Lexer::is_at_end() const { return pos_ >= source_.size(); }
char Lexer::peek(int offset) const {
  if (offset < 0) return '\0';
  size_t i = pos_ + static_cast<size_t>(offset);
  return i < source_.size() ? source_[i] : '\0';
}
char Lexer::advance() {
  char c = peek();
  ++pos_;
  if (c == '\n') {
    ++line_;
    col_ = 1;
  } else {
    ++col_;
  }
  return c;
}
bool Lexer::match(char expected) {
  if (peek() != expected) return false;
  advance();
  return true;
}

Token Lexer::make_token(TokenType type, std::string lexeme, int line, int col) const {
  return Token{type, std::move(lexeme), line, col};
}

void Lexer::skip_whitespace_and_comments() {
  while (!is_at_end()) {
    char c = peek();
    if (std::isspace(static_cast<unsigned char>(c))) {
      advance();
    } else if (c == '/' && peek(1) == '/') {
      while (!is_at_end() && peek() != '\n') advance();
    } else {
      break;
    }
  }
}

std::vector<Token> Lexer::tokenize() {
  std::vector<Token> out;
  static const std::unordered_map<std::string, TokenType> keywords = {
      {"int", TokenType::KwInt},     {"float", TokenType::KwFloat},
      {"if", TokenType::KwIf},       {"else", TokenType::KwElse},
      {"while", TokenType::KwWhile}, {"for", TokenType::KwFor},
      {"return", TokenType::KwReturn}};

  while (!is_at_end()) {
    skip_whitespace_and_comments();
    if (is_at_end()) break;

    int line = line_;
    int col = col_;
    char c = advance();

    if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
      std::string ident(1, c);
      while (std::isalnum(static_cast<unsigned char>(peek())) || peek() == '_') ident += advance();
      auto it = keywords.find(ident);
      out.push_back(make_token(it == keywords.end() ? TokenType::Identifier : it->second, ident, line, col));
      continue;
    }

    if (std::isdigit(static_cast<unsigned char>(c))) {
      std::string n(1, c);
      while (std::isdigit(static_cast<unsigned char>(peek()))) n += advance();
      out.push_back(make_token(TokenType::Number, n, line, col));
      continue;
    }

    switch (c) {
    case '+': out.push_back(make_token(TokenType::Plus, "+", line, col)); break;
    case '-': out.push_back(make_token(TokenType::Minus, "-", line, col)); break;
    case '*': out.push_back(make_token(TokenType::Star, "*", line, col)); break;
    case '/': out.push_back(make_token(TokenType::Slash, "/", line, col)); break;
    case '%': out.push_back(make_token(TokenType::Percent, "%", line, col)); break;
    case '(': out.push_back(make_token(TokenType::LParen, "(", line, col)); break;
    case ')': out.push_back(make_token(TokenType::RParen, ")", line, col)); break;
    case '{': out.push_back(make_token(TokenType::LBrace, "{", line, col)); break;
    case '}': out.push_back(make_token(TokenType::RBrace, "}", line, col)); break;
    case ',': out.push_back(make_token(TokenType::Comma, ",", line, col)); break;
    case ';': out.push_back(make_token(TokenType::Semicolon, ";", line, col)); break;
    case '=':
      if (match('=')) out.push_back(make_token(TokenType::Eq, "==", line, col));
      else out.push_back(make_token(TokenType::Assign, "=", line, col));
      break;
    case '!':
      if (match('=')) out.push_back(make_token(TokenType::Ne, "!=", line, col));
      else throw std::runtime_error("Unexpected '!' at line " + std::to_string(line));
      break;
    case '<':
      if (match('=')) out.push_back(make_token(TokenType::Le, "<=", line, col));
      else out.push_back(make_token(TokenType::Lt, "<", line, col));
      break;
    case '>':
      if (match('=')) out.push_back(make_token(TokenType::Ge, ">=", line, col));
      else out.push_back(make_token(TokenType::Gt, ">", line, col));
      break;
    default:
      throw std::runtime_error("Unexpected character at line " + std::to_string(line));
    }
  }

  out.push_back(make_token(TokenType::End, "", line_, col_));
  return out;
}

} // namespace mc
