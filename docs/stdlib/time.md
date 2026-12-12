# std/time

Clocks, a short wait, and a frame timer. Times are seconds as floats, except `sleep`, which takes milliseconds. `use std/time`.

The numbers change every run, so the checked programs print a fact about the value rather than the value itself.

## std/time

`now()` is UTC seconds since 1970. [now.relic](../../examples/ref/time/now.relic) prints `true` when that is a positive float.

`clock()` is a steady clock. Only differences mean anything. `since(start)` is `clock() - start`. `start` must be a number.

[since.relic](../../examples/ref/time/since.relic) prints `true` when the gap is a float and is not negative.

`sleep(ms)` waits. Zero returns at once. [sleep.relic](../../examples/ref/time/sleep.relic) prints `awake`.

### Frame timer

`timer()` returns a map `{last, fps, frames, window}`. `tick(t)` returns seconds since the last tick and updates the map. `t.fps` stays `0` until about a second of frames has been collected. `limit(t, fps)` sleeps so frames run no faster than `fps`, which must be a number above 0. Call `tick`, then draw, then `limit`.

`t` must be a map from `timer()`. [timer.relic](../../examples/ref/time/timer.relic) ticks once and prints `true`, `1`, `true`, and `["last", "fps", "frames", "window"]`.

### Dates

Calendar dates in UTC, for years 1 to 9999, with no leap seconds. `secs` counts from 1970 the way `now()` does. A float's fraction is dropped, rounding down. Local time zones are not covered.

`date(secs)` is a map `{year, month, day, hour, minute, second, weekday, yday}`. `weekday` is 1 for Monday to 7 for Sunday, and `yday` is the day of the year from 1. [date.relic](../../examples/ref/time/date.relic) prints the parts of one moment.

`from_date(year, month, day, hour, minute, second)` goes back to seconds. The time parts default to 0. A part out of range is an error that names it, like `time.from_date(): day must be from 1 to 28 in 2023-02, got 29`.

`from_date(1970, 1, 1)` → `0`

`from_date(2000, 2, 29)` → `951782400`

`iso(secs)` writes ISO 8601 in UTC, and `parse_iso(text)` reads it back. `parse_iso` takes `"YYYY-MM-DDTHH:MM:SSZ"` or a date alone, which is midnight. [iso.relic](../../examples/ref/time/iso.relic) reads one back and moves it a week on.

`iso(0)` → `"1970-01-01T00:00:00Z"`

`iso(-1)` → `"1969-12-31T23:59:59Z"`

`parse_iso("1969-12-31")` → `-86400`

`parse_iso("2026-11-21T18:01:00Z")` → `1795284060`

`is_leap(year)` follows the Gregorian rule, and `days_in_month(year, month)` is 28 to 31.

`is_leap(1900)` → `false`

`is_leap(2024)` → `true`

`days_in_month(2023, 2)` → `28`

### add_days

`add_days(secs, days)` moves a UTC timestamp by whole days. `days` may be negative. A result outside the years 1 to 9999 is an error.

`add_days(0, 1)` → `86400`

`add_days(86400, -1)` → `0`

### days_between

`days_between(a, b)` is the UTC day number of `b` minus the day number of `a`. A time of day does not count, and a later `a` gives a negative result.

`days_between(0, 86400)` → `1`

`days_between(3600, 86399)` → `0`

`days_between(86400, 0)` → `-1`

### start_of_day

`start_of_day(secs)` is midnight at the start of the UTC day that holds `secs`.

`start_of_day(86400 + 5)` → `86400`

`start_of_day(100)` → `0`

### weekday_name

`weekday_name(day)` is the English name of a weekday number from `date`: 1 is Monday and 7 is Sunday.

`weekday_name(1)` → `"Monday"`

`weekday_name(7)` → `"Sunday"`

### month_name

`month_name(month)` is the English name of a month number from 1 to 12.

`month_name(1)` → `"January"`

