#include "constdef.h"
#include "defvar.h"

static int initialized;
static char *web_argv[] = {"utilisp", "-n", NULL};

static WORD cell_eof(int na, WORD *fp)
{
  for (struct lispenv *env = estack; env < estackbottom; env++)
    if (env->envtag == TOPENV)
      longjmp(*env->envbuf, 2);
  abort();
}

static int run_file(const char *path, int echo)
{
  WORD *fp = lstackbottom;
  WORD *saved_bindings = bstack;
  WORD *saved_calls = cstack;
  struct lispenv *saved_env = estack;
  jmp_buf env;

  l(0) = nil;
  int reason = setjmp(env);
  if (reason == 0) {
    pushe();
    estack->envtag = TOPENV;
    estack->envobj = nil;
    estack->envbuf = &env;
    estack->bstack = saved_bindings;
    estack->cstack = saved_calls;

    l(1) = alstring((char *)path, fp - 1);
    l(0) = stream_f(1, fp - 2);
    l(1) = l(0);
    inopen_f(1, fp - 2);
    l(1) = alcode(0, fp - 1);
    codetop(l(1)) = cell_eof;
    for (;;) {
      lstack = fp - 3;
      bind(err_end_of_file, l(1));
      l(2) = l(0);
      l(2) = read_f(1, fp - 3);
      WORD previous = popb();
      value(popb()) = previous;
      l(2) = eval(l(2), fp - 3);
      if (echo) {
        value(question) = l(2);
        prin1_f(1, fp - 3);
        terpri_f(0, fp - 3);
      }
    }
  }

  lstack = fp - 1;
  eval_unwind(saved_env, fp - 1);
  estack = saved_env;
  while (bstack < saved_bindings) {
    WORD previous = popb();
    value(popb()) = previous;
  }
  cstack = saved_calls;
  if (l(0) != nil && mode(l(0)) != NOTOPEN)
    close_f(1, fp - 1);
  FLUSH(sostream);
  lstack = fp;
  return reason == 2 ? 0 : 1;
}

int utilisp_web_init(void)
{
  if (initialized)
    return 0;
  argc = 2;
  argv = web_argv;
  utilisp_init_memory();
  init_runtime();
  int result = run_file(UTILISP_LIB_PATH LISPSYS, 0);
  initialized = result == 0;
  return result;
}

int utilisp_web_eval(void)
{
  if (!initialized)
    return 1;
  return run_file("/tmp/notebook-cell.l", 1);
}
