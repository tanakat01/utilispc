#ifndef UTILISP_CONSTDEF_H
#define UTILISP_CONSTDEF_H

/* @(#)constdef.h	1.6 7/30/90 */
#include <config.h>
#include <stdint.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>

#ifdef HAVE_SYS_WAIT_H
#include <sys/wait.h>
#endif

#include <sys/times.h>
#include <signal.h>
#include <setjmp.h>

#ifdef HAVE_FCNTL_H
#include <fcntl.h>
#endif

#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif

#ifndef __EMSCRIPTEN__
#include <sys/syscall.h>
#endif
#include <ctype.h>
#include <string.h>

#ifdef HAVE_VFORK_H
#include <vfork.h>
#endif

#ifdef HAVE_ALLOCA_H
#include <alloca.h>
#endif

#ifdef HAVE_IEEE_HANDLER
#include <floatingpoint.h>
#endif

typedef char *WORD;
typedef WORD (*FP)(int, WORD *);
typedef WORD (*SpecialFP)(WORD, WORD *);

#define WORD_BYTES sizeof(WORD)
#define SLOTS_FOR_BYTES(n) (((n) + WORD_BYTES - 1) / WORD_BYTES)

#if defined(AP1000) && !defined(APLIB)
#define open sys_open
#define read sys_read
#define write sys_write
#define close sys_close
#define chdir sys_chdir
#define getenv sys_getenv
#define time sys_time 
#define getpid sys_getpid
#define putenv sys_putenv
#define signal sys_signal
#define syscall sys_syscall
#define localtime sys_localtime
#define times sys_times
#define sigsetmask(x) 
#endif

#ifndef _setjmp
#define _setjmp setjmp
#endif

#ifndef _longjmp
#define _longjmp longjmp
#endif

/* C-Utilisp におけるデータの内部表現。
 * Internal object representation in UtiLisp/C. */
#define TAGBIT 3

#define tag(l) ((uintptr_t)(l)&3)
#define tag3(l) ((uintptr_t)(l)&7)

#define FIXNUM 0
#define SYMBOL 1
#define CONS 2
#define OTHERS 3

#define OTAGS 4
/* 1. 整数型。下位4ビットは 0000、残り28ビットは符号付きの値。
 * Fixnum. The low four bits are 0000 and the remaining 28 bits hold the signed value. */
#define FIX1 (16)
#define fixbits(x) ((int32_t)(uintptr_t)(x))
#define wordbits(x) ((WORD)(intptr_t)(int32_t)(x))
#define itofix(i) wordbits((uint32_t)(i) << 4)
#define fixtoi(f) (fixbits(f) / FIX1)
#define MAXFIX (256*256*256*8-1)
#define MINFIX (-256*256*256*8)

#ifdef TAGGED_ARITHMETIC
#ifdef __GNUC__
__inline static const WORD tadd(WORD a,WORD b)
{
  WORD value;

  __asm("taddcctv %2,%1,%0" 
	: "=r" (value)
	: "r" (a) 
	, "r" (b) : "cc","g2");
  return value;
}
__inline static const WORD tsub(WORD a,WORD b)
{
  WORD value;

  __asm("tsubcctv %2,%1,%0" 
	: "=r" (value)
	: "r" (b) 
	, "r" (a) : "cc","g2");
  return value;
}
#else __GNUC__
WORD tadd(),tsub();
#endif __GNUC__
#else /* TAGGED_ARITHMETIC */
#define tadd(a,b) wordbits((uint32_t)fixbits(a)+(uint32_t)fixbits(b))
#define tsub(a,b) wordbits((uint32_t)fixbits(a)-(uint32_t)fixbits(b))
#endif /* TAGGED_ARITHMETIC */


/* 2. シンボルアトム。タグは01。値、表示名、属性リスト、関数定義の4スロット。
 * Symbol. Tag 01. Four slots hold the value, print name, property list and function definition. */
#define VALUE -1
#define PNAME (WORD_BYTES-1)
#define PLIST (2*WORD_BYTES-1)
#define DEFINITION (3*WORD_BYTES-1)

#define value(l) (*(WORD *)((l)+VALUE))
#define prname(l) (*(WORD *)((l)+PNAME))
#define plist(l) (*(WORD *)((l)+PLIST))
#define definition(l) (*(WORD *)((l)+DEFINITION))

/* 未束縛な値セルにはこの識別値を入れる。
 * Unbound value cells hold this sentinel. */
#define UNBOUND ((WORD)0xfffffff1)

#define SYMBOLSIZE 4

/* 3. コンスセル。タグは10。本体は car と cdr の2スロット。
 * Cons. Tag 10. The body holds two slots, car and cdr. */
