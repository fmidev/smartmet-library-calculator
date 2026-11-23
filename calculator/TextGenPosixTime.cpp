#include "TextGenPosixTime.h"
#include <macgyver/Exception.h>
#include <macgyver/LocalDateTime.h>
#include <macgyver/TimeZoneFactory.h>
#include <newbase/NFmiStaticTime.h>
#include <array>
#include <ctime>
#include <sstream>  // std::stringstream

// Used to be Europe/Helsinki, this is a more portable default
#define DEFAULT_TZ_ID "UTC"

namespace
{
thread_local std::string tls;

void release_timezone_id()
{
  tls.clear();
}

std::string& get_timezone_id()
{
  return tls;
}

// https://stackoverflow.com/questions/3118582/how-do-i-find-the-current-system-timezone
std::string get_current_timezone()
{
  ::time_t ts = 0;
  ::tm t{};
  std::array<char, 16> buf{};
  if (::localtime_r(&ts, &t) == nullptr)
    throw Fmi::Exception(BCP, "localtime_r call failed when calling get_current_timezone()");
  static_cast<void>(::strftime(buf.data(), buf.size(), "%Z", &t));
  return {buf.data()};
}

}  // namespace

TextGenPosixTime::TextGenPosixTime() = default;
TextGenPosixTime::TextGenPosixTime(const TextGenPosixTime& other) = default;

TextGenPosixTime& TextGenPosixTime::operator=(const TextGenPosixTime& other) = default;

TextGenPosixTime::TextGenPosixTime(const Fmi::DateTime& theTime) : itsPosixTime(theTime) {}

TextGenPosixTime::TextGenPosixTime(std::time_t theTime)
    : itsPosixTime(Fmi::date_time::from_time_t(theTime))
{
}

TextGenPosixTime::TextGenPosixTime(const NFmiStaticTime& theTime)
    : itsPosixTime(Fmi::Date(theTime.GetYear(), theTime.GetMonth(), theTime.GetDay()),
                   Fmi::TimeDuration(theTime.GetHour(), theTime.GetMin(), theTime.GetSec()))
{
}

TextGenPosixTime::TextGenPosixTime(short year, short month, short day)
    : itsPosixTime(Fmi::Date(year, month, day), Fmi::TimeDuration(0, 0, 0))
{
}

TextGenPosixTime::TextGenPosixTime(
    short year, short month, short day, short hour, short minute /*=0*/, short sec /*=0*/)
    : itsPosixTime(Fmi::Date(year, month, day),
                   Fmi::TimeDuration(hour, minute, sec, 0))
{
}

void TextGenPosixTime::ChangeBySeconds(long sec)
{
  itsPosixTime += Fmi::Seconds(sec);
}
void TextGenPosixTime::ChangeByMinutes(long min)
{
  itsPosixTime += Fmi::Minutes(min);
}
void TextGenPosixTime::ChangeByHours(long hour)
{
  itsPosixTime += Fmi::Hours(hour);
}
void TextGenPosixTime::ChangeByDays(long day)
{
  itsPosixTime += Fmi::date_time::Days(day);
}
long TextGenPosixTime::DifferenceInMinutes(const TextGenPosixTime& anotherTime) const
{
  Fmi::TimeDuration td(itsPosixTime - anotherTime.itsPosixTime);

  return td.total_seconds() / 60;
}

long TextGenPosixTime::DifferenceInHours(const TextGenPosixTime& anotherTime) const
{
  Fmi::TimeDuration td(itsPosixTime - anotherTime.itsPosixTime);

  return td.total_seconds() / 3600;
}

long TextGenPosixTime::DifferenceInDays(const TextGenPosixTime& anotherTime) const
{
  Fmi::TimeDuration td(itsPosixTime - anotherTime.itsPosixTime);

  return td.total_seconds() / 86400;
}

bool TextGenPosixTime::IsEqual(const TextGenPosixTime& anotherTime) const
{
  return (itsPosixTime == anotherTime.itsPosixTime);
}

bool TextGenPosixTime::IsLessThan(const TextGenPosixTime& anotherTime) const
{
  return (itsPosixTime < anotherTime.itsPosixTime);
}

bool TextGenPosixTime::operator<(const TextGenPosixTime& anotherTime) const
{
  return (itsPosixTime < anotherTime.itsPosixTime);
}

bool TextGenPosixTime::operator>(const TextGenPosixTime& anotherTime) const
{
  return (itsPosixTime > anotherTime.itsPosixTime);
}

