#include "AnalysisSources.h"
#include "MaximumCalculator.h"
#include "MaximumWindFunctionAnalyzer.h"
#include "NullAcceptor.h"
#include "NullPeriodGenerator.h"
#include "RangeAcceptor.h"
#include "RegularFunctionAnalyzer.h"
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

// ----------------------------------------------------------------------
/*!
 * \brief Percentage as the area function of a point is 0 or 100, not the value at the point
 *
 * A point is an area of one point: the share of the area where the value passes the test
 * is all or nothing. The analyzers used to ignore the area function for a point and returned
 * the value itself as the percentage.
 */
// ----------------------------------------------------------------------

template <typename Analyzer>
std::string percentage_at_point(const char* theName, const char* theParameter, float theValue)
{
  NullPeriodGenerator periods(period());

  for (int above = 0; above < 2; above++)
  {
    // The value at the point passes the first test and fails the second one
    const float limit = (above == 0 ? theValue - 1 : theValue + 1);
    RangeAcceptor tester;
    tester.lowerLimit(limit);

    Analyzer analyzer(Percentage, Maximum, Maximum);
    WeatherResult result = analyzer.analyze(theSources,
                                            Forecast,
                                            WeatherArea(thePoint),
                                            periods,
                                            NullAcceptor(),
                                            NullAcceptor(),
                                            tester,
                                            "test",
                                            theParameter);

    const float expected = (above == 0 ? 100 : 0);
    if (result.value() != expected)
      return std::string(theName) + ": the percentage at a point with the value " +
             lexical_cast<string>(theValue) + " and the lower limit " +
             lexical_cast<string>(limit) + " is " +
             lexical_cast<string>(result.value()) + " instead of " +
             lexical_cast<string>(expected);
  }

  // A value which the area acceptor rejects is not part of the area
  RangeAcceptor rejector;
  rejector.lowerLimit(theValue + 1);
  Analyzer analyzer(Percentage, Maximum, Maximum);
  WeatherResult result = analyzer.analyze(theSources,
                                          Forecast,
                                          WeatherArea(thePoint),
                                          periods,
                                          rejector,
                                          NullAcceptor(),
                                          NullAcceptor(),
                                          "test",
                                          theParameter);
  if (result.value() != kFloatMissing)
    return std::string(theName) + ": the percentage of a rejected value is " +
           lexical_cast<string>(result.value()) + " instead of missing";

  return "";
}

void percentage_point()
{
  // The maximum temperature at the point
  NFmiFastQueryInfo q(theQD.get());
  q.First();
  q.Location(thePoint);
  q.Param(kFmiTemperature);
  const WeatherPeriod p = period();
  float temperature = kFloatMissing;
  for (q.ResetTime(); q.NextTime();)
  {
    TextGenPosixTime t = q.Time();
    if (t < p.utcStartTime() || t > p.utcEndTime())
      continue;
    if (temperature == kFloatMissing || q.FloatValue() > temperature)
      temperature = q.FloatValue();
  }

  // The value itself must not look like a valid percentage by accident
  if (temperature == kFloatMissing || temperature == 0 || temperature == 100)
    TEST_FAILED("the test is useless, the temperature is " + lexical_cast<string>(temperature));

  std::string msg =
      percentage_at_point<RegularFunctionAnalyzer>("regular", "Temperature", temperature);
  if (!msg.empty())
    TEST_FAILED(msg);

  msg = percentage_at_point<MaximumWindFunctionAnalyzer>(
      "maximumwind", "maximumwind", expected_maximum(false, false));
  if (!msg.empty())
    TEST_FAILED(msg);

  msg = percentage_at_point<WindChillFunctionAnalyzer>(
      "windchill", "windchill", expected_maximum(false, true));
  if (!msg.empty())
    TEST_FAILED(msg);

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
    TEST(percentage_point);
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
