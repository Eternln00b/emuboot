//
// oslist.h - OS installés : un dossier par OS dans /os, décrit par os.cfg
//
#ifndef _oslist_h
#define _oslist_h

#define OS_MAX		32
#define OS_DIR		"SD:/os"

struct TOS
{
	char Folder[64];	// nom du dossier dans /os
	char Name[48];
	char System[48];	// console émulée
	char Emulator[48];
	char Version[24];
	char Build[24];
	char Kernel[96];	// chemin complet du noyau pour ce modèle de Pi, "" si absent
};

int OSListScan (TOS *pList, int nMax);	// trié par nom ; renvoie le nombre

#endif