`month_name(12)` → `"December"`

### start_of_month

`start_of_month(secs)` is midnight UTC on the first day of the month that holds `secs`.

`start_of_month(time.from_date(2020, 3, 15, 12, 30, 5))` → `1583020800`

Program: [start_of_month.relic](../../examples/ref/time/start_of_month.relic).

### end_of_month

`end_of_month(secs)` is midnight UTC on the last day of the month that holds `secs`. February 2020, a leap year, ends on the 29th.

`end_of_month(from_date(2020, 2, 1))` is midnight on 29 February 2020.

Program: [end_of_month.relic](../../examples/ref/time/end_of_month.relic).

### start_of_year

`start_of_year(secs)` is midnight UTC on 1 January of the year that holds `secs`.

`start_of_year(time.from_date(2020, 7, 20))` → `1577836800`

Program: [start_of_year.relic](../../examples/ref/time/start_of_year.relic).

### end_of_year

`end_of_year(secs)` is midnight UTC on 31 December of the year that holds `secs`.

`end_of_year(from_date(2020, 6, 1))` is midnight on 31 December 2020.

Program: [end_of_year.relic](../../examples/ref/time/end_of_year.relic).

### quarter

`quarter(secs)` is the quarter of the UTC date, 1 to 4. January to March is 1, April to June is 2, and so on.

`quarter(time.from_date(2020, 1, 1))` → `1`

`quarter(time.from_date(2020, 4, 1))` → `2`

`quarter(time.from_date(2020, 12, 31))` → `4`

Program: [quarter.relic](../../examples/ref/time/quarter.relic).

### is_weekend

`is_weekend(secs)` is true when the UTC date is a Saturday or a Sunday. 1 January 1970 was a Thursday.

`is_weekend(time.from_date(1970, 1, 3))` → `true`

`is_weekend(time.from_date(1970, 1, 5))` → `false`

Program: [is_weekend.relic](../../examples/ref/time/is_weekend.relic).

### is_weekday

`is_weekday(secs)` is true when the UTC date is Monday through Friday.

`is_weekday(time.from_date(1970, 1, 5))` → `true`

`is_weekday(time.from_date(1970, 1, 3))` → `false`

Program: [is_weekday.relic](../../examples/ref/time/is_weekday.relic).

### is_same_day

`is_same_day(a, b)` is true when `a` and `b` fall on the same UTC calendar day. The time of day does not count.

`is_same_day(time.from_date(2020, 3, 15, 0, 0, 0), time.from_date(2020, 3, 15, 23, 59, 59))` → `true`

`is_same_day(time.from_date(2020, 3, 15, 23, 59, 59), time.from_date(2020, 3, 16, 0, 0, 0))` → `false`

Program: [is_same_day.relic](../../examples/ref/time/is_same_day.relic).

### add_hours

`add_hours(secs, hours)` is `secs` moved by a whole number of hours, which may be negative. The result must stay in the years 1 to 9999.

`add_hours(0, 1)` → `3600`

`add_hours(3600, -1)` → `0`

Program: [add_hours.relic](../../examples/ref/time/add_hours.relic).

### add_minutes

`add_minutes(secs, minutes)` is `secs` moved by a whole number of minutes, which may be negative. The result must stay in the years 1 to 9999.

`add_minutes(0, 1)` → `60`

`add_minutes(60, -1)` → `0`

Program: [add_minutes.relic](../../examples/ref/time/add_minutes.relic).

### start_of_week

`start_of_week(secs)` is midnight UTC on the Monday of the week that holds `secs`. Weeks start on Monday, the same weekday numbering as `date()`.

15 March 2020 was a Sunday, so `start_of_week` of that day is midnight on 9 March 2020.

Program: [start_of_week.relic](../../examples/ref/time/start_of_week.relic).

### end_of_day

`end_of_day(secs)` is the last whole second of the UTC day that holds `secs` (23:59:59). `start_of_day` is midnight at the start of that day.