bool TextGenPosixTime::operator>=(const TextGenPosixTime& anotherTime) const
{
  return (itsPosixTime >= anotherTime.itsPosixTime);
}

bool TextGenPosixTime::operator<=(const TextGenPosixTime& anotherTime) const
{
  return (itsPosixTime <= anotherTime.itsPosixTime);
}

bool TextGenPosixTime::operator==(const TextGenPosixTime& anotherTime) const
{
  return (itsPosixTime == anotherTime.itsPosixTime);
}

bool TextGenPosixTime::operator!=(const TextGenPosixTime& anotherTime) const
{
  return (itsPosixTime != anotherTime.itsPosixTime);
}

void TextGenPosixTime::SetDate(short year, short month, short day)
{
  Fmi::Date d(year, month, day);
  Fmi::TimeDuration td(itsPosixTime.time_of_day());

  itsPosixTime = Fmi::DateTime(d, td);
}

void TextGenPosixTime::SetYear(short year)
{
  Fmi::Date d(itsPosixTime.date());
  Fmi::TimeDuration td(itsPosixTime.time_of_day());

  itsPosixTime = Fmi::DateTime(Fmi::Date(year, d.month(), d.day()), td);
}

void TextGenPosixTime::SetMonth(short month)
{
  Fmi::Date d(itsPosixTime.date());
  Fmi::TimeDuration td(itsPosixTime.time_of_day());

  itsPosixTime = Fmi::DateTime(Fmi::Date(d.year(), month, d.day()), td);
}

void TextGenPosixTime::SetDay(short day)
{
  Fmi::Date d(itsPosixTime.date());
  Fmi::TimeDuration td(itsPosixTime.time_of_day());

  itsPosixTime = Fmi::DateTime(Fmi::Date(d.year(), d.month(), day), td);
}

void TextGenPosixTime::SetHour(short hour)
{
  Fmi::Date d(itsPosixTime.date());
  Fmi::TimeDuration td(itsPosixTime.time_of_day());

  itsPosixTime = Fmi::DateTime(d, Fmi::TimeDuration(hour, td.minutes(), td.seconds()));
}

void TextGenPosixTime::SetMin(short minute)
{
  Fmi::Date d(itsPosixTime.date());
  Fmi::TimeDuration td(itsPosixTime.time_of_day());

  itsPosixTime = Fmi::DateTime(d, Fmi::TimeDuration(td.hours(), minute, td.seconds()));
}

void TextGenPosixTime::SetSec(short sec)
{
  Fmi::Date d(itsPosixTime.date());
  Fmi::TimeDuration td(itsPosixTime.time_of_day());

  itsPosixTime = Fmi::DateTime(d, Fmi::TimeDuration(td.hours(), td.minutes(), sec));
}

short TextGenPosixTime::GetYear() const
{
  return itsPosixTime.date().year();
}
short TextGenPosixTime::GetMonth() const
{
  return itsPosixTime.date().month();
}
short TextGenPosixTime::GetDay() const
{
  return itsPosixTime.date().day();
}
short TextGenPosixTime::GetHour() const
{
  return itsPosixTime.time_of_day().hours();
}
short TextGenPosixTime::GetMin() const
{
  return itsPosixTime.time_of_day().minutes();
}
short TextGenPosixTime::GetSec() const
{
  return itsPosixTime.time_of_day().seconds();
}

std::string TextGenPosixTime::ToIsoExtendedStr() const
{
  return itsPosixTime.to_iso_extended_string();
}

std::string TextGenPosixTime::ToStr(unsigned long theTimeMask) const
{
  std::stringstream ss;
  if ((kShortYear & theTimeMask) != 0)
    ss << Fmi::date_time::format_time("%y", itsPosixTime);
  else if ((kLongYear & theTimeMask) != 0)
    ss << Fmi::date_time::format_time("%Y", itsPosixTime);

  if ((kMonth & theTimeMask) != 0)
    ss << Fmi::date_time::format_time("%m", itsPosixTime);

  if ((kDay & theTimeMask) != 0)
    ss << Fmi::date_time::format_time("%d", itsPosixTime);

  if ((kHour & theTimeMask) != 0)
    ss << Fmi::date_time::format_time("%H", itsPosixTime);

  if ((kMinute & theTimeMask) != 0)
    ss << Fmi::date_time::format_time("%M", itsPosixTime);

  if ((kSecond & theTimeMask) != 0)
    ss << Fmi::date_time::format_time("%S", itsPosixTime);

  return ss.str();
}

