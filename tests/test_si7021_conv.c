/* Expected values: datasheet float formula, evaluated in Python, then rounded. */
#include <string.h>

#include "check.h"
#include "si7021_conv.h"

int main(void)
{
  /* Temperature, centi-degrees */
  CHECK_EQ_LL(si7021_temp_centi(0), -4685);      /* bottom of scale: -46.85 °C */
  CHECK_EQ_LL(si7021_temp_centi(26214), 2344);   /* 23.4369 °C */
  CHECK_EQ_LL(si7021_temp_centi(31872), 3861);   /* 38.6076 °C: > 30, LED case in main.c */
  CHECK_EQ_LL(si7021_temp_centi(16384), -292);   /* below zero: the old uint32_t code broke here */
  CHECK_EQ_LL(si7021_temp_centi(65535), 12887);  /* top of scale */

  /* Humidity, whole percent, clamped */
  CHECK_EQ_LL(si7021_rh_percent(26214), 44);
  CHECK_EQ_LL(si7021_rh_percent(31872), 55);
  CHECK_EQ_LL(si7021_rh_percent(16384), 25);
  CHECK_EQ_LL(si7021_rh_percent(1000), 0);       /* -4.09 % -> 0, not 4294967292 */
  CHECK_EQ_LL(si7021_rh_percent(0), 0);
  CHECK_EQ_LL(si7021_rh_percent(65535), 100);    /* 119 % -> 100 */

  /* Byte order */
  CHECK_EQ_LL(si7021_code(0x66, 0x66), 26214);
  CHECK_EQ_LL(si7021_code(0xFF, 0x00), 0xFF00);

  /* Formatting */
  char buf[16];
  CHECK(si7021_format_centi(buf, sizeof buf, 2305) == 5 && strcmp(buf, "23.05") == 0); /* old code printed 23.5 */
  CHECK(si7021_format_centi(buf, sizeof buf, -50) == 5 && strcmp(buf, "-0.50") == 0);
  CHECK(si7021_format_centi(buf, sizeof buf, -4685) == 6 && strcmp(buf, "-46.85") == 0);
  CHECK(si7021_format_centi(buf, sizeof buf, 0) == 4 && strcmp(buf, "0.00") == 0);
  CHECK(si7021_format_centi(buf, 4, 2305) == 0);  /* too small: refuses, doesn't truncate */

  return CHECK_DONE("si7021_conv");
}