#define CDR (WORD_BYTES-2)
#define CAR -2

#define car(l) (*(WORD *)((l)+CAR))
#define cdr(l) (*(WORD *)((l)+CDR))
#define CONSSIZE 2

/* 4. その他の型。タグは11。本体の先頭に型タグ、可変長の場合は次に長さを置く。
 * Other objects. Tag 11. The body starts with a type tag and, for variable-sized objects, a length. */
#define TAGPOS -3
#define BLOCKSIZE (WORD_BYTES-3)

#define otag(l) (*(uintptr_t *)((l)+TAGPOS))
#define osize(l) (*(WORD *)((l)+BLOCKSIZE))

#ifndef NO_FLONUM
#define FLONUM 4
#endif

#ifndef NO_BIGNUM
#define BIGNUM 12
#endif

#if !defined(HAVE_ETEXT) && !defined(HAVE_GET_ETEXT)
#define OBJECTSPECIAL
#endif

#define VECTOR 28
#define STRING 36
#define STREAM 44
#define CODE 52
#ifdef OBJECTSPECIAL
#define SPECIAL 60
#endif

#ifndef NO_FLONUM
/* 4.1 浮動小数点。タグの直後に double を格納する。
 * Flonum. A double follows the object tag. */
#define FLOVAL (WORD_BYTES-3)
/* double の境界要件は WORD と異なる場合がある。
 * A double may have stricter alignment than a WORD. */
static inline double floval(WORD addr)
{
  double value;
  memcpy(&value, addr+FLOVAL, sizeof(value));
  return value;
}
static inline void store_floval(WORD addr, double value)
{
  memcpy(addr+FLOVAL, &value, sizeof(value));
}
#define FLOSIZE (1 + SLOTS_FOR_BYTES(sizeof(double)))
#endif /* NO_FLONUM */

#ifndef NO_BIGNUM
/* 4.2 多倍長整数。タグと長さの直後に連続した32ビットの桁を格納する。
 * Bignum. The tag and length are followed by contiguous 32-bit limbs. */
#define BIGCODES (2*WORD_BYTES-3)
#define bigcodes(l,i) (*(unsigned int *)((l)+BIGCODES+(i)*4))

#define SIGNMASK 0x80000000
#define BIGSIZE 2
#endif

#define deref(l) (*(WORD *)((l)+TAGPOS))
#define reference(vec,index) ((vec)+(2+(index))*WORD_BYTES)

/* 4.4 ベクター。長さは fixnum。要素はインデックス0から連続する。
 * Vector. The length is a fixnum. Elements follow, starting at index zero. */
#define VECELM (2*WORD_BYTES-3)
#define vecelm(l,i) (*(WORD *)((l)+VECELM+(size_t)(i)*WORD_BYTES))
#define VECSIZE 2

/* 4.5 文字列。バイト数は fixnum。途中の NUL もデータとして保持する。
 * デバッグ用に末尾へ NUL を追加する。
 * String. The byte count is a fixnum. Embedded NUL bytes are data.
 * An extra NUL terminates the string for debugging. */
#define STRINGCODES (2*WORD_BYTES-3)
#define stringcodes(l) ((unsigned char *)((l)+STRINGCODES))
#define STRINGSIZE 2
#define STRING_SLOTS(n) (STRINGSIZE + SLOTS_FOR_BYTES((size_t)(n) + 1))

/* 4.6 ストリーム。長さスロットは未使用。名前、カーソル、レコード終端、
 * モード、行番号用スロット、ファイル記述子と512バイトのバッファを持つ。
 * Stream. The length slot is unused. The body holds the name, cursor, record end,
 * mode, line number slot, file descriptor and a 512-byte buffer. */
#define FILNAME (2*WORD_BYTES-3) /* if string stream this field is the string */
#define CURPOS (3*WORD_BYTES-3)
#define RECEND (4*WORD_BYTES-3)
#define MODE (5*WORD_BYTES-3)
#define LINEIO (6*WORD_BYTES-3)
#define FILDES (7*WORD_BYTES-3)
#define BUFTOP (8*WORD_BYTES-3)
#define BUFSIZE 512
#define filname(l) (*(WORD *)((l)+FILNAME))
#define fildes(l) (*(int *)((l)+FILDES))
#define curpos(l) (*(int *)((l)+CURPOS))
#define recend(l) (*(int *)((l)+RECEND))
#define buftop(l) ((unsigned char *)((l)+BUFTOP))
#define peekch(l) (*(buftop(l)+curpos(l)))
#define mode(l) (*(int *)((l)+MODE))
#define STREAMSIZE (8 + SLOTS_FOR_BYTES(BUFSIZE))

