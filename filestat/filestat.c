/* my_stat.c */
#define _DEFAULT_SOURCE
#include <sys/stat.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <dirent.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <assert.h>


//Fehlercode
static short const ERR = -1;

//Fehlermeldungen
static char const * const ERR_OPEN = "error in open";
static char const * const ERR_CLOSE = "error in close";
static char const * const ERR_STAT = "error in stat/fstat";
static char const * const ERR_CHANGE_DIR = "error in chdir";
static char const * const ERR_SCAN_DIR = "error in scandir";


//Zugriffsrechte erfragen
static void GetRights(mode_t const mode, char* const rights)
{
	assert(rights != 0);
   char const * const rwx = "rwxrwxrwx";
   short const COUNT_RIGHTS = 9;

   //Bitmaske fuer die Zugriffsrechte
   unsigned short const bits[]= {
      S_IRUSR,S_IWUSR,S_IXUSR, //Zugriffsrechte User
      S_IRGRP,S_IWGRP,S_IXGRP, //Zugriffsrechte Gruppe
      S_IROTH,S_IWOTH,S_IXOTH  //Zugriffrechte der Rest
   };

   // Einfache Zugriffsrechte erfragen
   for(unsigned short i=0; i<COUNT_RIGHTS; i++)
   {
      // Wenn Verknuepfung aus st_mode und Konstante fuer Zugriffsrechte
      // nicht 0, dann ist das Bit gesetzt!
      rights[i]=(mode & bits[i]) ? rwx[i] : '-';
   }
}


//Datei wird erzeugt und die Zugriffsrechte ausgegeben
static void CreateFile(char const * const fileName)
{
   assert(fileName != 0);
   int fd = open(fileName, O_CREAT, S_IRWXU | S_IRWXG | S_IRWXO);
   if (fd == ERR)
   {
      perror(ERR_OPEN);
      return;
   }

   //anzeigen der Rechte der erzeugten Datei
   
	// to do #2
   struct stat fileAttr;
   if (fstat(fd, &fileAttr) == ERR)
   {
      perror(ERR_STAT);
      close(fd);
      return;
   }

   char rwx[10] = {0};
   GetRights(fileAttr.st_mode, rwx);
   printf("\nFile: %s: %s\n", fileName, rwx);

   if (close(fd) == ERR)
   {
      perror(ERR_CLOSE);
      return;
   };
}


//gibt den allokierten Speicher fuer namelist frei
//struct dirent*** -> damit namelist nach Aufruf den Wert 0 enthaelt
static void FreeNameList(struct dirent*** namelist, int const entries)
{
	assert(namelist != 0 && *namelist != 0);
	for (int i=0; i<entries; ++i)
	{
      free((*namelist)[i]);
	}
	free(*namelist);
	*namelist = 0;
}


//Hauptprogramm
int main () {
   // wechseln ins entsprechende Verzeichnis, damit bei 
   // stat: dirInfo->d_name dem Pfadnamen entspricht
   const char * const dirPath = "/home/bsy3/Workspace/VSCode";
   if (chdir(dirPath) == ERR)
   {
      perror(ERR_CHANGE_DIR);
      return EXIT_FAILURE;
   }

   //errno setzen
   errno  = 0;

	//Verzeichnis lesen
	struct dirent **namelist = 0;
	int const entries = scandir(dirPath,&namelist,0,alphasort);

	//errno pruefen
   if (errno !=  0)
   {
      perror(ERR_SCAN_DIR);
      return EXIT_FAILURE;
   }

	//Eintraege durchlaufen und Ausgabe der Dateiattribute

	// to do #1
   for(int i=0; i<entries; ++i)
   {
      struct stat attr;
      if (stat(namelist[i]->d_name, &attr) == ERR)
      {
         perror(ERR_STAT);
      }
      else
      {
         //dateiart erfragen
         //S_ISREG() -> Makro aus sys/stat.h zur bestimmung der dateiart
         if (S_ISREG(attr.st_mode))
         {
            printf("Regulaere Datei    :");
         }         
         else if (S_ISDIR(attr.st_mode))
         {
            printf("Verzeichnis:");
         }
         else if (S_ISCHR(attr.st_mode))
         {
            printf("Zeichenorientierte datei        :");
         }
         else if (S_ISBLK(attr.st_mode))
         {
            printf("Blockorientierte Datei          :");
         }
         else
         {
            printf("unbekannte Dateiart    :");
         }
         printf("%-40s [", namelist[i]->d_name);

         //zugriffsrechte erfragen
         char rwx[10] = {0};
         GetRights(attr.st_mode, rwx);
         printf("%s]\n", rwx);
      }

      //FreeNameList(&namelist, entries);
   }

	//allokierten Speicher fuer namelist freigeben
	FreeNameList(&namelist,entries);

	//Arbeiten mit der Dateikreierungsmaske umask
	
	// to do #3
   //Sie legt fest welche rechte beim Anlegen einer Datei/Verzeichnis nicht zu vergeben sind
   // auch wenn sie explizit beim Erzeugen gefordert werden!

   //liefert den aktuellen Modus und setzt den Null-Modus
   mode_t m = umask(0);
   char rwx[10] = {0};
   GetRights(m, rwx);
   printf("\nDateikreierungsmaske: %s\n", rwx);

   mode_t modeNull = unmask(m);
   GetRights(modeNull, rwx);
   printf("Dateikreierungsmaske null mode: %s\n", rwx);

   CreateFile("testumask");

   umask(modeNull);
   CreateFile("hugo");

   //Rechte fuer user sperren
   umask(S_IRWXU);
   CreateFile("maxi");

   remove("testumask");
   remove("hugo");
   remove("maxi");

   return EXIT_SUCCESS;
}
