#include <dlfcn.h>
#include "constdef.h"
#include "defvar.h"

static int c_identifier_byte(unsigned char c)
{
  return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') ||
         (c >= 'a' && c <= 'z');
}

WORD load_compiled_file(const char *filename, WORD *fp)
{
  const char *leaf = strrchr(filename, '/');
  leaf = leaf ? leaf + 1 : filename;
  const char *dot = strrchr(leaf, '.');
  size_t length = dot ? (size_t)(dot - leaf) : strlen(leaf);
  char entry[] = "init_code_";
  char *label = alloca(sizeof(entry) + length);
  strcpy(label, entry);
  for (size_t i = 0; i < length; ++i)
    label[sizeof(entry) - 1 + i] = c_identifier_byte(leaf[i]) ? leaf[i] : '_';
  label[sizeof(entry) - 1 + length] = '\0';

  char *path = alloca(strlen(filename) + 3);
  snprintf(path, strlen(filename) + 3, "%s%s", strchr(filename, '/') ? "" : "./", filename);
  void *module = dlopen(path, RTLD_NOW | RTLD_LOCAL);
  if (!module) {
    l(0) = alstring((char *)dlerror(), fp);
    ioerr(l(0), fp - 1);
  }

  WORD (*initialize)(WORD *) = (WORD (*)(WORD *))dlsym(module, label);
  if (!initialize) {
    dlclose(module);
    l(0) = alstring("Compiled module has no matching init_code entry", fp);
    ioerr(l(0), fp - 1);
  }
  /* 定義が機械語を参照するため、モジュールは開いたままにする。
   * Function definitions keep references to the module's code. */
  return initialize(fp);
}