#define NOTOPEN 0
#define INOPEN 1
#define OUTOPEN 2
#define STRINGSTREAM 4
/* 4.7 コード。リテラル数、関数名、C 関数ポインタ、引数個数の範囲、
 * リテラル列をタグの後に格納する。
 * Code. The tag is followed by the literal count, function name, C entry point,
 * argument count bounds and literal slots. */
#define FUNCNAME (2*WORD_BYTES-3)
#define CODETOP (3*WORD_BYTES-3)
#define MINARG (4*WORD_BYTES-3)
#define MAXARG (5*WORD_BYTES-3)
#define LITERAL (6*WORD_BYTES-3)
#define CODESIZE 6

#define funcname(l) (*(WORD *)((l)+FUNCNAME))
#define codetop(l) (*(FP *)((l)+CODETOP))
#define minarg(l) (*(WORD *)((l)+MINARG))
#define maxarg(l) (*(WORD *)((l)+MAXARG))
#define literal(l,i) (*(WORD *)((l)+LITERAL+(size_t)(i)*WORD_BYTES))

/* 4.8 特殊形式。旧 etext 方式では下位2ビットが00の関数ポインタを
 * タグ付きポインタとして使う。通常の形式では関数ポインタと名前を保持する。
 * Special form. The old etext scheme tagged a function pointer whose low bits were 00.
 * The current layout stores a function pointer and a name in the object. */
#ifdef OBJECTSPECIAL
#define SPECTOP (WORD_BYTES-3)
#define spectop(l) (*(SpecialFP *)((l)+SPECTOP)) 
#define SPECSIZE 3
#endif

#define code(l) (tag(l)==OTHERS && otag(l)==CODE)
#define atom(l) (((uintptr_t)(l)&3)!=CONS)
#define consp(l) (((uintptr_t)(l)&3)==CONS)
#define symbol(l) (((uintptr_t)(l)&3)==SYMBOL)
#ifdef OBJECTSPECIAL
#define spec(l) (tag(l)==OTHERS && otag(l)==SPECIAL)
#else
#define spec(l) (tag(l)==OTHERS && (int *)(l)<etext)
#endif

/* スタック操作マクロ。 / Stack operations. */
WORD *utilisp_stack_slot(WORD *fp, size_t count);
#define enter(n) (sp=utilisp_stack_slot(fp,n))
#define push(l) (* (sp=utilisp_stack_slot(sp,1))=(l))
#define pop() (*fp++)
#define see() (*fp)
#define discard() (fp++)
#define l(n) (*utilisp_stack_slot(fp,(n)+1))
#define ag(n) *(fp+(n))

#ifdef INVALID_ACCESS_JUMP
#define stack_overflow() value(UNBOUND)=0
#else
void utilisp_stack_overflow(void);
#define stack_overflow() utilisp_stack_overflow()
#endif

#ifdef NO_MMAP_STACK_CHECK
#define pushb(l) (bstack<=bstacktop?(stack_overflow(), (WORD)0):(*--bstack=(l)))
#else
#define pushb(l) (*--bstack=(l))
#endif
#define popb() (*bstack++)
#define discardb() (bstack++)
#define bind(sym,val) (checkb(1),pushb(sym),pushb(value(sym)),value(sym)=val)
#ifdef NO_MMAP_STACK_CHECK
#define checkb(n) ((size_t)(bstack-bstacktop) < (size_t)(n)*2 ? (stack_overflow(),0) : 0)
#else
#define checkb(n)
#endif

#ifdef NO_MMAP_STACK_CHECK
#define pushcb(l) (cstack<=cstacktop?(stack_overflow(), (WORD)0):(*--cstack=(l)))
#else
#define pushcb(l) (*--cstack=(l))
#endif
#define discardcb() (cstack++)

#ifdef NO_MMAP_STACK_CHECK
#define pushe() (estack<=estacktop ? (stack_overflow(),0) : (--estack,0))
#else
#define pushe() (--estack)
#endif


/* エラー処理を呼ぶマクロ。 / Error dispatch. */

#ifdef ALIGN_TYPE_CHECK
#define nofixerr(l) (*(int *)l=0)
#define nosymerr(l) (value(l)=(WORD)0)
#define noconserr(l) (car(l)=(WORD)0)
#define nooterr(l) (otag(l)=0)
#else /* ALIGN_TYPE_CHECK */
#define nofixerr typeerr1
#define nosymerr typeerr1
#define noconserr typeerr1
#define nooterr typeerr1
#endif /* ALIGN_TYPE_CHECK */

#ifdef INVALID_ACCESS_JUMP
#define PARERR 0xfffffff8
#define parerr() (*(int *)PARERR=0)
#endif


