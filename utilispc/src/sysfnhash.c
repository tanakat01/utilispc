#include "constdef.h"
#include "defvar.h"

/* Cの文字列に対して適当なハッシュ値を計算する */
/* Compute a hash of a C string. */

int hashstr(char *str, int len)
{
  uint32_t hval=0;
  int i;

  for(i=0;i<len;i++)
    hval+=(uint32_t)(unsigned char)*str++<<(i%6);
  return hval&(MAXFIX);
}

static uint32_t hashall(WORD a)
{
  int t,i,len;
  uint32_t val;

  if((t=tag(a))==CONS)
    return ((hashall(car(a))<<1)+hashall(cdr(a)))<<3;
  else if(t==FIXNUM)return (uint32_t)fixbits(a);
  else if(t==SYMBOL)
    a=prname(a);
  if((t=otag(a))!=STRING){
    switch(t){
#ifndef NO_FLONUM
    case FLONUM: {
      uint32_t limbs[2];
      memcpy(limbs, a + FLOVAL, sizeof(limbs));
      return (uint32_t)fixbits(itofix((limbs[0]+limbs[1]) & MAXFIX));
    }
#endif
#ifndef NO_BIGNUM
    case BIGNUM:
      len=fixtoi(osize(a));
      for(i=val=0;i<len;i++)val+=bigcodes(a,i);
      return (uint32_t)fixbits(itofix(val & MAXFIX));
#endif
    default: /* vec,stream,reference */
      return 0;
    }
  }
  return (uint32_t)fixbits(itofix(hashstr((char *)stringcodes(a),fixtoi(osize(a)))));
}

WORD hash_f(int na, WORD *fp)
{
  if(na!=1)parerr();
  return wordbits(hashall(ag(0)) & ~15u);
}