`end_of_day(0)` → `86399`

Program: [end_of_day.relic](../../examples/ref/time/end_of_day.relic).

### end_of_week

`end_of_week(secs)` is midnight UTC on the Sunday of the week that holds `secs`. Weeks start on Monday, the same weekday numbering as `start_of_week`.

15 March 2020 was a Sunday, so `end_of_week` of that day is midnight on 15 March 2020.

Program: [end_of_week.relic](../../examples/ref/time/end_of_week.relic).

### add_weeks

`add_weeks(secs, weeks)` is `secs` moved by a whole number of weeks, which may be negative. The result must stay in the years 1 to 9999.

`add_weeks(0, 1)` → `604800`

`add_weeks(604800, -1)` → `0`

Program: [add_weeks.relic](../../examples/ref/time/add_weeks.relic).

### add_seconds

`add_seconds(secs, seconds)` is `secs` moved by a whole number of seconds, which may be negative. The result must stay in the years 1 to 9999.

`add_seconds(0, 1)` → `1`

`add_seconds(1, -1)` → `0`

Program: [add_seconds.relic](../../examples/ref/time/add_seconds.relic).

### add_months

`add_months(secs, months)` is `secs` moved by a whole number of calendar months, which may be negative. The time of day is kept. If the starting day does not exist in the target month, the last day of that month is used. The result must stay in the years 1 to 9999.

`add_months(time.from_date(2020, 1, 15), 1)` is 15 February 2020.

`add_months(time.from_date(2020, 1, 31), 1)` is 29 February 2020, because 2020 is a leap year.

Program: [add_months.relic](../../examples/ref/time/add_months.relic).

### add_years

`add_years(secs, years)` is `secs` moved by a whole number of calendar years, which may be negative. 29 February in a year that is not a leap year becomes 28 February. The result must stay in the years 1 to 9999.

`add_years(time.from_date(2020, 2, 29), 1)` is 28 February 2021.

`add_years(time.from_date(2020, 2, 29), 4)` is 29 February 2024.

Program: [add_years.relic](../../examples/ref/time/add_years.relic).

### day_of_year

`day_of_year(secs)` is the day of the year of `secs`, 1 on 1 January through 365 or 366. It is the same number `date()` stores in `yday`.

`day_of_year(time.from_date(2020, 1, 1))` → `1`

`day_of_year(time.from_date(2020, 12, 31))` → `366`

Program: [day_of_year.relic](../../examples/ref/time/day_of_year.relic).

### days_in_year

`days_in_year(year)` is 365, or 366 when `year` is a Gregorian leap year, the same rule `is_leap` uses.

`days_in_year(2020)` → `366`

`days_in_year(2021)` → `365`

`days_in_year(1900)` → `365`

Program: [days_in_year.relic](../../examples/ref/time/days_in_year.relic).

### is_same_month

`is_same_month(a, b)` is true when `a` and `b` fall in the same UTC calendar month. The day and the time of day do not count.

`is_same_month(time.from_date(2020, 3, 1), time.from_date(2020, 3, 31))` → `true`

`is_same_month(time.from_date(2020, 3, 31), time.from_date(2020, 4, 1))` → `false`

Program: [is_same_month.relic](../../examples/ref/time/is_same_month.relic).

### is_same_year

`is_same_year(a, b)` is true when `a` and `b` fall in the same UTC calendar year. The month, day and time of day do not count.

`is_same_year(time.from_date(2020, 1, 1), time.from_date(2020, 12, 31))` → `true`

`is_same_year(time.from_date(2020, 12, 31), time.from_date(2021, 1, 1))` → `false`

Program: [is_same_year.relic](../../examples/ref/time/is_same_year.relic).

### is_same_week

`is_same_week(a, b)` is true when `a` and `b` fall in the same UTC week. Weeks start on Monday, the same rule `start_of_week` uses.

