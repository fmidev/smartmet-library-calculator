// ======================================================================
/*!
 * \file WindChillQueryInfo.h
 * \brief Interface of class WindChillQueryInfo
 */
// ======================================================================

#pragma once

#include <newbase/NFmiFastQueryInfo.h>

class WindChillQueryInfo : public NFmiFastQueryInfo
{
 public:
  WindChillQueryInfo(const NFmiFastQueryInfo& theInfo);

  float GetFloatValue(unsigned long theIndex) const override;

  // The value at the current location and time, also for a point (not only for index access)
  float FloatValue() const override { return GetFloatValue(Index()); }

  using NFmiFastQueryInfo::FloatValue;

 private:
  long itsParameterOffset;
};
