#include <ciso646>
#include <iostream>
#include <regex>
#include <sstream>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
#include <cmath>

using std::vector;
using std::string;

//-------------------------------------------------------------------------------------------------
// throw error( "You ", profanity, "ed up!" );  // Don't mess up, okay?
//-------------------------------------------------------------------------------------------------
#include <exception>
#include <stdexcept>
template <typename...Args> std::runtime_error error( Args...args )
{
  return std::runtime_error( (std::ostringstream{} << ... << args).str() );
};

//-------------------------------------------------------------------------------------------------
// Stack
//-------------------------------------------------------------------------------------------------
// Let us co-opt a vector for our stack type.
// C++ pedants: no splicing possible == totally okay to do this.
//
// Note: C++ provides a more appropriate std::stack class, except that the task requires us to
// be able to display its contents, and that kind of access is an expressly non-stack behavior.

template <typename T> struct stack : public std::vector <T>
{
  using base_type = std::vector <T> ;
  T        push ( const T& x ) { base_type::push_back( x ); return x; }
  const T& top  ()             { return base_type::back(); }
  T        pop  ()             { T x = std::move( top() ); base_type::pop_back(); return x; }
  bool     empty()             { return base_type::empty(); }
};

//-------------------------------------------------------------------------------------------------
using Number = double;
using Token = string;
//-------------------------------------------------------------------------------------------------
// Numbers are already too awesome to need extra diddling.

//-------------------------------------------------------------------------------------------------
// Operators
//-------------------------------------------------------------------------------------------------
using Operator_Name = string;
using Precedence    = int;
enum class Associates { none, left_to_right, right_to_left };

struct Operator_Info { Precedence precedence; Associates associativity; };

std::unordered_map <Operator_Name, Operator_Info>  Operators =
{
  { "^", { 4, Associates::right_to_left } },
  { "*", { 3, Associates::left_to_right } },
  { "/", { 3, Associates::left_to_right } },
  { "+", { 2, Associates::left_to_right } },
  { "-", { 2, Associates::left_to_right } },
};

Precedence precedence   ( const Operator_Name& op ) { return Operators[ op ].precedence; }
Associates associativity( const Operator_Name& op ) { return Operators[ op ].associativity; }

//-------------------------------------------------------------------------------------------------
using Token = string;
//-------------------------------------------------------------------------------------------------
bool is_number           ( const Token& t ) { return regex_match( t, std::regex{ R"z((\d+(\.\d*)?|\.\d+)([Ee][\+\-]?\d+)?)z" } ); }
bool is_operator         ( const Token& t ) { return Operators.count( t ); }
bool is_open_parenthesis ( const Token& t ) { return t == "("; }
bool is_close_parenthesis( const Token& t ) { return t == ")"; }
bool is_parenthesis      ( const Token& t ) { return is_open_parenthesis( t ) or is_close_parenthesis( t ); }


class Calculator {
public:
    double evaluate(const std::string& expr) {
        auto tokens = tokenize(expr); // convert string -> tokens
        auto postfix = parse(tokens); // infix to postfix
        return evaluate_postfix(postfix);
    }

private:
    // tokenizer
    vector<Token> tokenize(const string& expr) {
        vector<Token> tokens;
        string number;
        for (char c : expr) {
            if (isspace(c)) continue;
            if (isdigit(c) || c == '.') {
                number += c;
            } else {
                if (!number.empty()) {
                    tokens.push_back(number);
                    number.clear();
                }
                if (c == '(' || c == ')' || c == '+' || c == '-' || c == '*' || c == '/' || c == '^')
                    tokens.push_back(string(1, c));
            }
        }
        if (!number.empty()) tokens.push_back(number);
        return tokens;
    }

    vector<Token> parse(const vector<Token>& tokens) {
        vector<Token> output;
        stack<Token> stack;
        for (auto token : tokens) {
            if (is_number(token)) {
                output.push_back(token);
            } else if (is_operator(token) || is_parenthesis(token)) {
                if (!is_open_parenthesis(token)) {
                    while (!stack.empty() &&
                        ((is_close_parenthesis(token) && !is_open_parenthesis(stack.top()))
                        || (precedence(stack.top()) > precedence(token))
                        || ((precedence(stack.top()) == precedence(token))
                            && (associativity(token) == Associates::left_to_right)))) {
                        output.push_back(stack.pop());
                    }
                    if (is_close_parenthesis(token)) stack.pop(); // pop the '('
                }
                if (!is_close_parenthesis(token)) stack.push(token);
            } else {
                throw error("unexpected token: ", token);
            }
        }
        while (!stack.empty()) output.push_back(stack.pop());
        return output;
    }

    Number evaluate_postfix(const vector<Token>& rpn_expr) {
        stack<Number> num_stack;
        for (const auto& token : rpn_expr) {
            if (is_number(token)) {
                num_stack.push(std::stod(token));
            } else if (is_operator(token)) {
                Number right = num_stack.pop();
                Number left = num_stack.pop();
                if (token == "+") num_stack.push(left + right);
                else if (token == "-") num_stack.push(left - right);
                else if (token == "*") num_stack.push(left * right);
                else if (token == "/") num_stack.push(left / right);
                else if (token == "^") num_stack.push(pow(left, right));
                else throw error("Unknown operator: ", token);
            }
        }
        if (num_stack.size() != 1) throw error("Invalid RPN expression");
        return num_stack.pop();
    }
};





//-------------------------------------------------------------------------------------------------
int main() {
    Calculator calculator;
    std::cout << calculator.evaluate("2 + 5") << std::endl;         // 7
    std::cout << calculator.evaluate("3 + 6 * 5") << std::endl;     // 33
    std::cout << calculator.evaluate("4 * (2 + 3)") << std::endl;   // 20
    std::cout << calculator.evaluate("(7 + 9) / 8") << std::endl;   // 2
}




//credit to https://rosettacode.org/wiki/Parsing/Shunting-yard_algorithm#C++, pulled a lot of code from there