`is_same_week(time.from_date(2020, 3, 9), time.from_date(2020, 3, 15))` → `true`

`is_same_week(time.from_date(2020, 3, 15), time.from_date(2020, 3, 16))` → `false`

Program: [is_same_week.relic](../../examples/ref/time/is_same_week.relic).

### iso_week

`iso_week(secs)` is the ISO 8601 week number of `secs`, 1 to 53. Weeks start on Monday. Week 1 is the week that holds 4 January. A date near 1 January can belong to week 52 or 53 of the previous year; `iso_week_year` gives that year.

`iso_week(0)` → `1`

`iso_week(time.from_date(2021, 1, 1))` → `53`

Program: [iso_week.relic](../../examples/ref/time/iso_week.relic).

### iso_week_year

`iso_week_year(secs)` is the ISO 8601 week-numbering year of `secs`: the year of the Thursday of that week. Near 1 January this can differ from the calendar year `date()` reports.

`iso_week_year(time.from_date(2020, 12, 31))` → `2020`

`iso_week_year(time.from_date(2021, 1, 1))` → `2020`

`iso_week_year(time.from_date(2021, 1, 4))` → `2021`

Program: [iso_week_year.relic](../../examples/ref/time/iso_week_year.relic).

### start_of_hour

`start_of_hour(secs)` is the Unix time of the start of the hour that holds `secs`, UTC.

`start_of_hour(3661)` → `3600`

`start_of_hour(3599)` → `0`

Program: [start_of_hour.relic](../../examples/ref/time/start_of_hour.relic).

### end_of_hour

`end_of_hour(secs)` is the Unix time of the last second of the hour that holds `secs`, UTC, which is `start_of_hour` plus 3599.

`end_of_hour(3661)` → `7199`

`end_of_hour(0)` → `3599`

Program: [end_of_hour.relic](../../examples/ref/time/end_of_hour.relic).

### is_same_hour

`is_same_hour(a, b)` is true when `a` and `b` fall in the same UTC hour.

`is_same_hour(3600, 7199)` → `true`

`is_same_hour(3599, 3600)` → `false`

Program: [is_same_hour.relic](../../examples/ref/time/is_same_hour.relic).

### start_of_minute

`start_of_minute(secs)` is the Unix time of the start of the minute that holds `secs`, UTC.

`start_of_minute(61)` → `60`

`start_of_minute(59)` → `0`

Program: [start_of_minute.relic](../../examples/ref/time/start_of_minute.relic).

### end_of_minute

`end_of_minute(secs)` is the Unix time of the last second of the minute that holds `secs`, UTC (`start_of_minute` plus 59).

`end_of_minute(61)` → `119`

`end_of_minute(0)` → `59`

Program: [end_of_minute.relic](../../examples/ref/time/end_of_minute.relic).

### is_same_minute

`is_same_minute(a, b)` is true when `a` and `b` fall in the same UTC minute.

`is_same_minute(60, 119)` → `true`

`is_same_minute(59, 60)` → `false`

Program: [is_same_minute.relic](../../examples/ref/time/is_same_minute.relic).

### start_of_quarter

`start_of_quarter(secs)` is midnight UTC on the first day of the quarter that holds `secs` (1 January, 1 April, 1 July, or 1 October).

`start_of_quarter(time.from_date(2020, 5, 15))` → `time.from_date(2020, 4, 1)`

Program: [start_of_quarter.relic](../../examples/ref/time/start_of_quarter.relic).

### end_of_quarter

`end_of_quarter(secs)` is midnight UTC on the last day of the quarter that holds `secs` (31 March, 30 June, 30 September, or 31 December), the same rule `end_of_month` uses for a month.

`end_of_quarter(time.from_date(2020, 5, 15))` → `time.from_date(2020, 6, 30)`

Program: [end_of_quarter.relic](../../examples/ref/time/end_of_quarter.relic).

### add_quarters

