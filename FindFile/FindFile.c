#define _XOPEN_SOURCE 500   //needed for ftw()
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <assert.h>
#include <ftw.h>
#include "FindFile.h"

// valgrind --leak-check=full ./FindFileTest

//constants
static int const MAX_DIRS = 10;       //maximum number of stored directories
static int const MAX_OPEN_FD = 10;    //directories ftw may keep open at once
static int const EQUAL = 0;
static int const CONTINUE = 0;        //callback result: keep walking the tree

//error texts
static char const* const cErrNull    = "error: NULL as parameter\n";
static char const* const cErrFull    = "error: directory list full (max 10): %s\n";
static char const* const cErrAlloc   = "error: out of memory";
static char const* const cErrNoDir   = "error: directory not in list: %s\n";
static char const* const cErrFtw     = "error in ftw";
static char const* const cErrAccess  = "error: no access to directory: %s\n";

//directory list (state of the module)
static char* dirList[10];
static int dirCount = 0;

//ftw cannot pass own parameters to its callback,
//so the searched file name is kept in a file-scope variable
static char const* searchName = 0;


//callback for ftw: called once for every entry in the tree
//a result != 0 would stop ftw, so we always return CONTINUE
static int CheckEntry(char const* path, struct stat const* sb, int typeFlag)
{
   assert(path != 0);
   (void)sb;

   if(typeFlag == FTW_DNR)
   {
      //directory cannot be read: report it, but keep searching
      fprintf(stderr, cErrAccess, path);
      return CONTINUE;
   }

   if(typeFlag == FTW_F)
   {
      //compare only the file name (the part after the last '/')
      char const* base = strrchr(path, '/');
      base = (base != 0) ? base + 1 : path;

      if(strcmp(base, searchName) == EQUAL)
      {
         puts(path);
      }
   }
   return CONTINUE;
}


void FindFile(char const* fileName)
{
   if(fileName == 0)
   {
      fputs(cErrNull, stderr);
      return;
   }

   searchName = fileName;

   for(int i = 0; i < dirCount; ++i)
   {
      printf("Suche %s in %s:\n", fileName, dirList[i]);

      errno = 0;
      if(ftw(dirList[i], CheckEntry, MAX_OPEN_FD) == -1)
      {
         perror(cErrFtw);
      }
   }
}


void AddDirectory(char const* dir)
{
   if(dir == 0)
   {
      fputs(cErrNull, stderr);
      return;
   }
   if(dirCount >= MAX_DIRS)
   {
      fprintf(stderr, cErrFull, dir);
      return;
   }

   //store a copy, so the caller may change or free its own string
   char* copy = strdup(dir);
   if(copy == 0)
   {
      perror(cErrAlloc);
      return;
   }
   dirList[dirCount++] = copy;
}


void RemoveDirectory(char const* dir)
{
   if(dir == 0)
   {
      fputs(cErrNull, stderr);
      return;
   }

   int found = 0;
   int i = 0;
   while(i < dirCount)
   {
      if(strcmp(dirList[i], dir) == EQUAL)
      {
         //delete the entry and move the following ones up
         free(dirList[i]);
         for(int j = i; j < dirCount - 1; ++j)
         {
            dirList[j] = dirList[j + 1];
         }
         --dirCount;
         found = 1;
         //i stays the same: the entry that moved up must be checked too
      }
      else
      {
         ++i;
      }
   }

   if(!found)
   {
      fprintf(stderr, cErrNoDir, dir);
   }
}


void RemoveAll()
{
   for(int i = 0; i < dirCount; ++i)
   {
      free(dirList[i]);
      dirList[i] = 0;
   }
   dirCount = 0;
}