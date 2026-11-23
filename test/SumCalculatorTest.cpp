#include "RangeAcceptor.h"
#include "SumCalculator.h"
#include <newbase/NFmiGlobals.h>
#include <regression/tframe.h>
#include <iostream>

using namespace std;
using namespace boost;

namespace SumCalculatorTest
{
// ----------------------------------------------------------------------
/*!
 * \brief Test SumCalculator
 */
// ----------------------------------------------------------------------

void sum()
{
  using namespace TextGen;

  SumCalculator calc;

  if (calc() != kFloatMissing)
    TEST_FAILED("Should return kFloatMissing after 0 inserts");

  calc(1);
  if (calc() != 1)
    TEST_FAILED("Failed to return 1");

  calc(2);
  if (calc() != 1 + 2)
    TEST_FAILED("Failed to return 1+2");

  calc(3);
  if (calc() != 1 + 2 + 3)
    TEST_FAILED("Failed to return 1+2+3");

  calc(4);
  if (calc() != 1 + 2 + 3 + 4)
    TEST_FAILED("Failed to return 1+2+3+4");

  TEST_PASSED();
}

// ----------------------------------------------------------------------
/*!
 * \brief Test SumCalculator with missing values
 */
// ----------------------------------------------------------------------

void sum_of_missing()
{
  using namespace TextGen;

  {
    // Only missing values: there is no sum, zero would claim for example a dry period
    SumCalculator calc;
    calc(kFloatMissing);
    calc(kFloatMissing);
    if (calc() != kFloatMissing)
      TEST_FAILED("Should return kFloatMissing for missing values only");

    // Missing values are skipped when there are also valid ones
    calc(2);
    calc(3);
    if (calc() != 2 + 3)
      TEST_FAILED("Failed to return 2+3 after two missing values");
  }

  {
    // Values rejected by the acceptor are not missing: the sum of nothing accepted is zero
    RangeAcceptor acceptor;
    acceptor.lowerLimit(10);
    SumCalculator calc;
    calc.acceptor(acceptor);
    calc(1);
    calc(2);
    if (calc() != 0)
      TEST_FAILED("Should return 0 when the acceptor rejects all the values");
  }

  TEST_PASSED();
}

// ----------------------------------------------------------------------
/*!
 * \brief The actual test driver
 */
// ----------------------------------------------------------------------

class tests : public tframe::tests
{
  //! Overridden message separator
  virtual const char* error_message_prefix() const { return "\n\t"; }
  //! Main test suite
  void test(void)
  {
    TEST(sum);
    TEST(sum_of_missing);
  }
};  // class tests

}  // namespace SumCalculatorTest

int main(void)
{
  using namespace SumCalculatorTest;

  cout << endl << "SumCalculator tests" << endl << "===================" << endl;

  tests t;
  return t.run();
}
