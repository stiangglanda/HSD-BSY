#include <stdio.h>
#include <stdlib.h>
#include "FindFile.h"

//Test tree, created in the current directory:
//  testdir/a/main.c
//  testdir/a/sub/main.c
//  testdir/b/main.c
//  testdir/b/target.c/   (a directory, not a file)
//  testdir/empty/
//  testdir/locked/main.c (no read permission)
static void CreateTree(void)
{
   system("mkdir -p testdir/a/sub testdir/b/target.c testdir/empty testdir/locked");
   system("touch testdir/a/main.c testdir/a/sub/main.c testdir/b/main.c testdir/locked/main.c");
   system("chmod 000 testdir/locked");   //no effect when run as root
}

static void DeleteTree(void)
{
   system("chmod 755 testdir/locked");
   system("rm -rf testdir");
}

//normal use: one and two directories, file found and not found
static void TestFind(void)
{
   printf("--- one directory, 2 hits expected\n");
   AddDirectory("testdir/a");
   FindFile("main.c");

   printf("\n--- two directories, 2 hits in a and 1 hit in b\n");
   AddDirectory("testdir/b");
   FindFile("main.c");

   printf("\n--- file does not exist, only the header lines\n");
   FindFile("nothing.c");

   printf("\n--- a directory with the file name is no hit\n");
   FindFile("target.c");

   printf("\n--- file name with a path part never matches\n");
   FindFile("sub/main.c");

   printf("\n--- empty file name, no hits\n");
   FindFile("");

   printf("\n--- NULL as file name, error expected\n");
   FindFile(NULL);

   RemoveAll();
}

//problems with the directories themselves
static void TestBadDirectories(void)
{
   printf("\n--- empty directory, only the header line\n");
   AddDirectory("testdir/empty");
   FindFile("main.c");
   RemoveAll();

   printf("\n--- directory does not exist, error expected\n");
   AddDirectory("testdir/missing");
   FindFile("main.c");
   RemoveAll();

   printf("\n--- no read permission, error expected (not as root)\n");
   AddDirectory("testdir/locked");
   FindFile("main.c");
   RemoveAll();
}

//adding: duplicates, NULL and changing the string afterwards
static void TestAdd(void)
{
   printf("\n--- same directory twice, it is searched twice\n");
   AddDirectory("testdir/a");
   AddDirectory("testdir/a");
   FindFile("main.c");

   printf("\n--- AddDirectory(NULL), error expected\n");
   AddDirectory(NULL);
   RemoveAll();

   printf("\n--- string is changed after adding, search still works in a\n");
   char name[] = "testdir/a";
   AddDirectory(name);
   name[0] = 'X';
   FindFile("main.c");

   RemoveAll();
}

//removing: first, middle, duplicates, unknown, NULL, empty list
static void TestRemove(void)
{
   AddDirectory("testdir/a");
   AddDirectory("testdir/b");
   AddDirectory("testdir/empty");

   printf("\n--- remove the middle one, a and empty remain\n");
   RemoveDirectory("testdir/b");
   FindFile("main.c");

   printf("\n--- remove the first one, only empty remains\n");
   RemoveDirectory("testdir/a");
   FindFile("main.c");

   printf("\n--- remove a duplicate, both entries are gone\n");
   AddDirectory("testdir/a");
   AddDirectory("testdir/a");
   RemoveDirectory("testdir/a");
   FindFile("main.c");

   printf("\n--- remove a directory that is not in the list, error expected\n");
   RemoveDirectory("testdir/b");

   printf("\n--- RemoveDirectory(NULL), error expected\n");
   RemoveDirectory(NULL);

   printf("\n--- empty list: nothing is printed, RemoveAll twice is fine\n");
   RemoveAll();
   RemoveAll();
   FindFile("main.c");

   printf("\n--- remove from an empty list, error expected\n");
   RemoveDirectory("testdir/a");
}

//the list holds 10 directories
static void TestLimit(void)
{
   printf("\n--- 12 times add, 2 errors expected and 10 header lines\n");
   for(int i = 0; i < 12; ++i)
   {
      AddDirectory("testdir/empty");
   }
   FindFile("main.c");

   printf("\n--- after removing there is room again, 10 header lines\n");
   RemoveDirectory("testdir/empty");
   for(int i = 0; i < 10; ++i)
   {
      AddDirectory("testdir/empty");
   }
   FindFile("main.c");

   RemoveAll();
}

int main(void)
{
   CreateTree();

   TestFind();
   TestBadDirectories();
   TestAdd();
   TestRemove();
   TestLimit();

   DeleteTree();
   return EXIT_SUCCESS;
}