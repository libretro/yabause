/* CD image reader regression test: loads synthetic CHDs made by
 * gen_disc.py and checks every sector and the TOC against the expected
 * disc layout, and that every lent sector matches the one read. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cdbase.h"

extern CDInterface ISOCD;

void YabSetError(int type, const void *extra) { (void)type; (void)extra; }
void *MainLog = NULL;
void DebugPrintf(void *d, const char *file, unsigned line, const char *fmt, ...)
{ (void)d; (void)file; (void)line; (void)fmt; }
void Cs2FADToMSF(u32 val, u8 *m, u8 *s, u8 *f)
{ *m = val / 4500; *s = (val / 75) % 60; *f = val % 75; }

static u8 buf[4096];

/* A lent sector must match the one ReadSectorFAD gives. */
static int check_lend(u32 fad, int *lent)
{
   const u8 *b = ISOCD.BorrowSectorFAD(fad);
   if (b == NULL)
      return 1;
   (*lent)++;
   return memcmp(b, buf, 2352) == 0;
}

static u32 rd32(const u8 *p)
{
   return p[0] | (p[1] << 8) | (p[2] << 16) | ((u32)p[3] << 24);
}

static int check(const char *image, const char *truth)
{
   static u32 toc[0xCC];
   char line[256];
   int bad = 0, toc_bad = 0, n = 0, lent = 0;
   u32 f, leadout = 0;
   FILE *t;

   if (ISOCD.Init(image) != 0)
   {
      printf("FAIL %s: does not load\n", image);
      return 1;
   }
   ISOCD.ReadTOC(toc);
   if (!(t = fopen(truth, "r")))
      return 1;
   while (fgets(line, sizeof(line), t))
   {
      unsigned a, b;
      char kind[16], type[32];
      if (sscanf(line, "LEADOUT %u", &a) == 1)
      {
         leadout = a;
         if ((toc[101] & 0xFFFFFF) != a)
            toc_bad++;
      }
      else if (sscanf(line, "TOC %u %u", &a, &b) == 2)
      {
         if ((toc[a - 1] & 0xFFFFFF) != b)
            toc_bad++;
      }
      else if (sscanf(line, "S %u %15s %31s", &a, kind, type) == 3)
      {
         int ok;
         memset(buf, 0xAA, sizeof(buf));
         n++;
         if (!ISOCD.ReadSectorFAD(a, buf))
            ok = 0;
         else if (!strcmp(kind, "zero"))
            ok = buf[0] == 0 && buf[100] == 0 && buf[2000] == 0;
         else if (!strcmp(type, "AUDIO"))
            ok = rd32(buf + 400) == a;
         else
            ok = rd32(buf + 416) == a
               && buf[0] == 0 && buf[1] == 0xFF && buf[10] == 0xFF && buf[11] == 0
               && buf[15] == (strncmp(type, "MODE1", 5) ? 2 : 1);
         if (ok)
            ok = check_lend(a, &lent);
         if (!ok)
            bad++;
      }
   }
   fclose(t);
   /* Reads around and past the disc must fail cleanly. */
   for (f = leadout; f < leadout + 2000; f++)
      ISOCD.ReadSectorFAD(f, buf);
   ISOCD.ReadSectorFAD(0, buf);
   ISOCD.ReadSectorFAD(0xFFFFFFF0u, buf);
   ISOCD.DeInit();
   printf("%s %s: %d TOC mismatches, %d/%d bad sectors, %d lent\n",
         (bad || toc_bad || !lent) ? "FAIL" : "ok  ", image, toc_bad, bad, n, lent);
   return bad || toc_bad || !lent;
}

/* Images whose layout the test does not model: lent sectors must still
 * match the ones read. */
static int check_lend_only(const char *image)
{
   static u32 toc[0xCC];
   int bad = 0, lent = 0;
   u32 f, leadout;

   if (ISOCD.Init(image) != 0)
   {
      printf("FAIL %s: does not load\n", image);
      return 1;
   }
   ISOCD.ReadTOC(toc);
   leadout = toc[101] & 0xFFFFFF;
   for (f = 150; f < leadout + 16; f++)
   {
      memset(buf, 0xAA, sizeof(buf));
      if (ISOCD.ReadSectorFAD(f, buf) && !check_lend(f, &lent))
         bad++;
   }
   ISOCD.DeInit();
   printf("%s %s: %d mismatching lent sectors, %d lent\n",
         (bad || !lent) ? "FAIL" : "ok  ", image, bad, lent);
   return bad || !lent;
}

int main(int argc, char **argv)
{
   int i, ret = 0;
   for (i = 1; i < argc; i++)
   {
      if (!strcmp(argv[i], "--lend") && i + 1 < argc)
         ret |= check_lend_only(argv[++i]);
      else if (i + 1 < argc)
      {
         ret |= check(argv[i], argv[i + 1]);
         i++;
      }
   }
   return ret;
}
