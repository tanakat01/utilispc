/* @(#)gc.c  1.7 90/07/30 */
#include <time.h>
#include "constdef.h"
#include "defvar.h"

extern int heapsize, lstacksize;
static int gccount, gctime;

struct collection {
  WORD *from, *limit;
  WORD *to, *next, *end;
};

static int in_space(WORD object, WORD *base, WORD *limit)
{
  uintptr_t address = (uintptr_t)object;
  return address >= (uintptr_t)base && address < (uintptr_t)limit;
}

static size_t object_slots(WORD object)
{
  switch (otag(object)) {
  case SPECIAL: return SPECSIZE;
  case STREAM: return STREAMSIZE;
#ifndef NO_FLONUM
  case FLONUM: return FLOSIZE;
#endif
#ifndef NO_BIGNUM
  case BIGNUM: return BIGSIZE + fixtoi(osize(object));
#endif
  case STRING: return STRING_SLOTS(fixtoi(osize(object)));
  case CODE: return CODESIZE + fixtoi(osize(object));
  case VECTOR: return VECSIZE + fixtoi(osize(object));
  default: abort();
  }
}

static WORD forward(struct collection *gc, WORD object)
{
  unsigned type = tag(object);
  if (type == FIXNUM || !in_space(object, gc->from, gc->limit))
    return object;

  WORD *first = (WORD *)(object - type);
  WORD old = *first;
  if (tag(old) == type && in_space(old, gc->to, gc->next))
    return old;

  size_t slots;
  if (type == CONS)
    slots = CONSSIZE;
  else if (type == SYMBOL)
    slots = SYMBOLSIZE;
  else if (tag3(old) == OTAGS)
    slots = object_slots(object);
  else {
    /* ベクタ内の参照から先頭を探す。
     * Find the vector header from an interior reference. */
    WORD header = object - WORD_BYTES;
    while (tag3(otag(header)) != OTAGS &&
           !(tag(otag(header)) == OTHERS &&
             in_space((WORD)otag(header), gc->to, gc->next)))
      header -= WORD_BYTES;
    return forward(gc, header) + (object - header);
  }

  if (slots > (size_t)(gc->end - gc->next))
    abort();

  WORD copy = (WORD)gc->next + type;
  memcpy(gc->next, first, slots * WORD_BYTES);
  gc->next += slots;
  *first = copy;
  if (type == CONS || type == SYMBOL) {
    /* 走査時に使う元のオブジェクトと第1スロットを退避する。
     * Save the original object and first slot for the scan. */
    WORD *saved = (WORD *)(copy - type);
    saved[0] = object;
    saved[1] = old;
  }
  return copy;
}

static void copy_roots(struct collection *gc, WORD *fp)
{
  for (size_t i = 0; i < ROOTSIZE; i++)
    root[i] = forward(gc, root[i]);
#ifndef NOSYMROOT
  for (size_t i = 0; i < SYMROOTSIZE; i++)
    symroot[i] = forward(gc, symroot[i]);
#endif
  loopval = forward(gc, loopval);
  progval = forward(gc, progval);
  progtag = forward(gc, progtag);
  catchval = forward(gc, catchval);
  catchtag = forward(gc, catchtag);
  for (WORD *p = bstack; p < bstackbottom; p++)
    *p = forward(gc, *p);
  for (WORD *p = cstack; p < cstackbottom; p++)
    *p = forward(gc, *p);
  for (struct lispenv *env = estack; env < estackbottom; env++)
    env->envobj = forward(gc, env->envobj);
  for (WORD *p = fp; p < lstackbottom; p++)
    *p = forward(gc, *p);
}

