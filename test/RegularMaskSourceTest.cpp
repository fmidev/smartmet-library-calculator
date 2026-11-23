#include "RegularMaskSource.h"
#include "UserWeatherSource.h"
#include "WeatherArea.h"
#include <newbase/NFmiIndexMask.h>
#include <newbase/NFmiQueryData.h>
#include <newbase/NFmiStringTools.h>
#include <regression/tframe.h>
#include <iostream>
#include <memory>
#include <string>

using namespace std;
using namespace boost;

namespace RegularMaskSourceTest
{
// ----------------------------------------------------------------------
/*!
 * \brief Test RegularMaskSource::mask
 */
// ----------------------------------------------------------------------

void mask()
{
  using namespace TextGen;
  using NFmiStringTools::Convert;
  typedef RegularMaskSource::mask_type mask_type;

  const string datafile = "data/skandinavia_pinta.sqd";

  const WeatherArea uusimaa("data/uusimaa.svg");
  const WeatherArea ahvenanmaa("data/ahvenanmaa.svg");
  const WeatherArea ahvenanmaa15("data/ahvenanmaa.svg:15");
  const WeatherArea pohjois_lappi("data/pohjois-lappi.svg");

  // Initialize all the data

  std::shared_ptr<NFmiQueryData> sqd(new NFmiQueryData(datafile));

  UserWeatherSource wsource;
  wsource.insert("data", sqd);

  // The mask source itself

  RegularMaskSource source;

  // Begin testing

  {
    mask_type m = source.mask(uusimaa, "data", wsource);
    if (m->size() != 8)
      TEST_FAILED("Size of mask uusimaa should be 8, not " + Convert(m->size()));
  }

  {
    mask_type m = source.mask(ahvenanmaa, "data", wsource);
    if (m->size() != 0)
      TEST_FAILED("Size of mask ahvenanmaa should be 0, not " + Convert(m->size()));
  }

  {
    mask_type m = source.mask(ahvenanmaa15, "data", wsource);
#ifdef WGS84
    if (m->size() != 4)
      TEST_FAILED("Size of mask ahvenanmaa:15 should be 4, not " + Convert(m->size()));
#else
    if (m->size() != 5)
      TEST_FAILED("Size of mask ahvenanmaa:15 should be 5, not " + Convert(m->size()));
#endif
  }

  {
    mask_type m = source.mask(pohjois_lappi, "data", wsource);
#ifdef WGS84
    if (m->size() != 25)
      TEST_FAILED("Size of mask pohjois_lappi should be 25, not " + Convert(m->size()));
#else
    if (m->size() != 26)
      TEST_FAILED("Size of mask pohjois_lappi should be 26, not " + Convert(m->size()));
#endif
  }

  // Two areas built from different paths with the same name must get their own masks
  {
    const WeatherArea area1(uusimaa.path(), "area");
    const WeatherArea area2(pohjois_lappi.path(), "area");

    if (area1 == area2)
      TEST_FAILED("Areas with the same name but different paths should not be equal");

    const mask_type m1 = source.mask(area1, "data", wsource);
    const mask_type m2 = source.mask(area2, "data", wsource);
    const mask_type expected = source.mask(pohjois_lappi, "data", wsource);
    if (m1->size() != 8)
      TEST_FAILED("Size of the mask of the first area should be 8, not " + Convert(m1->size()));
    if (m2->size() != expected->size())
      TEST_FAILED("Size of the mask of the second area should be " + Convert(expected->size()) +
                  ", not " + Convert(m2->size()));

    // The same path and name give equal areas
    const WeatherArea area3(uusimaa.path(), "area");
    if (!(area1 == area3) || area1 < area3 || area3 < area1)
      TEST_FAILED("Areas with the same name and path should be equal");
  }

  TEST_PASSED();
}

//! The actual test driver
class tests : public tframe::tests
{
  //! Overridden message separator
  virtual const char* error_message_prefix() const { return "\n\t"; }
  //! Main test suite
  void test(void) { TEST(mask); }
};  // class tests

}  // namespace RegularMaskSourceTest

int main(void)
{
  cout << endl << "RegularMaskSource tester" << endl << "========================" << endl;
  RegularMaskSourceTest::tests t;
  return t.run();
}
