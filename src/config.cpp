//
// config.cpp - réglages du sélecteur : /emuboot/config.cfg
//
//   ok=0000420        codes des boutons de chaque action (hexadécimal)
//   back=0000200
//   info=0000080
//   last=NextSFBox    dernier OS lancé : choisi d'office à l'écran suivant
//
#include "config.h"
#include "pad.h"
#include <fatfs/ff.h>
#include <circle/string.h>
#include <circle/util.h>

char g_LastOS[64];

static const char *const s_Keys[ACTION_COUNT] = { "ok", "back", "info" };

void ConfigLoad (void)
{
	FIL File;

	PadMapReset ();
	if (f_open (&File, CONFIG_FILE, FA_READ | FA_OPEN_EXISTING) != FR_OK)
	{
		return;
	}

	char Line[128];
	while (f_gets (Line, sizeof Line, &File) != 0)
	{
		char *pEq = strchr (Line, '=');
		if (pEq == 0)
		{
			continue;
		}

		*pEq++ = 0;
		size_t n = strlen (pEq);
		while (n > 0 && (pEq[n - 1] == '\r' || pEq[n - 1] == '\n' || pEq[n - 1] == ' '))
		{
			pEq[--n] = 0;
		}

		for (int i = 0; i < ACTION_COUNT; i++)
		{
			if (strcmp (Line, s_Keys[i]) == 0)
			{
				PadMapLoad (i, (u32) strtoul (pEq, 0, 16));
			}
		}

		if (strcmp (Line, "last") == 0)
		{
			strncpy (g_LastOS, pEq, sizeof g_LastOS - 1);
		}
	}

	f_close (&File);
}

void ConfigSave (void)
{
	f_mkdir (CONFIG_DIR);

	FIL File;
	if (f_open (&File, CONFIG_FILE, FA_WRITE | FA_CREATE_ALWAYS) != FR_OK)
	{
		return;
	}

	CString Text, Line;
	for (int i = 0; i < ACTION_COUNT; i++)
	{
		Line.Format ("%s=%08x\n", s_Keys[i], PadMapGet (i));
		Text.Append (Line);
	}
	Line.Format ("last=%s\n", g_LastOS);
	Text.Append (Line);

	UINT nWritten;
	f_write (&File, (const char *) Text, Text.GetLength (), &nWritten);
	f_close (&File);
}
