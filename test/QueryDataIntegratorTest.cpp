#include "ListedPeriodGenerator.h"
#include "MaximumCalculator.h"
#include "MeanCalculator.h"
#include "MinimumCalculator.h"
#include "QueryDataIntegrator.h"
#include "SumCalculator.h"
#include "TextGenPosixTime.h"
#include "WeatherPeriod.h"
#include <boost/lexical_cast.hpp>
#include <newbase/NFmiFastQueryInfo.h>
#include <newbase/NFmiIndexMask.h>
#include <newbase/NFmiIndexMaskSource.h>
#include <newbase/NFmiIndexMaskTools.h>
#include <newbase/NFmiMetTime.h>
#include <newbase/NFmiParameterName.h>
#include <newbase/NFmiPoint.h>
#include <newbase/NFmiQueryData.h>
#include <newbase/NFmiQueryInfo.h>
#include <newbase/NFmiSvgPath.h>
#include <regression/tframe.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>

class NFmiGrid;

using namespace std;
using namespace boost;
using namespace TextGen;
using namespace TextGen::QueryDataIntegrator;

namespace QueryDataIntegratorTest
{
std::shared_ptr<NFmiQueryData> theQD;
const NFmiGrid* theGrid;

NFmiSvgPath theArea;

void read_querydata(const std::string& theFilename)
{
  theQD.reset(new NFmiQueryData(theFilename));
  theGrid = theQD.get()->Info()->Grid();
}

void read_svg()
{
  std::ifstream input("data/uusimaa.svg", std::ios::in);
  input >> theArea;
  input.close();
}

// ----------------------------------------------------------------------
/*!
 * \brief Test Integrate() over time
 */
// ----------------------------------------------------------------------

void integrate_time(void)
{
  using namespace std;

  NFmiFastQueryInfo q = NFmiFastQueryInfo(theQD.get());
  q.First();
  q.Param(kFmiTemperature);
  TextGenPosixTime time1 = q.Time();
  TextGenPosixTime time2 = time1;
  //	NFmiMetTime time2 = time1;
  time2.ChangeByHours(10);

  {
    MaximumCalculator modifier;
    float result = Integrate(q, time1, time2, modifier);
    float expected = 24.55971;

    if (std::abs(result - expected) > 0.1)
      TEST_FAILED("max over time failed, got result " + lexical_cast<string>(result) +
                  " instead of " + lexical_cast<string>(expected));
  }

  {
    MinimumCalculator modifier;
    float result = Integrate(q, time1, time2, modifier);
    float expected = 16.02036;

    if (std::abs(result - expected) > 0.1)
      TEST_FAILED("min over time failed, got result " + lexical_cast<string>(result) +
                  " instead of " + lexical_cast<string>(expected));
  }

  {
    SumCalculator modifier;
    float result = Integrate(q, time1, time2, modifier);
    float expected = 219.6678;

    if (std::abs(result - expected) > 0.1)
      TEST_FAILED("sum over time failed, got result " + lexical_cast<string>(result) +
                  " instead of " + lexical_cast<string>(expected));
  }

  {
    MeanCalculator modifier;
    float result = Integrate(q, time1, time2, modifier);
    float expected = 19.9698;

    if (std::abs(result - expected) > 0.1)
      TEST_FAILED("average over time failed, got result " + lexical_cast<string>(result) +
                  " instead of " + lexical_cast<string>(expected));
  }

  TEST_PASSED();
}

// ----------------------------------------------------------------------
/*!
 * \brief Test Integrate() over time and space at the end of the data
 *
 * The last time step must be used, and a period ending after the data
 * uses the available time steps like the other integrations do
 */
// ----------------------------------------------------------------------

void integrate_time_space_at_data_end(void)
{
  using namespace std;
  using namespace TextGen::QueryDataIntegrator;
  using namespace NFmiIndexMaskTools;

  NFmiFastQueryInfo q = NFmiFastQueryInfo(theQD.get());
  q.First();
  q.Param(kFmiTemperature);
  q.LastTime();
  const NFmiMetTime lasttime = q.Time();
  NFmiMetTime time1 = lasttime;
  time1.ChangeByHours(-3);
  NFmiMetTime time3 = lasttime;
  time3.ChangeByHours(24);

  NFmiIndexMask helsinki = MaskDistance(*theGrid, NFmiPoint(25, 60), 50);

  for (const auto& time2 : {lasttime, time3})
  {
    // The sum of all values does not depend on the order of the integrations

    SumCalculator spacemodifier;
    SumCalculator timemodifier;
    const float expected = Integrate(q, helsinki, spacemodifier, time1, time2, timemodifier);
    const float result = Integrate(q, time1, time2, timemodifier, helsinki, spacemodifier);

    if (expected == kFloatMissing)
      TEST_FAILED("sum over helsinki and time is missing");

    if (result == kFloatMissing || std::abs(result - expected) > 0.01)
      TEST_FAILED("sum over time and helsinki failed, got result " + lexical_cast<string>(result) +
                  " instead of " + lexical_cast<string>(expected));
  }

  TEST_PASSED();
}

// ----------------------------------------------------------------------
/*!
 * \brief Test Integrate() over time with subperiods
 *
 * Every subperiod must be used, also the last one
 */
// ----------------------------------------------------------------------

void integrate_subperiods(void)
{
  using namespace std;

  NFmiFastQueryInfo q = NFmiFastQueryInfo(theQD.get());
  q.First();
  q.Param(kFmiTemperature);

  // Two subperiods of five hours
  TextGenPosixTime time1 = q.Time();
  TextGenPosixTime time2 = time1;
  time2.ChangeByHours(5);
  TextGenPosixTime time3 = time1;
  time3.ChangeByHours(6);
  TextGenPosixTime time4 = time1;
  time4.ChangeByHours(11);

  WeatherPeriod period1(time1, time2);
  WeatherPeriod period2(time3, time4);
  ListedPeriodGenerator periods(WeatherPeriod(time1, time4));
  periods.add(period1);
  periods.add(period2);

  // At the current location

  {
    MaximumCalculator maxcalc;
    const float max1 = Integrate(q, time1, time2, maxcalc);
    const float max2 = Integrate(q, time3, time4, maxcalc);
    const float expected = (max1 + max2) / 2;

    if (std::abs(max1 - max2) < 0.5)
      TEST_FAILED("The maxima of the subperiods are too close for the test: " +
                  lexical_cast<string>(max1) + " and " + lexical_cast<string>(max2));

    MaximumCalculator subcalc;
    MeanCalculator maincalc;
    const float result = Integrate(q, periods, subcalc, maincalc);

    if (std::abs(result - expected) > 0.01)
      TEST_FAILED("mean of subperiod maxima failed, got result " + lexical_cast<string>(result) +
                  " instead of " + lexical_cast<string>(expected));
  }

  // At a given coordinate

  {
    const NFmiPoint helsinki(25, 60);

    MaximumCalculator maxcalc;
    const float max1 = Integrate(q, helsinki, time1, time2, maxcalc);
    const float max2 = Integrate(q, helsinki, time3, time4, maxcalc);
    const float expected = (max1 + max2) / 2;

    MaximumCalculator subcalc;
    MeanCalculator maincalc;
    const float result = Integrate(q, helsinki, periods, subcalc, maincalc);

    if (std::abs(result - expected) > 0.01)
      TEST_FAILED("mean of subperiod maxima at a coordinate failed, got result " +
                  lexical_cast<string>(result) + " instead of " + lexical_cast<string>(expected));
  }

  // For each grid point of an area

  {
    NFmiIndexMask mask = NFmiIndexMaskTools::MaskDistance(*theGrid, NFmiPoint(25, 60), 50);

    MaximumCalculator subcalc;
    MeanCalculator maincalc;
    std::vector<float> results;
    if (!IntegrateTime(q, periods, subcalc, maincalc, mask, results))
      TEST_FAILED("Integration over subperiods for each grid point failed");
    if (results.empty())
      TEST_FAILED("Integration over subperiods returned no grid points");

    // The first grid point of the mask
    q.First();
    q.Param(kFmiTemperature);
    q.LocationIndex(*mask.begin());
    MaximumCalculator maxcalc;
    const float max1 = Integrate(q, time1, time2, maxcalc);
    const float max2 = Integrate(q, time3, time4, maxcalc);
    const float expected = (max1 + max2) / 2;

    if (std::abs(results[0] - expected) > 0.01)
      TEST_FAILED("mean of subperiod maxima at a grid point failed, got result " +
                  lexical_cast<string>(results[0]) + " instead of " +
                  lexical_cast<string>(expected));
  }

  TEST_PASSED();
}

// ----------------------------------------------------------------------
/*!
 * \brief Test Integrate() over space
 */
// ----------------------------------------------------------------------

void integrate_space(void)
{
  using namespace std;
  using namespace TextGen::QueryDataIntegrator;
  using namespace NFmiIndexMaskTools;

  NFmiFastQueryInfo q = NFmiFastQueryInfo(theQD.get());
  q.First();
  q.Param(kFmiTemperature);

  NFmiIndexMask helsinki = MaskDistance(*theGrid, NFmiPoint(25, 60), 50);

  // too many to check manually
  NFmiIndexMask uusimaa = MaskInside(*theGrid, theArea);

  {
    MaximumCalculator modifier;
    float result = Integrate(q, helsinki, modifier);
    float expected = 16.58555;

    if (std::abs(result - expected) > 0.01)
      TEST_FAILED("maximum over helsinki failed, got result " + lexical_cast<string>(result) +
                  " instead of " + lexical_cast<string>(expected));
  }

  {
    MinimumCalculator modifier;
    float result = Integrate(q, helsinki, modifier);
    float expected = 11.56234;

    if (std::abs(result - expected) > 0.01)
      TEST_FAILED("minimum over helsinki failed, got result " + lexical_cast<string>(result) +
                  " instead of " + lexical_cast<string>(expected));
  }

  {
    MeanCalculator modifier;
    float result = Integrate(q, helsinki, modifier);
    float expected = 14.92822;

    if (std::abs(result - expected) > 0.01)
      TEST_FAILED("average over helsinki failed, got result " + lexical_cast<string>(result) +
                  " instead of " + lexical_cast<string>(expected));
  }

  {
    MaximumCalculator modifier;
    float result = Integrate(q, uusimaa, modifier);
#ifdef WGS84
    float expected = 15.3769522;
#else
    float expected = 14.86401;
#endif
    if (std::abs(result - expected) > 0.01)
      TEST_FAILED("maximum over uusimaa failed, got result " + lexical_cast<string>(result) +
                  " instead of " + lexical_cast<string>(expected));
  }

  {
    MinimumCalculator modifier;
    float result = Integrate(q, uusimaa, modifier);
    float expected = 9.620665;

    if (std::abs(result - expected) > 0.01)
      TEST_FAILED("minimum over uusimaa failed, got result " + lexical_cast<string>(result) +
                  " instead of " + lexical_cast<string>(expected));
  }

  TEST_PASSED();
}

// ----------------------------------------------------------------------
/*!
 * \brief Test Integrate() over time and space
 */
// ----------------------------------------------------------------------

void integrate_time_space(void)
{
  using namespace std;
  using namespace TextGen::QueryDataIntegrator;
  using namespace NFmiIndexMaskTools;

  NFmiFastQueryInfo q = NFmiFastQueryInfo(theQD.get());
  q.First();
  q.Param(kFmiTemperature);
  NFmiMetTime time1 = q.Time();
  NFmiMetTime time2 = time1;
  time2.ChangeByHours(10);

  NFmiIndexMask helsinki = MaskDistance(*theGrid, NFmiPoint(25, 60), 50);
  NFmiIndexMask uusimaa = MaskInside(*theGrid, theArea);

  {
    MaximumCalculator spacemodifier;
    MaximumCalculator timemodifier;
    float result = Integrate(q, helsinki, spacemodifier, time1, time2, timemodifier);

    float expected = 20.90618;

    if (std::abs(result - expected) > 00.1)
      TEST_FAILED("maximum over helsinki and time failed, got result " +
                  lexical_cast<string>(result) + " instead of " + lexical_cast<string>(expected));
  }

  {
    MinimumCalculator spacemodifier;
    MinimumCalculator timemodifier;
    float result = Integrate(q, helsinki, spacemodifier, time1, time2, timemodifier);

    float expected = 11.56234;

    if (std::abs(result - expected) > 0.01)
      TEST_FAILED("minimum over helsinki and time failed, got result " +
                  lexical_cast<string>(result) + " instead of " + lexical_cast<string>(expected));
  }

  {
    MaximumCalculator spacemodifier;
    MaximumCalculator timemodifier;
    float result = Integrate(q, uusimaa, spacemodifier, time1, time2, timemodifier);

    float expected = 20.90618;

    if (std::abs(result - expected) > 0.01)
      TEST_FAILED("maximum over uusimaa and time failed, got result " +
                  lexical_cast<string>(result) + " instead of " + lexical_cast<string>(expected));
  }

  {
    MinimumCalculator spacemodifier;
    MinimumCalculator timemodifier;
    float result = Integrate(q, uusimaa, spacemodifier, time1, time2, timemodifier);

    float expected = 9.620665;

    if (std::abs(result - expected) > 0.01)
      TEST_FAILED("minimum over uusimaa and time failed, got result " +
                  lexical_cast<string>(result) + " instead of " + lexical_cast<string>(expected));
  }

  {
    MaximumCalculator spacemodifier;
    MinimumCalculator timemodifier;
    float result = Integrate(q, helsinki, spacemodifier, time1, time2, timemodifier);

    float expected = 16.58555;

    if (std::abs(result - expected) > 00.1)
      TEST_FAILED("maxmin over helsinki and time failed, got result " +
                  lexical_cast<string>(result) + " instead of " + lexical_cast<string>(expected));
  }

  {
    MinimumCalculator spacemodifier;
    MaximumCalculator timemodifier;
    float result = Integrate(q, helsinki, spacemodifier, time1, time2, timemodifier);

    float expected = 19.25029;

    if (std::abs(result - expected) > 0.01)
      TEST_FAILED("minmax over helsinki and time failed, got result " +
                  lexical_cast<string>(result) + " instead of " + lexical_cast<string>(expected));
  }

  {
    MaximumCalculator spacemodifier;
    MinimumCalculator timemodifier;
    float result = Integrate(q, uusimaa, spacemodifier, time1, time2, timemodifier);

#ifdef WGS84
    float expected = 15.3769522;
#else
    float expected = 14.86401;
#endif

    if (std::abs(result - expected) > 0.01)
      TEST_FAILED("maxmin over uusimaa and time failed, got result " +
                  lexical_cast<string>(result) + " instead of " + lexical_cast<string>(expected));
  }

  {
    MinimumCalculator spacemodifier;
    MaximumCalculator timemodifier;
    float result = Integrate(q, uusimaa, spacemodifier, time1, time2, timemodifier);

#ifdef WGS84
    float expected = 19.4496746;
#else
    float expected = 18.1207;
#endif

    if (std::abs(result - expected) > 0.01)
      TEST_FAILED("minmax over uusimaa and time failed, got result " +
                  lexical_cast<string>(result) + " instead of " + lexical_cast<string>(expected));
  }

  TEST_PASSED();
}

// ----------------------------------------------------------------------
/*!
 * \brief Test Integrate() over space and time
 */
// ----------------------------------------------------------------------

void integrate_space_time(void)
{
  using namespace std;
  using namespace TextGen::QueryDataIntegrator;
  using namespace NFmiIndexMaskTools;

  NFmiFastQueryInfo q = NFmiFastQueryInfo(theQD.get());
  q.First();
  q.Param(kFmiTemperature);
  NFmiMetTime time1 = q.Time();
  NFmiMetTime time2 = time1;
  time2.ChangeByHours(10);

  NFmiIndexMask helsinki = MaskDistance(*theGrid, NFmiPoint(25, 60), 50);
  NFmiIndexMask uusimaa = MaskInside(*theGrid, theArea);

  {
    MaximumCalculator spacemodifier;
    MinimumCalculator timemodifier;
    float result = Integrate(q, time1, time2, timemodifier, helsinki, spacemodifier);

    float expected = 16.58555;

    if (std::abs(result - expected) > 00.1)
      TEST_FAILED("maxmin over time and helsinki failed, got result " +
                  lexical_cast<string>(result) + " instead of " + lexical_cast<string>(expected));
  }

  {
    MinimumCalculator spacemodifier;
    MaximumCalculator timemodifier;
    float result = Integrate(q, time1, time2, timemodifier, helsinki, spacemodifier);

    float expected = 19.25029;

    if (std::abs(result - expected) > 0.01)
      TEST_FAILED("minmax over time and helsinki failed, got result " +
                  lexical_cast<string>(result) + " instead of " + lexical_cast<string>(expected));
  }

  {
    MaximumCalculator spacemodifier;
    MinimumCalculator timemodifier;
    float result = Integrate(q, time1, time2, timemodifier, uusimaa, spacemodifier);

#ifdef WGS84
    float expected = 15.3769522;
#else
    float expected = 14.86401;
#endif

    if (std::abs(result - expected) > 0.01)
      TEST_FAILED("maxmin over time and uusimaa failed, got result " +
                  lexical_cast<string>(result) + " instead of " + lexical_cast<string>(expected));
  }

  {
    MinimumCalculator spacemodifier;
    MaximumCalculator timemodifier;
    float result = Integrate(q, time1, time2, timemodifier, uusimaa, spacemodifier);

#ifdef WGS84
    float expected = 19.4496746;
#else
    float expected = 18.1207;
#endif

    if (std::abs(result - expected) > 0.01)
      TEST_FAILED("minmax over time and uusimaa failed, got result " +
                  lexical_cast<string>(result) + " instead of " + lexical_cast<string>(expected));
  }

  TEST_PASSED();
}

// ----------------------------------------------------------------------
/*!
 * \brief Test Integrate() over time and space with changing area
 */
// ----------------------------------------------------------------------

void integrate_time_space_masks(void)
{
  using namespace std;
  using namespace TextGen::QueryDataIntegrator;
  using namespace NFmiIndexMaskTools;

  NFmiFastQueryInfo q = NFmiFastQueryInfo(theQD.get());
  q.First();
  q.Param(kFmiTemperature);
  NFmiMetTime time1 = q.Time();
  NFmiMetTime time2 = time1;
  time2.ChangeByHours(1);

  NFmiIndexMask uusimaa1 = MaskExpand(*theGrid, theArea, 0);
  NFmiIndexMask uusimaa2 = MaskExpand(*theGrid, theArea, 100);

  NFmiIndexMaskSource source;
  source.Insert(time1, uusimaa1);
  source.Insert(time2, uusimaa2);

  {
    MaximumCalculator spacemodifier;
    MaximumCalculator timemodifier;
    float result = Integrate(q, source, spacemodifier, time1, time2, timemodifier);

    float expected1 = Integrate(q, uusimaa1, spacemodifier, time1, time1, timemodifier);
    float expected2 = Integrate(q, uusimaa2, spacemodifier, time2, time2, timemodifier);

    float expected = std::max(expected1, expected2);

    if (std::abs(result - expected) > 0.01)
      TEST_FAILED("maximum over uusimaa and time failed with expanding masks, got result " +
                  lexical_cast<string>(result) + " instead of " + lexical_cast<string>(expected));
  }

  {
    MinimumCalculator spacemodifier;
    MinimumCalculator timemodifier;
    float result = Integrate(q, source, spacemodifier, time1, time2, timemodifier);

    float expected1 = Integrate(q, uusimaa1, spacemodifier, time1, time1, timemodifier);
    float expected2 = Integrate(q, uusimaa2, spacemodifier, time2, time2, timemodifier);

    float expected = std::min(expected1, expected2);

    if (std::abs(result - expected) > 0.01)
      TEST_FAILED("minimum over uusimaa and time failed with expanding masks, got result " +
                  lexical_cast<string>(result) + " instead of " + lexical_cast<string>(expected));
  }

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
    TEST(integrate_time);
    TEST(integrate_subperiods);
    TEST(integrate_space);
    TEST(integrate_time_space);
    TEST(integrate_time_space_at_data_end);
    TEST(integrate_space_time);
    TEST(integrate_time_space_masks);
  }

};  // class tests

}  // namespace QueryDataIntegratorTest

int main(void)
{
  cout << endl << "QueryDataIntegrator tester" << endl << "=========================" << endl;

  QueryDataIntegratorTest::read_querydata("data/skandinavia_pinta.sqd");
  QueryDataIntegratorTest::read_svg();

  QueryDataIntegratorTest::tests t;
  return t.run();
}
