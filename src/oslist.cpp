//
// oslist.cpp - OS installés : un dossier par OS dans /os, décrit par os.cfg
//
//   /os/NextSFBox/os.cfg           description (facultative)
//   /os/NextSFBox/kernel8-32.img   noyau pour ce modèle de Pi
//
// os.cfg (une valeur par ligne, tout est facultatif) :
//   name=Next SF-Box
//   system=Super Nintendo
//   emulator=Snes9x 1.63
//   version=1.0
//   build=2026-12-01
//   kernel=kernel8-32.img      noyau à utiliser (sinon : nom habituel du modèle)
//
#include "oslist.h"
#include <fatfs/ff.h>
#include <circle/util.h>

// noyau habituel du modèle, puis un noyau plus ancien qui y marche aussi
#if RASPPI == 1
static const char *const s_Kernels[] = { "kernel.img", 0 };
#elif RASPPI == 2
static const char *const s_Kernels[] = { "kernel7.img", 0 };
#else
static const char *const s_Kernels[] = { "kernel8-32.img", "kernel7.img", 0 };
#endif

static void Copy (char *pDest, const char *pSrc, size_t nSize)
{
	strncpy (pDest, pSrc, nSize - 1);
	pDest[nSize - 1] = 0;
}

static boolean Exists (const char *pPath)
{
	FILINFO Info;

	return f_stat (pPath, &Info) == FR_OK && !(Info.fattrib & AM_DIR);
}

static void Trim (char *p)
{
	size_t n = strlen (p);

	while (n > 0 && (p[n - 1] == ' ' || p[n - 1] == '\t' || p[n - 1] == '\r' || p[n - 1] == '\n'))
	{
		p[--n] = 0;
	}
	while (*p == ' ' || *p == '\t')
	{
		memmove (p, p + 1, strlen (p));
	}
}

static void ReadConfig (TOS *pOS, char *pKernel, size_t nKernelSize)
{
	char Path[160];
	strcpy (Path, OS_DIR "/");
	strcat (Path, pOS->Folder);
	strcat (Path, "/os.cfg");

	FIL File;
	if (f_open (&File, Path, FA_READ | FA_OPEN_EXISTING) != FR_OK)
	{
		return;
	}

	char Line[160];
	while (f_gets (Line, sizeof Line, &File) != 0)
	{
		char *pEq = strchr (Line, '=');
		if (pEq == 0 || Line[0] == '#')
		{
			continue;
		}

		*pEq++ = 0;
		Trim (Line);
		Trim (pEq);

		if      (strcasecmp (Line, "name") == 0)	Copy (pOS->Name, pEq, sizeof pOS->Name);
		else if (strcasecmp (Line, "system") == 0)	Copy (pOS->System, pEq, sizeof pOS->System);
		else if (strcasecmp (Line, "emulator") == 0)	Copy (pOS->Emulator, pEq, sizeof pOS->Emulator);
		else if (strcasecmp (Line, "version") == 0)	Copy (pOS->Version, pEq, sizeof pOS->Version);
		else if (strcasecmp (Line, "build") == 0)	Copy (pOS->Build, pEq, sizeof pOS->Build);
		else if (strcasecmp (Line, "kernel") == 0)	Copy (pKernel, pEq, nKernelSize);
	}

	f_close (&File);
}

int OSListScan (TOS *pList, int nMax)
{
	DIR Dir;
	FILINFO Info;
	int n = 0;

	if (f_opendir (&Dir, OS_DIR) != FR_OK)
	{
		return 0;
	}

	while (n < nMax && f_readdir (&Dir, &Info) == FR_OK && Info.fname[0] != 0)
	{
		if (!(Info.fattrib & AM_DIR) || Info.fname[0] == '.')
		{
			continue;
		}

		TOS *pOS = &pList[n];
		memset (pOS, 0, sizeof *pOS);
		Copy (pOS->Folder, Info.fname, sizeof pOS->Folder);
		Copy (pOS->Name, Info.fname, sizeof pOS->Name);

		char Kernel[64] = "";
		ReadConfig (pOS, Kernel, sizeof Kernel);

		// noyau : celui de os.cfg, sinon le nom habituel du modèle
		const char *Try[4];
		int nTry = 0;
		if (Kernel[0] != 0)
		{
			Try[nTry++] = Kernel;
		}
		for (int k = 0; s_Kernels[k] != 0 && nTry < 4; k++)
		{
			Try[nTry++] = s_Kernels[k];
		}

		for (int k = 0; k < nTry && pOS->Kernel[0] == 0; k++)
		{
			char Path[160];
			strcpy (Path, OS_DIR "/");
			strcat (Path, pOS->Folder);
			strcat (Path, "/");
			strcat (Path, Try[k]);
			if (Exists (Path))
			{
				Copy (pOS->Kernel, Path, sizeof pOS->Kernel);
			}
		}

		n++;
	}

	f_closedir (&Dir);

	// tri par nom (peu d'éléments : tri par insertion)
	for (int i = 1; i < n; i++)
	{
		TOS Tmp = pList[i];
		int j = i - 1;
		while (j >= 0 && strcasecmp (pList[j].Name, Tmp.Name) > 0)
		{
			pList[j + 1] = pList[j];
			j--;
		}
		pList[j + 1] = Tmp;
	}

	return n;
}
