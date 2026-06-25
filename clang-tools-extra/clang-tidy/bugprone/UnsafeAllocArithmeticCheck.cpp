//===--- UnsafeAllocArithmeticCheck.cpp - clang-tidy ----------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "UnsafeAllocArithmeticCheck.h"
#include "clang/AST/ASTContext.h"
#include "clang/ASTMatchers/ASTMatchFinder.h"
#include "clang/Lex/Lexer.h"

using namespace clang::ast_matchers;

namespace clang::tidy::bugprone {

void UnsafeAllocArithmeticCheck::registerMatchers(MatchFinder *Finder) {
  // Match a multiplication expression in the size argument position.
  // ignoringParenImpCasts handles implicit integer promotions (e.g. int→size_t)
  // that wrap the BinaryOperator before it is passed to the allocation function.
  const auto MulArg =
      ignoringParenImpCasts(binaryOperator(hasOperatorName("*")).bind("mul"));

  Finder->addMatcher(
      callExpr(callee(functionDecl(hasAnyName("::malloc", "std::malloc"))),
               hasArgument(0, MulArg))
          .bind("malloc_call"),
      this);

  Finder->addMatcher(
      callExpr(callee(functionDecl(hasAnyName("::realloc", "std::realloc"))),
               hasArgument(1, MulArg))
          .bind("realloc_call"),
      this);
}

static bool operandIsMultiplication(const Expr *E) {
  const auto *BO = dyn_cast<BinaryOperator>(E->IgnoreParenImpCasts());
  return BO && BO->getOpcode() == BO_Mul;
}

void UnsafeAllocArithmeticCheck::check(
    const MatchFinder::MatchResult &Result) {
  const auto *MulExpr = Result.Nodes.getNodeAs<BinaryOperator>("mul");
  const auto *MallocCall = Result.Nodes.getNodeAs<CallExpr>("malloc_call");
  const auto *ReallocCall = Result.Nodes.getNodeAs<CallExpr>("realloc_call");
  assert((MallocCall || ReallocCall) && MulExpr);

  // Skip compile-time constant expressions — they cannot overflow at runtime.
  if (MulExpr->isIntegerConstantExpr(*Result.Context))
    return;

  if (ReallocCall) {
    const FunctionDecl *Callee = ReallocCall->getDirectCallee();
    assert(Callee);
    diag(ReallocCall->getBeginLoc(),
         "integer multiplication in size argument of %0() may overflow; "
         "consider using a checked multiplication or 'reallocarray()'")
        << Callee->getName();
    return;
  }

  const FunctionDecl *Callee = MallocCall->getDirectCallee();
  assert(Callee);

  bool IsStd = false;
  if (const auto *NS = dyn_cast<NamespaceDecl>(Callee->getDeclContext()))
    IsStd = NS->isStdNamespace();
  const std::string CallocName = IsStd ? "std::calloc" : "calloc";

  auto Diag = diag(MallocCall->getBeginLoc(),
                   "integer multiplication in call to %0() may overflow; "
                   "use %1() to perform a checked allocation")
              << Callee->getName() << CallocName;

  // Offer a fix-it only for a simple (non-chained) multiplication whose
  // source locations are not inside a macro expansion.
  const bool IsChained = operandIsMultiplication(MulExpr->getLHS()) ||
                         operandIsMultiplication(MulExpr->getRHS());
  if (IsChained || MallocCall->getBeginLoc().isMacroID() ||
      MulExpr->getOperatorLoc().isMacroID())
    return;

  const SourceManager &SM = *Result.SourceManager;
  const LangOptions &LO = getLangOpts();

  StringRef LHSText = Lexer::getSourceText(
      CharSourceRange::getTokenRange(MulExpr->getLHS()->getSourceRange()),
      SM, LO);
  StringRef RHSText = Lexer::getSourceText(
      CharSourceRange::getTokenRange(MulExpr->getRHS()->getSourceRange()),
      SM, LO);
  if (LHSText.empty() || RHSText.empty())
    return;

  SourceLocation CallEnd =
      Lexer::getLocForEndOfToken(MallocCall->getEndLoc(), 0, SM, LO);
  CharSourceRange CallRange =
      CharSourceRange::getCharRange(MallocCall->getBeginLoc(), CallEnd);
  Diag << FixItHint::CreateReplacement(
      CallRange, CallocName + "(" + LHSText.str() + ", " + RHSText.str() + ")");
}

} // namespace clang::tidy::bugprone
