#include "AnalysisSources.h"
#include "MaximumCalculator.h"
#include "MaximumWindFunctionAnalyzer.h"
#include "NullAcceptor.h"
#include "NullPeriodGenerator.h"
#include "Settings.h"
#include "TextGenPosixTime.h"
#include "UserWeatherSource.h"
#include "WeatherArea.h"
#include "WeatherDataType.h"
#include "WeatherFunction.h"
#include "WeatherPeriod.h"
#include "WeatherResult.h"
#include "WindChillFunctionAnalyzer.h"
#include <boost/lexical_cast.hpp>
#include <newbase/NFmiFastQueryInfo.h>
#include <newbase/NFmiMetMath.h>
#include <newbase/NFmiParameterName.h>
#include <newbase/NFmiPoint.h>
#include <newbase/NFmiQueryData.h>
#include <regression/tframe.h>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <memory>
#include <string>

using namespace std;
using namespace boost;
using namespace TextGen;

namespace FunctionAnalyzerTest
{
std::shared_ptr<NFmiQueryData> theQD;
AnalysisSources theSources;

// Helsinki, far away from the first grid point at 6E 51.3N
const NFmiPoint thePoint(25, 60);

WeatherPeriod period()
{
  return WeatherPeriod(TextGenPosixTime(2003, 8, 15, 12), TextGenPosixTime(2003, 8, 15, 18));
}

// The maximum of the given parameter over the period at the grid point nearest to the given
// point, or at the first grid point. If theWindChillFlag is set, the wind chill is used instead.

float expected_maximum(bool theFirstPointFlag, bool theWindChillFlag)
{
  NFmiFastQueryInfo q(theQD.get());
  q.First();
  if (!theFirstPointFlag && !q.Location(thePoint))
    throw runtime_error("Failed to set the location");

  const WeatherPeriod p = period();
  float result = kFloatMissing;
  for (q.ResetTime(); q.NextTime();)
  {
    TextGenPosixTime t = q.Time();
    if (t < p.utcStartTime() || t > p.utcEndTime())
      continue;
    q.Param(kFmiWindSpeedMS);
    float value = q.FloatValue();
    if (theWindChillFlag)
    {
      q.Param(kFmiTemperature);
      value = FmiWindChill(value, q.FloatValue());
    }
    else
      value *= 1.05;  // no HourlyMaximumWindSpeed in the data, see MaximumWindQueryInfo
    if (result == kFloatMissing || value > result)
      result = value;
  }
  return result;
}

// ----------------------------------------------------------------------
/*!
 * \brief MaximumWind for a point must be the value at the point
 */
// ----------------------------------------------------------------------

void maximumwind_point()
{
  MaximumWindFunctionAnalyzer analyzer(Maximum, Maximum, Maximum);
  NullPeriodGenerator periods(period());

  WeatherResult result = analyzer.analyze(theSources,
                                          Forecast,
                                          WeatherArea(thePoint),
                                          periods,
                                          NullAcceptor(),
                                          NullAcceptor(),
                                          NullAcceptor(),
                                          "test",
                                          "maximumwind");

  const float expected = expected_maximum(false, false);
  const float wrong = expected_maximum(true, false);

  if (std::abs(expected - wrong) < 0.1)
    TEST_FAILED("the test is useless, the first grid point has the same value as the point");

  if (std::abs(result.value() - expected) > 0.01)
    TEST_FAILED("maximum wind at point failed, got " + lexical_cast<string>(result.value()) +
                " instead of " + lexical_cast<string>(expected) + " (first grid point has " +
                lexical_cast<string>(wrong) + ")");

  TEST_PASSED();
}

// ----------------------------------------------------------------------
/*!
 * \brief WindChill for a point must be the value at the point
 */
// ----------------------------------------------------------------------

void windchill_point()
{
  WindChillFunctionAnalyzer analyzer(Maximum, Maximum, Maximum);
  NullPeriodGenerator periods(period());

  WeatherResult result = analyzer.analyze(theSources,
                                          Forecast,
                                          WeatherArea(thePoint),
                                          periods,
                                          NullAcceptor(),
                                          NullAcceptor(),
                                          NullAcceptor(),
                                          "test",
                                          "windchill");

  const float expected = expected_maximum(false, true);
  const float wrong = expected_maximum(true, true);

  if (std::abs(expected - wrong) < 0.1)
    TEST_FAILED("the test is useless, the first grid point has the same value as the point");

  if (std::abs(result.value() - expected) > 0.01)
    TEST_FAILED("wind chill at point failed, got " + lexical_cast<string>(result.value()) +
                " instead of " + lexical_cast<string>(expected) + " (first grid point has " +
                lexical_cast<string>(wrong) + ")");

  TEST_PASSED();
}

//! The actual test driver
class tests : public tframe::tests
{
  //! Overridden message separator
  virtual const char* error_message_prefix() const { return "\n\t"; }
  //! Main test suite
  void test(void)
  {
    TEST(maximumwind_point);
    TEST(windchill_point);
  }

};  // class tests

}  // namespace FunctionAnalyzerTest

int main(void)
{
  cout << endl << "FunctionAnalyzer tester" << endl << "=======================" << endl;

  FunctionAnalyzerTest::theQD.reset(new NFmiQueryData("data/skandinavia_pinta.sqd"));

  std::shared_ptr<UserWeatherSource> source(new UserWeatherSource());
  source->insert("testdata", FunctionAnalyzerTest::theQD);
  FunctionAnalyzerTest::theSources.setWeatherSource(source);
  Settings::set("textgen::default_forecast", "testdata");

  FunctionAnalyzerTest::tests t;
  return t.run();
}