`add_quarters(secs, n)` is `secs` moved by a whole number of calendar quarters (three months). `n` may be negative. The day and time of day are kept, with the same end-of-month rule `add_months` uses. A result outside the years 1 to 9999 is an error.

`add_quarters(time.from_date(2020, 1, 15), 1)` → `time.from_date(2020, 4, 15)`

Program: [add_quarters.relic](../../examples/ref/time/add_quarters.relic).

### Calendar scheduling

Weekday numbers are 1 for Monday to 7 for Sunday, and a weekday is Monday to
Friday. Counts run over the UTC calendar days from the first moment up to but
not including the second, so the time of day does not count and a later first
moment gives a negative count.

`count_weekdays(a, b)`, `count_weekend_days(a, b)` and
`count_weekday(a, b, weekday)` count those days between two moments.

`count_weekdays(time.from_date(2026, 12, 1), time.from_date(2027, 1, 1))` → `23`

`add_weekdays(secs, n)` moves by whole weekdays, stepping over weekends and
keeping the time of day. `n` may be negative, and zero leaves `secs` as it is.

`add_weekdays(time.from_date(2026, 12, 11), 1)` → `time.from_date(2026, 12, 14)`

Program: [add_weekdays.relic](../../examples/ref/time/add_weekdays.relic).

`next_weekday(secs, weekday)` and `prev_weekday(secs, weekday)` give the same
time of day on that weekday strictly after or before the day that holds
`secs`. `weekday_on_or_after` and `weekday_on_or_before` give `secs` itself
when it already falls on that weekday.

`next_weekday(time.from_date(2026, 12, 11), 1)` → `time.from_date(2026, 12, 14)`

`nth_weekday_of_month(year, month, weekday, n)` is midnight UTC on the nth
given weekday of a month. `n` from 1 to 5 counts from the first of the month
and `n` from -1 to -5 counts back from the last day, so -1 is the last such
weekday. A month with no fifth such weekday is an error.

`nth_weekday_of_month(2026, 12, 5, -1)` → `time.from_date(2026, 12, 25)`

Program: [nth_weekday_of_month.relic](../../examples/ref/time/nth_weekday_of_month.relic).

`weekdays_in_month(year, month)` counts the weekdays in a month, and
`count_weekday_in_month(year, month, weekday)` counts one weekday in it.

`weekdays_in_month(2024, 2)` → `21`

`months_between(a, b)`, `quarters_between(a, b)`, `years_between(a, b)` and
`weeks_between(a, b)` are the calendar interval of `b` minus the interval of
`a`. The day and time of day do not count beyond the unit, and weeks start on
Monday.

`months_between(time.from_date(2020, 1, 31), time.from_date(2020, 2, 1))` → `1`

`add_interval(secs, unit, n)` moves by a named interval: `"minute"`, `"hour"`,
`"day"`, `"weekday"`, `"week"`, `"month"`, `"quarter"` or `"year"`. It is the
matching add call under one name, with the same month and leap-day clamps.

`add_interval(time.from_date(2020, 1, 31), "month", 1)` → `time.from_date(2020, 2, 29)`

`align_down(secs, unit)` is the start of the calendar interval that holds
`secs`, and `align_up(secs, unit)` is `secs` itself on a boundary, otherwise
the start of the next interval. The unit is `"minute"`, `"hour"`, `"day"`,
`"week"`, `"month"`, `"quarter"` or `"year"`; `"weekday"` is not an alignment
unit.

`align_down(time.from_date(2026, 12, 11), "month")` → `time.from_date(2026, 12, 1)`

`align_up(time.from_date(2026, 12, 11), "month")` → `time.from_date(2027, 1, 1)`

`intervals_between(a, b, unit)` counts a named interval between two moments
under one name, with `"weekday"` counting weekdays as `count_weekdays` does.

`intervals_between(time.from_date(2026, 12, 1), time.from_date(2027, 1, 1), "weekday")` → `23`
