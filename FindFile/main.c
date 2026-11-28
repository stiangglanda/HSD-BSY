#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include "FindFile.h"

// valgrind --leak-check=full ./FindFileTest
// Output goes to stdout, error messages to stderr.
// Every test prints what it expects, so the result can be checked by eye.

static char root[64];   //temporary test tree

//creates an empty file <root>/<rel>
static void MakeFile(char const* rel)
{
   char path[256];
   snprintf(path, sizeof(path), "%s/%s", root, rel);
   FILE* f = fopen(path, "w");
   if(f != 0) { fclose(f); }
}

//creates the directory <root>/<rel>
static void MakeDir(char const* rel)
{
   char path[256];
   snprintf(path, sizeof(path), "%s/%s", root, rel);
   mkdir(path, 0755);
}

//builds the full path <root>/<rel> into buf
static char* Path(char* buf, size_t size, char const* rel)
{
   snprintf(buf, size, "%s/%s", root, rel);
   return buf;
}

static void Test(char const* title, char const* expected)
{
   printf("\n=== %s\n    expected: %s\n", title, expected);
   fflush(stdout);
}

//Test tree:
//  a/main.c  a/sub/main.c  a/sub/deep/main.c  a/other.c
//  b/main.c  b/target.c/ (a DIRECTORY named like a file)  b/target.c/inner.txt
//  c/        (empty)
//  locked/   (no read permission) locked/main.c
static void BuildTree(void)
{
   strcpy(root, "/tmp/findfileXXXXXX");
   if(mkdtemp(root) == 0) { perror("mkdtemp"); exit(EXIT_FAILURE); }

   MakeDir("a"); MakeDir("a/sub"); MakeDir("a/sub/deep");
   MakeFile("a/main.c"); MakeFile("a/sub/main.c");
   MakeFile("a/sub/deep/main.c"); MakeFile("a/other.c");
   MakeDir("b"); MakeFile("b/main.c");
   MakeDir("b/target.c"); MakeFile("b/target.c/inner.txt");
   MakeDir("c");
   MakeDir("locked"); MakeFile("locked/main.c");
   chmod("locked", 0000);   //has no effect when run as root
}

static void DeleteTree(void)
{
   char cmd[128];
   char path[256];
   chmod(Path(path, sizeof(path), "locked"), 0755);
   snprintf(cmd, sizeof(cmd), "rm -rf %s", root);
   if(system(cmd) != 0) { fputs("cleanup failed\n", stderr); }
}

int main(void)
{
   char a[256], b[256], c[256], locked[256], none[256];
   BuildTree();
   Path(a, sizeof(a), "a");
   Path(b, sizeof(b), "b");
   Path(c, sizeof(c), "c");
   Path(locked, sizeof(locked), "locked");
   Path(none, sizeof(none), "does/not/exist");

   //---- default path ----
   Test("1. default: one directory, file found in all levels",
        "a/main.c, a/sub/main.c, a/sub/deep/main.c");
   AddDirectory(a);
   FindFile("main.c");

   Test("2. default: second directory, each searched in order",
        "3 hits in a, then 1 hit in b");
   AddDirectory(b);
   FindFile("main.c");

   Test("3. file not found: only the header line per directory",
        "two header lines, no hits");
   FindFile("nothing.c");

   //---- search edge cases ----
   Test("4. directory with the same name as the file is not a hit",
        "no hit for b/target.c");
   FindFile("target.c");

   Test("5. file name with a path part never matches",
        "no hits");
   FindFile("sub/main.c");

   Test("6. empty file name",
        "no hits");
   FindFile("");

   Test("7. FindFile(NULL)",
        "stderr: NULL as parameter, nothing on stdout");
   FindFile(0);

   //---- add edge cases ----
   Test("8. same directory added twice: searched twice",
        "a is searched twice (6 hits in a, 1 in b)");
   AddDirectory(a);
   FindFile("main.c");

   Test("9. AddDirectory(NULL)",
        "stderr: NULL as parameter, list unchanged");
   AddDirectory(0);

   Test("10. empty directory",
        "header line only");
   RemoveAll();
   AddDirectory(c);
   FindFile("main.c");

   Test("11. directory that does not exist",
        "header line + stderr: error in ftw: No such file or directory");
   RemoveAll();
   AddDirectory(none);
   FindFile("main.c");

   Test("12. directory without read permission",
        "stderr: no access (not as root; as root the file is found)");
   RemoveAll();
   AddDirectory(locked);
   FindFile("main.c");

   //---- remove edge cases ----
   Test("13. RemoveDirectory of the middle entry (list shifts up)",
        "a and c remain: 3 hits in a, nothing in c");
   RemoveAll();
   AddDirectory(a); AddDirectory(b); AddDirectory(c);
   RemoveDirectory(b);
   FindFile("main.c");

   Test("14. RemoveDirectory removes every duplicate",
        "only c remains: one header line");
   AddDirectory(a); AddDirectory(a);
   RemoveDirectory(a);
   FindFile("main.c");

   Test("15. RemoveDirectory of a directory not in the list",
        "stderr: directory not in list");
   RemoveDirectory(b);

   Test("16. RemoveDirectory(NULL)",
        "stderr: NULL as parameter");
   RemoveDirectory(0);

   Test("17. RemoveDirectory on an empty list",
        "stderr: directory not in list");
   RemoveAll();
   RemoveDirectory(a);

   Test("18. FindFile on an empty list",
        "no output at all");
   FindFile("main.c");

   Test("19. RemoveAll on an empty list (twice)",
        "no output, no crash");
   RemoveAll();
   RemoveAll();

   //---- capacity ----
   Test("20. list full: 10 entries ok, the 11th and 12th are rejected",
        "2 x stderr: directory list full; 10 header lines");
   for(int i = 0; i < 12; ++i)
   {
      AddDirectory(c);
   }
   FindFile("main.c");

   Test("21. after a removal there is room again",
        "no error; 10 header lines again");
   RemoveDirectory(c);   //removes all 10 duplicates
   for(int i = 0; i < 10; ++i)
   {
      AddDirectory(c);
   }
   FindFile("main.c");

   //---- the 'a' string is copied, so changing it must not matter ----
   Test("22. caller changes its string after AddDirectory",
        "search still runs in a: 3 hits");
   RemoveAll();
   char tmp[256];
   strcpy(tmp, a);
   AddDirectory(tmp);
   strcpy(tmp, "garbage");
   FindFile("main.c");

   RemoveAll();
   DeleteTree();
   return EXIT_SUCCESS;
}