static void scan(struct collection *gc)
{
  for (WORD *slot = gc->to; slot < gc->next;) {
    WORD original = slot[0];
    switch (tag(original)) {
    case CONS:
      slot[0] = forward(gc, slot[1]);
      slot[1] = forward(gc, cdr(original));
      slot += CONSSIZE;
      continue;
    case SYMBOL:
      slot[0] = forward(gc, slot[1]);
      slot[1] = forward(gc, prname(original));
      slot[2] = forward(gc, plist(original));
      slot[3] = forward(gc, definition(original));
      slot += SYMBOLSIZE;
      continue;
    }
    WORD object = (WORD)slot + OTHERS;
    switch (otag(object)) {
    case VECTOR:
      for (int i = 0; i < fixtoi(osize(object)); i++)
        vecelm(object, i) = forward(gc, vecelm(object, i));
      break;
    case CODE:
      for (int i = 0; i < fixtoi(osize(object)); i++)
        literal(object, i) = forward(gc, literal(object, i));
      funcname(object) = forward(gc, funcname(object));
      break;
    case SPECIAL:
      funcname(object) = forward(gc, funcname(object));
      break;
    case STREAM:
      filname(object) = forward(gc, filname(object));
      break;
    }
    slot += object_slots(object);
  }
}

static void collect(WORD *destination, size_t slots, WORD *fp)
{
  struct collection gc = {heaptop, heapbottom, destination, destination,
                          destination + slots};
  copy_roots(&gc, fp);
  scan(&gc);
  heaptop = destination;
  heapbottom = gc.end;
  heap = gc.next;
}

WORD gc(int size, WORD *fp)
{
  clock_t before = clock();
  size_t slots = (size_t)heapsize / WORD_BYTES;
  WORD *destination = heaptop == allheaptop ? allheaptop + slots : allheaptop;
  collect(destination, slots, fp);
  gccount++;
  clock_t after = clock();
  if (before != (clock_t)-1 && after != (clock_t)-1)
    gctime += (int)((double)(after - before) * sysconf(_SC_CLK_TCK) / CLOCKS_PER_SEC);
  if (value(gc_hook) == UNBOUND || value(gc_hook) == NULL)
    return nil;

  bind(gc_hook, UNBOUND);
  l(0) = itofix(size);
  WORD result = funcall(*bstack, 1, fp - 1);
  value(gc_hook) = popb();
  discardb();
  return result;
}

WORD extendheap(int new_size, WORD *fp)
{
  if (new_size < heapsize || new_size > MAXFIX)
    return nil;
  size_t slots = (size_t)new_size / WORD_BYTES;
  WORD *storage = malloc(2 * slots * WORD_BYTES);
  if (!storage)
    return nil;
  collect(storage, slots, fp);
  free(allheaptop);
  allheaptop = storage;
  allheapbottom = storage + 2 * slots;
  heapsize = new_size;
  return true;
}

WORD gc_f(int na, WORD *fp)
{
  WORD a;

  if(na==0)return gc(0,fp);
  else if(na==1){
    slow_checkfix(a,ag(0));
    return gc(fixtoi(a),fp+1);
  }
  else
    parerr();
}

WORD extendheap_f(int na, WORD *fp)
{
  WORD a;

  if(na==1){
    slow_checkfix(a,ag(0));
    return extendheap(fixtoi(a),fp+1);
  }
  else
    parerr();
}

WORD extendheapK_f(int na, WORD *fp)
{
  WORD a;

  if(na==1){
    slow_checkfix(a,ag(0));
    if (fixtoi(a) <= 0 || fixtoi(a) > MAXFIX / 1024) return nil;
    return extendheap(1024*fixtoi(a),fp+1);
  }
  else
    parerr();
}

WORD gccount_f(int na, WORD *fp)
{
  if(na!=0)parerr();
  return itofix(gccount);
}

WORD gctime_f(int na, WORD *fp)
{
  if(na!=0)parerr();
  return itofix(gctime);
}

WORD heapsize_f(int na, WORD *fp)
{
  if(na!=0)parerr();
  return itofix(heapsize);
}

WORD heapsizeK_f(int na, WORD *fp)
{
  if(na!=0)parerr();
  return itofix(heapsize/1024);
}