/* 型検査と変換。 / Type checks and coercion. */
#ifdef TAGGED_ARITHMETIC
#ifdef __GNUC__
#define avoid_g2() ({__asm("" : : : "g2");0;})
#else
#define avoid_g2() 0
#endif
#define slow_checkfix(x,y) (avoid_g2(),x=tsub(y,(WORD)0))
#define checkfix(x,y) (avoid_g2(),x=(y))

#else /* TAGGED_ARITHMETIC */

#define slow_checkfix(x,y) (tag(x=(y))!=FIXNUM?(nofixerr(x),x):x)
#define checkfix(x,y) (tag(x=(y))!=FIXNUM?(nofixerr(x),x):x)
#endif /* TAGGED_ARITHMETIC */

#ifdef ALIGN_TYPE_CHECK
#define checksym(x,y) (x=(y))
#define checkcons(x,y) (x=(y))
#define checkothers(x,y) (x=(y))
#else
#define checksym(x,y) (tag(x=(y))!=SYMBOL?(nosymerr(x),x):x)
#define checkcons(x,y) (tag(x=(y))!=CONS?(noconserr(x),x):x)
#define checkothers(x,y) (tag(x=(y))!=OTHERS?(nooterr(x),x):x)
#endif

#define checkstr(x,y) (tag(x=(tag(x=(y))==SYMBOL?prname(x):x))!=OTHERS\
			?(nooterr(x),x):(otag(x)!=STRING?(nofixerr(x),x):x))
static inline WORD character_value(WORD object);
#define checkchar(x,y) (x = character_value(y))
#define checkstream(x,y) (tag(x=(y))!=OTHERS?(nooterr(x),x):\
					(otag(x)!=STREAM?(nosymerr(x),x):x))
#define checkvec(x,y) (tag(x=(y))!=OTHERS?(nooterr(x),x):\
				(otag(x)!=VECTOR?(nosymerr(x),x):x))
#define checkref(x,y) (tag(x=(y))!=OTHERS?(nooterr(x),x):\
			(tag3(otag(x))==OTAGS?(nosymerr(x),x):x))
#define checkcode(x,y) (tag(x=(y))!=OTHERS?(nooterr(x),x):\
			(otag(x)!=CODE?(nosymerr(x),x):x))
#ifndef NO_FLONUM
#define checkflo(x,y) (tag(x=(y))!=OTHERS?(nooterr(x),x):\
			(otag(x)!=FLONUM?(nosymerr(x),x):x))
#ifdef NO_BIGNUM
#define coflo(x,y,fp) (tag(x=(y))==FIXNUM?(double)(fixtoi(x)):\
		(tag(x)!=OTHERS?(nooterr(x),0.0):\
		(otag(x)==FLONUM?floval(x):(nofixerr(x),0.0))))
#else /*  NO_BIGNUM */
#define coflo(x,y,fp) (tag(x=(y))==FIXNUM?(double)(fixtoi(x)):\
		(tag(x)!=OTHERS?(nooterr(x),0.0):\
		(otag(x)==FLONUM?floval(x):\
		(otag(x)==BIGNUM?bigtoflo(x):(nofixerr(x),0.0)))))
#endif /*  NO_BIGNUM */
#endif /* NO_FLONUM */

#ifndef NO_BIGNUM
#define checkbig(x,y) (tag(x=(y))!=OTHERS?(nooterr(x),x):\
			(otag(x)!=BIGNUM?(nosymerr(x),x):x))
#endif

struct lispenv {
  int envtag;
  WORD envobj;
  WORD *bstack;
  WORD *cstack;
  jmp_buf *envbuf;
};

#define EVAL(src,fp,a,d,t) \
  (((t=tag(a=(src)))==SYMBOL)? \
   (((d=value(a))==UNBOUND)?(ubverr(a,fp),a):d) : \
   (t==CONS)?eval(a,fp):a)


/* 文字は0から255までの整数、または空でない文字列の先頭バイト。
 * A character is a byte value or the first byte of a nonempty string. */
void typeerr1(WORD);
static inline WORD character_value(WORD object)
{
  if (tag(object) == SYMBOL)
    object = prname(object);
  if (tag(object) == OTHERS && otag(object) == STRING &&
      fixtoi(osize(object)) > 0)
    return itofix(*stringcodes(object));
  if (tag(object) == FIXNUM && fixtoi(object) >= 0 && fixtoi(object) <= 255)
    return object;
  typeerr1(object);
  return object;
}

#ifndef HAVE_MEMMOVE
#ifdef HAVE_BCOPY
#define memmove(s1,s2,len) bcopy(s2,s1,len)
#else
void *memmove(void *s1, const void *s2, size_t n);
#endif
#endif

#endif
