#include <stdio.h>
#include <time.h>
#include <errno.h>
#include "constdef.h"
#include "defvar.h"

WORD call_f(int na, WORD *fp)
{
  WORD string;
  if (na != 1) parerr();
  checkstr(string,ag(0));
#ifdef __EMSCRIPTEN__
  errno = ENOSYS;
  return itofix(-1);
#else
  return itofix(system((const char *)stringcodes(string)));
#endif
}

/* tanaka 1991/2/26 */
WORD syscall_f(int na, WORD *fp)
{
  if (na < 1 || na > 9) parerr();
#if defined(__linux__) && !defined(__EMSCRIPTEN__)
  WORD a;
  long number = fixtoi(slow_checkfix(a,ag(na-1)));
  intptr_t args[8] = {0};
  for (int i = 0; i < na-1; i++) {
    a = ag(na-2-i);
    if (tag(a) == FIXNUM)
      args[i] = fixtoi(a);
    else if (tag(a) == OTHERS && otag(a) == STRING)
      args[i] = (intptr_t)stringcodes(a);
    else
      nofixerr(a);
  }
  return itofix(syscall(number,args[0],args[1],args[2],args[3],
                        args[4],args[5],args[6],args[7]));
#else
  errno = ENOSYS;
  return itofix(-1);
#endif
}

#ifndef __EMSCRIPTEN__
WORD compiler_temp_directory_f(int na, WORD *fp)
{
  if (na != 0) parerr();
  const char *parent = getenv("TMPDIR");
  if (!parent || !*parent) parent = "/tmp";
  size_t length = strlen(parent) + sizeof("/utilisp.XXXXXXXX");
  char *path = alloca(length);
  snprintf(path, length, "%s/utilisp.XXXXXXXX", parent);
  if (!mkdtemp(path)) {
    ioerr(alstring(strerror(errno),fp),fp);
  }
  return alstring(path,fp);
}
#endif

WORD errno_f(int na, WORD *fp)
{
#ifdef AP1000
  if (na!=0)parerr();
  return (itofix(sys_errno()));
#else
#if 0
  extern int errno;
#endif

  if (na!=0)parerr();
  return (itofix(errno));
#endif
}

WORD cd_f(int na, WORD *fp)
{
  WORD a;
  char *string;

  if(na==1)
    string=(char *)stringcodes(checkstr(a,pop()));
  else if(na==0)
    string=getenv("HOME");
  else parerr();
  return itofix(string ? chdir(string) : -1);
}

WORD putenv_f(int na, WORD *fp)
{
  char *varstr,*envstr,*newstr;
  int len,putenv();
  WORD a;

  if(na!=2)parerr();
  envstr=(char *)stringcodes(checkstr(a,ag(0)));
  varstr=(char *)stringcodes(checkstr(a,ag(1)));
  len=strlen(envstr)+strlen(varstr)+4;
  if((newstr=(char *)malloc(len))==NULL){
    fputs("Can't malloc any memory\n",stderr);
    exit(1);
  }
  snprintf(newstr,len,"%s=%s",varstr,envstr);
  if(putenv(newstr)){
    free(newstr);
    return nil;
  }
  return true;
}

WORD getenv_f(int na, WORD *fp)
{
  char *envstr,*envptr,*getenv();
  WORD a;

  if(na!=1)parerr();
  envstr=(char *)stringcodes(checkstr(a,pop()));
  if((envptr=getenv(envstr))==NULL)
    return nil;
  return alstring(envptr,fp);
}

WORD getpid_f(int na, WORD *fp)
{
  if(na!=0)parerr();
  return itofix(getpid());
}

WORD argv_f(int na, WORD *fp)
{
  int i;

  if(na!=0)parerr();
  l(0)=nil;
  for(i=argc-1;i>=0;i--){
    l(0)=alcons(alstring(argv[i],fp),l(0),fp-1);
  }
  return l(0);
}

WORD localtime_f(int na, WORD *fp)
{
  WORD vec;
  time_t timeval;
  struct tm *tmbuf;

  if(na!=1)parerr();
  checkvec(vec,ag(0));
  if(fixtoi(osize(vec))<9)nofixerr(vec);
  time(&timeval);
  tmbuf=localtime(&timeval);
  if (!tmbuf) return nil;
  int fields[] = {tmbuf->tm_sec, tmbuf->tm_min, tmbuf->tm_hour,
                  tmbuf->tm_mday, tmbuf->tm_mon, tmbuf->tm_year,
                  tmbuf->tm_wday, tmbuf->tm_yday, tmbuf->tm_isdst};
  for (int i = 0; i < 9; ++i)
    vecelm(vec,i)=itofix(fields[i]);
  return vec;
}
