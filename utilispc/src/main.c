/* @(#)main.c  1.7 7/30/90 */
#include <errno.h>
#include "constdef.h"
#define MAIN
#include "defvar.h"

int heapsize = 16 * 1024 * 1024;
int lstacksize = 256 * 1024;
static int bstacksize = 128 * 1024;
static int cstacksize = 64 * 1024;
static int estacksize = 64 * 1024;

static void *allocate(size_t bytes)
{
  void *space = calloc(1, bytes);
  if (!space) {
    fputs("UtiLisp/C: cannot allocate runtime memory\n", stderr);
    exit(1);
  }
  return space;
}

void utilisp_init_memory(void)
{
  lstacktop = allocate(lstacksize);
  bstacktop = allocate(bstacksize);
  cstacktop = allocate(cstacksize);
  estacktop = allocate(estacksize);
  lstack = lstackbottom = lstacktop + lstacksize / WORD_BYTES;
  bstack = bstackbottom = bstacktop + bstacksize / WORD_BYTES;
  cstack = cstackbottom = cstacktop + cstacksize / WORD_BYTES;
  estack = estackbottom = estacktop + estacksize / sizeof(*estack);
  allheaptop = heaptop = heap = allocate(2 * (size_t)heapsize);
  heapbottom = heaptop + heapsize / WORD_BYTES;
  allheapbottom = heapbottom + heapsize / WORD_BYTES;
  init_stackWM(lstackbottom);
}

void utilisp_stack_overflow(void)
{
  static const char message[] = "UtiLisp/C: Lisp stack overflow\n";
  write(STDERR_FILENO, message, sizeof(message) - 1);
  for (struct lispenv *env = estack; env < estackbottom; env++)
    if (env->envtag == TOPENV)
      longjmp(*env->envbuf, 1);
  exit(1);
}

WORD *utilisp_stack_slot(WORD *fp, size_t count)
{
  /* アンワインド時の処理とエラー出力に余裕を残す。
   * Leave room for unwind handlers and error reporting. */
  if (fp < lstacktop || (size_t)(fp - lstacktop) < count + 16)
    utilisp_stack_overflow();
  return fp - count;
}

#ifndef __EMSCRIPTEN__
static int size_option(const char *argument)
{
  char *end;
  errno = 0;
  long size = strtol(argument, &end, 10);
  if (errno || end == argument || *end || size < 16 || size > MAXFIX / 1024) {
    fprintf(stderr, "UtiLisp/C: invalid size in KiB: %s\n", argument);
    exit(2);
  }
  return (int)size * 1024;
}

int main(int ac, char **av)
{
  argc = ac;
  argv = av;
  for (int i = 1; i < ac; i++) {
    const char *option = av[i];
    if (strcmp(option, "-N") == 0) {
      no_lispsys_l = 1;
      continue;
    }
    int *size = NULL;
    if (strcmp(option, "-h") == 0) size = &heapsize;
    if (strcmp(option, "-ls") == 0) size = &lstacksize;
    if (strcmp(option, "-bs") == 0) size = &bstacksize;
    if (strcmp(option, "-cs") == 0) size = &cstacksize;
    if (strcmp(option, "-es") == 0) size = &estacksize;
    if (size && i + 1 < ac) {
      *size = size_option(av[++i]);
      continue;
    }
    if (strcmp(option, "-gctype") == 0 && i + 1 < ac && strcmp(av[i + 1], "0") == 0) {
      i++;
      continue;
    }
    if (size || strcmp(option, "-d") == 0 || strcmp(option, "-gctype") == 0) {
      fprintf(stderr, "UtiLisp/C: unsupported option or missing argument: %s\n", option);
      return 2;
    }
  }
  utilisp_init_memory();
  setup();
  return 0;
}
#endif

WORD dumpfile_f(int na, WORD *fp)
{
  if (na != 1) parerr();
  return nil;
}
