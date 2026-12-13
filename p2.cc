#ifndef EXPR_TYPE_CHECK_HPP
#define EXPR_TYPE_CHECK_HPP

#include "expr.hpp"

class TypeCheckVisitor : public ExprNodeVisitor {
  static bool isNumeric(ExprType type) {
    return type == ExprType::Integer || type == ExprType::Float;
  }

  static ExprType arithmeticResult(ExprType lhs, ExprType rhs) {
    if (!isNumeric(lhs) || !isNumeric(rhs)) {
      return ExprType::ErrorType;
    }
    return lhs == ExprType::Integer && rhs == ExprType::Integer
               ? ExprType::Integer
               : ExprType::Float;
  }

  static ExprType equalityResult(ExprType lhs, ExprType rhs) {
    if (lhs == rhs && (lhs == ExprType::Boolean || isNumeric(lhs))) {
      return ExprType::Boolean;
    }
    if (isNumeric(lhs) && isNumeric(rhs)) {
      return ExprType::Boolean;
    }
    return ExprType::ErrorType;
  }

  static ExprType conditionalResult(ExprType condition, ExprType lhs,
                                    ExprType rhs) {
    if (condition != ExprType::Boolean) {
      return ExprType::ErrorType;
    }
    if (lhs == rhs && (lhs == ExprType::Boolean || isNumeric(lhs))) {
      return lhs;
    }
    if (isNumeric(lhs) && isNumeric(rhs)) {
      return ExprType::Float;
    }
    return ExprType::ErrorType;
  }

  static bool hasError(ExprType lhs, ExprType rhs) {
    return lhs == ExprType::ErrorType || rhs == ExprType::ErrorType;
  }

public:
  void visit(Variable &v) override {
    // A variable's type is assigned when it is created.
    (void)v;
  }

  void visit(IntegerConstant &c) override { (void)c; }
  void visit(FloatConstant &c) override { (void)c; }
  void visit(BooleanConstant &c) override { (void)c; }

  void visit(UnaryArithOp &u) override {
    u.getOperand().accept(*this);
    const ExprType operand = u.getOperand().getType();
    if (operand == ExprType::ErrorType) {
      u.setType(ExprType::ErrorType);
    } else if (isNumeric(operand)) {
      u.setType(operand);
    } else {
      u.setType(ExprType::ErrorType);
    }
  }

  void visit(LogicalNotOp &u) override {
    u.getOperand().accept(*this);
    u.setType(u.getOperand().getType() == ExprType::Boolean
                  ? ExprType::Boolean
                  : ExprType::ErrorType);
  }

  void visit(BinaryArithOp &b) override {
    b.getLHS().accept(*this);
    b.getRHS().accept(*this);
    const ExprType lhs = b.getLHS().getType();
    const ExprType rhs = b.getRHS().getType();
    b.setType(hasError(lhs, rhs) ? ExprType::ErrorType
                                 : arithmeticResult(lhs, rhs));
  }

  void visit(EqualityOp &b) override {
    b.getLHS().accept(*this);
    b.getRHS().accept(*this);
    const ExprType lhs = b.getLHS().getType();
    const ExprType rhs = b.getRHS().getType();
    b.setType(hasError(lhs, rhs) ? ExprType::ErrorType
                                 : equalityResult(lhs, rhs));
  }

  void visit(RelationalOp &b) override {
    b.getLHS().accept(*this);
    b.getRHS().accept(*this);
    const ExprType lhs = b.getLHS().getType();
    const ExprType rhs = b.getRHS().getType();
    b.setType(!hasError(lhs, rhs) && isNumeric(lhs) && isNumeric(rhs)
                  ? ExprType::Boolean
                  : ExprType::ErrorType);
  }

  void visit(BinaryLogicalOp &b) override {
    b.getLHS().accept(*this);
    b.getRHS().accept(*this);
    const ExprType lhs = b.getLHS().getType();
    const ExprType rhs = b.getRHS().getType();
    b.setType(lhs == ExprType::Boolean && rhs == ExprType::Boolean
                  ? ExprType::Boolean
                  : ExprType::ErrorType);
  }

  void visit(ConditionalOp &c) override {
    c.getCondition().accept(*this);
    c.getExprTrue().accept(*this);
    c.getExprFalse().accept(*this);

    const ExprType condition = c.getCondition().getType();
    const ExprType lhs = c.getExprTrue().getType();
    const ExprType rhs = c.getExprFalse().getType();
    if (condition == ExprType::ErrorType || lhs == ExprType::ErrorType ||
        rhs == ExprType::ErrorType) {
      c.setType(ExprType::ErrorType);
    } else {
      c.setType(conditionalResult(condition, lhs, rhs));
    }
  }
};

/// @brief Performs type checking on the expression @c expr, including all of
/// its subexpressions.
/// @param expr The expression, which is the root of the AST.
inline void typeCheck(Expr &expr) {
  TypeCheckVisitor visitor;
  expr.accept(visitor);
}

#endif // EXPR_TYPE_CHECK_HPP