namespace
{
// Offset of the thread time zone from UTC at the given time, which is
// interpreted as wall clock time like in GetZoneDifferenceHour()
Fmi::TimeDuration zone_offset(const Fmi::DateTime& theTime)
{
  std::string timeZoneId(get_timezone_id().empty() ? DEFAULT_TZ_ID : get_timezone_id());
  const Fmi::TimeZonePtr timeZone =
      Fmi::TimeZoneFactory::instance().time_zone_from_string(timeZoneId);
  Fmi::LocalDateTime ldt(theTime.date(), theTime.time_of_day(), timeZone);
  return ldt.offset();
}
}  // namespace

short TextGenPosixTime::GetZoneDifferenceHour(const TextGenPosixTime& theTime, bool /* isUtc */)
{
  return zone_offset(theTime.itsPosixTime).total_seconds() / 3600;
}

std::time_t TextGenPosixTime::EpochTime() const
{
  Fmi::DateTime time_t_epoch(Fmi::Date(1970, 1, 1));

  return (itsPosixTime - time_t_epoch).total_seconds();
}

short TextGenPosixTime::GetWeekday() const  // mon=1, tue=2,..., sat=6,  sun=7
{
  short retval = itsPosixTime.date().day_of_week().iso_encoding();

  if (retval == 0)
    retval = 7;

  return retval;
}

short TextGenPosixTime::GetJulianDay() const
{
  return itsPosixTime.date().julian_day();
}
short TextGenPosixTime::DaysInYear(const short aYear)
{
  Fmi::Date d(aYear, 12, 1);

  return d.end_of_month().day_of_year();
}

short TextGenPosixTime::DaysInMonth(const short aMonth, const short aYear)
{
  Fmi::Date d(aYear, aMonth, 1);

  return d.end_of_month().day();
}

// Conversions use the full offset: GetZoneDifferenceHour() truncates offsets
// such as +05:30 to whole hours.

TextGenPosixTime TextGenPosixTime::UtcTime(const TextGenPosixTime& localTime)
{
  const Fmi::TimeDuration offset = zone_offset(localTime.itsPosixTime);

  Fmi::DateTime utcptime = localTime.itsPosixTime - offset;

  return utcptime;
}

//
TextGenPosixTime TextGenPosixTime::LocalTime(const TextGenPosixTime& utcTime)
{
  // Note: zone_offset() would interpret the UTC time as a wall clock time, which gives the
  // wrong offset near daylight saving time changes
  std::string timeZoneId(get_timezone_id().empty() ? DEFAULT_TZ_ID : get_timezone_id());
  const Fmi::TimeZonePtr timeZone =
      Fmi::TimeZoneFactory::instance().time_zone_from_string(timeZoneId);
  const Fmi::LocalDateTime ldt(utcTime.itsPosixTime, timeZone);

  Fmi::DateTime localptime = ldt.local_time();

  return localptime;
}

void TextGenPosixTime::SetThreadTimeZone(const std::string& theTimeZoneId /*= ""*/)
{
  if (theTimeZoneId.empty())
    release_timezone_id();
  else
  {
    if (theTimeZoneId != "local" && theTimeZoneId != "localtime")
      get_timezone_id() = theTimeZoneId;
    else
      get_timezone_id() = get_current_timezone();
  }
}

void TextGenPosixTime::ResetThreadTimeZone()
{
  release_timezone_id();
}
std::ostream& operator<<(std::ostream& os, const TextGenPosixTime& tgTime)
{
  os << tgTime.ToIsoExtendedStr();
  return os;
}

bool operator<=(const NFmiStaticTime& nfmiStaticTime, const TextGenPosixTime& tgTime)
{
  return TextGenPosixTime(nfmiStaticTime) <= tgTime;
}

bool operator>=(const NFmiStaticTime& nfmiStaticTime, const TextGenPosixTime& tgTime)
{
  return TextGenPosixTime(nfmiStaticTime) >= tgTime;
}

bool operator==(const NFmiStaticTime& nfmiStaticTime, const TextGenPosixTime& tgTime)
{
  return TextGenPosixTime(nfmiStaticTime) == tgTime;
}

bool operator<(const NFmiStaticTime& nfmiStaticTime, const TextGenPosixTime& tgTime)
{
  return TextGenPosixTime(nfmiStaticTime) < tgTime;
}

bool operator>(const NFmiStaticTime& nfmiStaticTime, const TextGenPosixTime& tgTime)
{
  return TextGenPosixTime(nfmiStaticTime) > tgTime;
}