WORD heapfree_f(int na, WORD *fp)
{
  return itofix((char *)heapbottom-(char *)heap);
}

WORD heapfreeK_f(int na, WORD *fp)
{
  return itofix(((char *)heapbottom-(char *)heap)/1024);
}

WORD symsize_f(int na, WORD *fp)
{
  if(na!=0)parerr();
  return itofix(0);
}

WORD symfree_f(int na,WORD *fp)
{
  return itofix(0);
}
WORD fixsize_f(int na,WORD *fp)
{
  if(na!=0)parerr();
  return itofix(0);
}

WORD fixfree_f(int na,WORD *fp)
{
  if(na!=0)parerr();
  return itofix(0);
}

WORD stacksize_f(int na, WORD *fp)
{
  if(na!=0)parerr();
  return itofix(lstacksize);
}

WORD stack_used_f(int na, WORD *fp)
{
  if(na!=0)parerr();
  return itofix((char *)lstackbottom-(char *)fp);
}
WORD othersize_f(int na, WORD *fp)
{
  if(na!=0)parerr();
  return itofix(0);
}

WORD otherfree_f(int na, WORD *fp)
{
  if(na!=0)parerr();
  return itofix(0);
}

WORD stack_bottom_f(int na, WORD *fp)
{
  return itofix(0);
}
WORD stack_top_f(int na, WORD *fp)
{
  return itofix(0);
}
WORD stack_base_f(int na, WORD *fp)
{
  return itofix(0);
}

#define WMWORD 4

void init_stackWM(WORD *fp)
{
  WORD *ptr;
  struct lispenv *envptr;

  for(ptr= (WORD *)lstacktop;ptr<(WORD *)fp;ptr++)
    *ptr=(WORD)WMWORD;
  for(ptr=(WORD *)bstacktop;ptr<(WORD *)bstack;ptr++)
    *ptr=(WORD)WMWORD;
  for(ptr=(WORD *)cstacktop;ptr<(WORD *)cstack;ptr++)
    *ptr=(WORD)WMWORD;
  for(envptr=estacktop;envptr<estack;envptr++)
    envptr->envobj=(WORD)WMWORD;
}

WORD init_stackWM_f(int na, WORD *fp)
{
  if(na!=0) parerr();
  init_stackWM(fp);
  return nil;
}

WORD stackWM_f(int na, WORD *fp)
{
  WORD *ptr;
  struct lispenv *envptr;

  if(na!=0) parerr();
  l(0)=nil;
  l(1)=nil;
  for(envptr=estack;envptr<estack;envptr++)
    if(envptr->envobj!=(WORD)WMWORD)break;
  l(0)=alcons(itofix((char *)estackbottom-(char *)envptr),
	      itofix((char *)estackbottom-(char *)estacktop),fp-2);
  l(1)=alcons(l(0),nil,fp-2);
  for(ptr=(WORD *)cstacktop;ptr<(WORD *)cstack;ptr++)
    if(*ptr!=(WORD)WMWORD) break;
  l(0)=alcons(itofix((char *)cstackbottom-(char *)ptr),
	      itofix((char *)cstackbottom-(char *)cstacktop),fp-2);
  l(1)=alcons(l(0),l(1),fp-2);
  for(ptr=(WORD *)bstacktop;ptr<(WORD *)bstack;ptr++)
    if(*ptr!=(WORD)WMWORD) break;
  l(0)=alcons(itofix((char *)bstackbottom-(char *)ptr),
	      itofix((char *)bstackbottom-(char *)bstacktop),fp-2);
  l(1)=alcons(l(0),l(1),fp-2);
  for(ptr=(WORD *)lstacktop;ptr<(WORD *)fp;ptr++)
    if(*ptr!=(WORD)WMWORD) break;
  l(0)=alcons(itofix((char *)lstackbottom-(char *)ptr),
	      itofix((char *)lstackbottom-(char *)lstacktop),fp-2);
  l(1)=alcons(l(0),l(1),fp-2);
  return l(1);
}
