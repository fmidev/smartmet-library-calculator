// ======================================================================
/*!
 * \file
 * \brief Interface of class TextGen::DefaultAcceptor
 */
// ======================================================================

#pragma once

#include "Acceptor.h"

namespace TextGen
{
class DefaultAcceptor : public Acceptor
{
 public:
  bool accept(float theValue) const override;
  Acceptor* clone() const override;

};  // class DefaultAcceptor
}  // namespace TextGen

// ======================================================================
