/* @(#)alloc.c	1.7 90/07/30 */

#include <math.h>
#include "constdef.h"
#include "defvar.h"

extern int heapsize;

/* ヒープの空き容量を確認し、必要に応じて回収と拡張を行う。
 * Check available heap space and collect or grow when needed. */
static void ensure_space(size_t slots, WORD *fp)
{
  if (slots > MAXFIX / WORD_BYTES)
    goto exhausted;
  if (slots >= (size_t)(heapbottom - heap))
    gc((int)(slots * WORD_BYTES), fp);
  if (slots < (size_t)(heapbottom - heap))
    return;

  size_t needed = (size_t)(heap - heaptop) + slots + 1;
  size_t bytes = needed * WORD_BYTES;
  if (bytes <= MAXFIX) {
    size_t increased = (size_t)heapsize * 2;
    if (increased > bytes)
      bytes = increased;
    if (bytes > MAXFIX)
      bytes = MAXFIX;
    if (extendheap((int)bytes, fp) == true)
      return;
  }

exhausted:
  fputs("UtiLisp/C: Lisp heap exhausted\n", stderr);
  exit(1);
}

static WORD allocate_slots(size_t slots, unsigned type)
{
  WORD object = (WORD)heap + type;
  heap += slots;
  return object;
}

WORD alcons(WORD a, WORD d, WORD *fp)
{
  WORD ptr;

  if ((size_t)(heapbottom - heap) <= CONSSIZE) {
    l(0)=a;
    l(1)=d;
    ensure_space(CONSSIZE,fp-2);
    a=l(0);
    d=l(1);
  }
  ptr=allocate_slots(CONSSIZE,CONS);
  car(ptr)=a;cdr(ptr)=d;
  return ptr;
}

WORD allist(int na, WORD *fp, WORD last)
{
  WORD ptr,*sp;
  int size=na*CONSSIZE;

  if(na==0)
    return last;
  if ((size_t)(heapbottom - heap) <= (size_t)size) {
    l(0)=last;
    ensure_space(size,fp-1);
    last=l(0);
  }
  ptr=allocate_slots(size,CONS);
  car(ptr)= *fp;
  cdr(ptr)=last;
  ptr+=CONSSIZE*sizeof(WORD);
  for(sp=fp+1;--na>0;ptr+=CONSSIZE*sizeof(WORD)){
    car(ptr)= *sp++;cdr(ptr)=ptr-CONSSIZE*sizeof(WORD);
  }
  return ptr-CONSSIZE*WORD_BYTES;
}

WORD alsymbol(WORD pname, WORD *fp)
{
  WORD ptr;

  if ((size_t)(heapbottom - heap) <= SYMBOLSIZE) {
    l(0)=pname;
    ensure_space(SYMBOLSIZE,fp-1);
    pname=l(0);
  }
  ptr=allocate_slots(SYMBOLSIZE,SYMBOL);
  value(ptr)=UNBOUND;
  prname(ptr)=pname;
  plist(ptr)=nil;
  definition(ptr)=(WORD)uderr;
  return ptr;
}

/* pname:Cの文字列 */
/* pname is a C string. */

WORD alsym(char *pname, int len, WORD *fp)
{
  return alsymbol(alnstring(pname,len,fp),fp);
}

#ifndef NOSYMROOT
void setroot(WORD sym, char *pname, int len, WORD *fp)
{
  WORD str;

  str=alnstring(pname,len,fp);
  value(sym)=UNBOUND;
  prname(sym)=str;
  plist(sym)=nil;
  definition(sym)=(WORD)uderr;
}
#endif

/* strbuf(Cの文字列)に対応するLISPの文字列型を作る */
/* Construct a Lisp string from the C string strbuf. */

WORD alstring(char *strbuf, WORD *fp)
{
  return alnstring(strbuf,strlen(strbuf),fp);
}

/* strbufから始まるn文字の文字列(NULL文字では終らない) */
/* に対応す文字列型を返す                              */
/* Return a Lisp string containing n bytes from strbuf, which need not be NUL-terminated. */

