/* @(#)sysfnfix.c  1.6 90/07/30 */
#include "constdef.h"
#include "defvar.h"

static int fix_argument(WORD arg)
{
  if (tag(arg) != FIXNUM)
    typeerr1(arg);
  return fixtoi(arg);
}

WORD fixzerop_f(int na, WORD *fp)
{
  if (na != 1) parerr();
  return fix_argument(ag(0)) == 0 ? true : nil;
}

WORD fixplusp_f(int na, WORD *fp)
{
  if (na != 1) parerr();
  return fix_argument(ag(0)) > 0 ? true : nil;
}

WORD fixminp_f(int na, WORD *fp)
{
  if (na != 1) parerr();
  return fix_argument(ag(0)) < 0 ? true : nil;
}

WORD fixeq_f(int na, WORD *fp)
{
  if (na != 2) parerr();
  int right = fix_argument(ag(0));
  return fix_argument(ag(1)) == right ? true : nil;
}

WORD fixneq_f(int na, WORD *fp)
{
  return fixeq_f(na, fp) == nil ? true : nil;
}

static WORD ordered(int na, WORD *fp, int ascending, int strict)
{
  if (na == 0) return true;
  int right = fix_argument(ag(0));
  for (int i = 1; i < na; ++i) {
    int left = fix_argument(ag(i));
    if ((strict && left == right) ||
        (ascending ? left > right : left < right))
      return nil;
    right = left;
  }
  return true;
}

WORD fixgt_f(int na, WORD *fp) { return ordered(na, fp, 0, 1); }
WORD fixge_f(int na, WORD *fp) { return ordered(na, fp, 0, 0); }
WORD fixlt_f(int na, WORD *fp) { return ordered(na, fp, 1, 1); }
WORD fixle_f(int na, WORD *fp) { return ordered(na, fp, 1, 0); }

WORD fixdifference_f(int na, WORD *fp)
{
  if (na == 0) parerr();
  if (na == 1) return itofix(-fix_argument(ag(0)));
  uint32_t result = fix_argument(ag(na - 1));
  for (int i = na - 2; i >= 0; --i)
    result -= (uint32_t)fix_argument(ag(i));
  return itofix(result);
}

WORD fixplus_f(int na, WORD *fp)
{
  uint32_t result = 0;
  for (int i = 0; i < na; ++i)
    result += (uint32_t)fix_argument(ag(i));
  return itofix(result);
}

WORD fixtimes_f(int na, WORD *fp)
{
  uint32_t result = 1;
  for (int i = 0; i < na; ++i)
    result *= (uint32_t)fix_argument(ag(i));
  return itofix(result);
}

WORD fixquotient_f(int na, WORD *fp)
{
  if (na == 0) parerr();
  int result = fix_argument(ag(na - 1));
  for (int i = 0; i < na - 1; ++i) {
    int divisor = fix_argument(ag(i));
    if (!divisor) zerodiverr(fp);
    result /= divisor;
  }
  return itofix(result);
}

WORD fixremainder_f(int na, WORD *fp)
{
  if (na != 2) parerr();
  int divisor = fix_argument(ag(0));
  if (!divisor) zerodiverr(fp);
  return itofix(fix_argument(ag(1)) % divisor);
}

WORD fixadd1_f(int na, WORD *fp)
{
  if (na != 1) parerr();
  return itofix(fix_argument(ag(0)) + 1);
}

WORD fixsub1_f(int na, WORD *fp)
{
  if (na != 1) parerr();
  return itofix(fix_argument(ag(0)) - 1);
}

WORD logor_f(int na, WORD *fp)
{
  int result = 0;
  for (int i = 0; i < na; ++i)
    result |= fix_argument(ag(i));
  return itofix(result);
}

WORD logand_f(int na, WORD *fp)
{
  int result = -1;
  for (int i = 0; i < na; ++i)
    result &= fix_argument(ag(i));
  return itofix(result);
}

WORD logxor_f(int na, WORD *fp)
{
  int result = 0;
  for (int i = 0; i < na; ++i)
    result ^= fix_argument(ag(i));
  return itofix(result);
}

WORD logshift_f(int na, WORD *fp)
{
  if (na != 2) parerr();
  int shift = fix_argument(ag(0));
  int value = fix_argument(ag(1));
  if (shift >= 28) return itofix(0);
  if (shift <= -28) return itofix(value < 0 ? -1 : 0);
  if (shift >= 0) return itofix((uint32_t)value << shift);
  return itofix(value >> -shift);
}

WORD fixexpt_f(int na, WORD *fp)
{
  if (na != 2) parerr();
  int exponent = fix_argument(ag(0));
  uint32_t base = fix_argument(ag(1));
  uint32_t result = 1;
  for (; exponent > 0; exponent /= 2) {
    if (exponent & 1) result *= base;
    base *= base;
  }
  return itofix(result);
}
