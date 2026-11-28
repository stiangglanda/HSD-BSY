#ifndef FINDFILE_H
#define FINDFILE_H

//searches a file in all directories 
void FindFile (const char* fileName);

//adds a directory to directory list 
void AddDirectory (char const* dir);

//removes a directory
void RemoveDirectory(char const* dir);

//removes all directories
void RemoveAll();

#endif // FINDFILE_H