WORD alnstring(char *strbuf, int n, WORD *fp)
{
  int size=STRING_SLOTS(n);
  WORD ptr;

  ensure_space(size,fp);
  ptr=allocate_slots(size,OTHERS);
  otag(ptr)=STRING;	/* set tag */
  osize(ptr)=itofix(n);
  memcpy(stringcodes(ptr),strbuf,n);
  *(stringcodes(ptr)+n)=0;
  return ptr;
}

WORD alstrspace(int n, WORD *fp)
{
  int size=STRING_SLOTS(n);
  WORD ptr;

  ensure_space(size,fp);
  ptr=allocate_slots(size,OTHERS);
  otag(ptr)=STRING;	/* set tag */
  osize(ptr)=itofix(n);
  *(stringcodes(ptr)+n)=0;
  return ptr;
}

/* sizeの大きさの配列 */
/* Allocate a vector with size elements. */

WORD alvector(int size, WORD *fp)
{
  WORD ptr;
  int i;

  ensure_space(size+VECSIZE,fp);
  ptr=allocate_slots(size+VECSIZE,OTHERS);
  otag(ptr)=VECTOR;
  osize(ptr)=itofix(size);
  for(i=0;i<size;i++)
    vecelm(ptr,i)=nil;
  return ptr;
}

#ifndef NO_BIGNUM
/* sizeで示されるbignumの領域を確保する */
/* Allocate a bignum with room for size limbs. */
WORD albignum(int size, WORD *fp) 
         
{
  WORD ptr;

  ensure_space(size+BIGSIZE,fp);
  ptr=allocate_slots(size+BIGSIZE,OTHERS);
  otag(ptr)=BIGNUM;
  osize(ptr)=itofix(size);
  return ptr;
}
#endif

WORD alstream(WORD name, WORD *fp)
{
  WORD ptr;

  if ((size_t)(heapbottom - heap) <= STREAMSIZE) {
    l(0)=name;
    ensure_space(STREAMSIZE,fp-1);
    name=l(0);
  }
  ptr=allocate_slots(STREAMSIZE,OTHERS);
  otag(ptr)=STREAM;
  osize(ptr)=itofix(0);
  filname(ptr)=name;
  fildes(ptr)= 0;
  curpos(ptr)=recend(ptr)=0;
  mode(ptr)=NOTOPEN;
  return ptr;
}

/* sizeの大きさのコード領域を確保する(sizeはリテラル) */
/* Allocate a code object with size literals. */

WORD alcode(int size, WORD *fp)
{
  WORD ptr;
  int i;

  ensure_space(size+CODESIZE,fp);
  ptr=allocate_slots(size+CODESIZE,OTHERS);
  otag(ptr)=CODE;
  funcname(ptr)=nil;
  minarg(ptr)=maxarg(ptr)=itofix(0);
  for(i=0;i<size;i++)
    literal(ptr,i)=nil;
  osize(ptr)=itofix(size);
  return ptr;
}

#ifdef OBJECTSPECIAL
/* 特殊形式に対応する領域を確保する */
/* Allocate an object for a special form. */

WORD alspec(WORD *fp)
{
  WORD ptr;

  ensure_space(SPECSIZE,fp);
  ptr=allocate_slots(SPECSIZE,OTHERS);
  otag(ptr)=SPECIAL;
  funcname(ptr)=nil;
  return ptr;
}
#endif

#ifndef NO_FLONUM
/* fvalに対応する浮動小数点型を作る */
/* Construct a floating-point object holding fval. */

WORD alflonum(double fval, WORD *fp)
{
  WORD ptr;

  if(!isfinite(fval)) fpoferr(fp);
  ensure_space(FLOSIZE,fp);
  ptr=allocate_slots(FLOSIZE,OTHERS);
  otag(ptr)=FLONUM;
  store_floval(ptr,fval);
  return ptr;
}
#endif
