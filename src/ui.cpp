//
// ui.cpp - écrans du sélecteur (style RePlay : panneau bleu, ligne rouge)
//
// Tout se fait à la croix si besoin : Haut/Bas choisissent, Droite valide,
// Gauche revient. « Button setup » permet de choisir les boutons A, B, X
// quand ceux de la manette ne tombent pas au bon endroit.
//
#include "ui.h"
#include "gfx.h"
#include "pad.h"
#include "config.h"
#include "sysinfo.h"
#include <circle/timer.h>
#include <circle/string.h>
#include <circle/util.h>

// couleurs
#define C_BG1		RGB (44, 36, 86)	// damier
#define C_BG2		RGB (36, 29, 72)
#define C_BORDER	RGB (90, 130, 230)
#define C_PANEL		RGB (30, 40, 150)
#define C_TITLE		RGB (60, 100, 210)
#define C_ROW		RGB (215, 50, 60)	// ligne choisie
#define C_TEXT		RGB (246, 246, 250)
#define C_LABEL		RGB (180, 200, 255)
#define C_DIM		RGB (130, 150, 210)
#define C_ERROR		RGB (255, 120, 120)
#define C_KEY		RGB (110, 116, 136)	// boutons de l'aide
#define C_KEY_HI	RGB (190, 196, 214)
#define C_KEY_LO	RGB (60, 64, 80)

// panneau central
#define PX0		110
#define PX1		530
#define PY0		26
#define PY1		318
#define ROW_X0		(PX0 + 14)
#define ROW_X1		(PX1 - 14)
#define HINT_Y		341

#define LIST_Y		(PY0 + 44)	// première ligne de la liste
#define LIST_STEP	20
#define LIST_ROWS	6		// lignes par page
#define SEP_Y		(LIST_Y + LIST_ROWS * LIST_STEP + 2)
#define DETAIL_Y	(SEP_Y + 20)
#define DETAIL_STEP	19

#define TICK_MS		10

static void Wait (void)
{
	CTimer::SimpleMsDelay (TICK_MS);
	PadPoll ();
}

// ---------------------------------------------------------------------------
// Éléments communs
// ---------------------------------------------------------------------------

static void Panel (const char *pTitle)
{
	GfxChecker (C_BG1, C_BG2, 16);
	GfxRect (PX0 - 3, PY0 - 3, PX1 - PX0 + 7, PY1 - PY0 + 7, C_BORDER);
	GfxRect (PX0, PY0, PX1 - PX0 + 1, PY1 - PY0 + 1, C_PANEL);
	GfxRect (PX0, PY0, PX1 - PX0 + 1, 22, C_TITLE);
	GfxText ((PX0 + PX1) / 2, PY0 + 12, pTitle, C_TEXT, AlignCenter);
}

static void Row (int y, const char *pLeft, const char *pRight, boolean bSelected,
		 u32 nLeft = C_TEXT, u32 nRight = C_TEXT)
{
	if (bSelected)
	{
		GfxRect (PX0 + 2, y - 9, PX1 - PX0 - 3, 18, C_ROW);
		nLeft = nRight = C_TEXT;
	}

	int wr = pRight ? GfxTextWidth (pRight) : 0;
	int room = ROW_X1 - ROW_X0;

	if (pRight)
	{
		if (wr > room / 2 + 40)
		{
			wr = room / 2 + 40;
		}
		GfxText (ROW_X1, y, pRight, nRight, AlignRight, wr);
	}
	GfxText (ROW_X0, y, pLeft, nLeft, AlignLeft, room - wr - 16);
}

// bouton de la manette dessiné (carré en relief) : '+' = croix
static int Key (int x, char chKey)
{
	GfxRect (x, HINT_Y - 7, 14, 14, C_KEY_LO);
	GfxRect (x, HINT_Y - 7, 13, 13, C_KEY_HI);
	GfxRect (x + 1, HINT_Y - 6, 12, 12, C_KEY);

	if (chKey == '+')
	{
		GfxRect (x + 6, HINT_Y - 4, 2, 9, C_TEXT);
		GfxRect (x + 3, HINT_Y - 1, 8, 2, C_TEXT);
	}
	else
	{
		char s[2] = { chKey, 0 };
		GfxText (x + 7, HINT_Y + 1, s, C_TEXT, AlignCenter);
	}

	return 14;
}

struct THint
{
	char chKey;		// 0 : texte seul
	const char *pText;
};

static void Hints (const THint *pHints, int n)
{
	int nTotal = 0;
	for (int i = 0; i < n; i++)
	{
		nTotal += (pHints[i].chKey ? 18 : 0) + GfxTextWidth (pHints[i].pText)
			  + (i + 1 < n ? 14 : 0);
	}

	int x = (GFX_W - nTotal) / 2;
	for (int i = 0; i < n; i++)
	{
		if (pHints[i].chKey)
		{
			x += Key (x, pHints[i].chKey) + 4;
		}
		x += GfxText (x, HINT_Y + 1, pHints[i].pText, C_TEXT) + 14;
	}
}

static void PageNumber (int nPage, int nPages)
{
	CString s;
	s.Format ("%d/%d", nPage + 1, nPages);
	GfxText (PX1 - 10, PY1 - 12, s, C_TEXT, AlignRight);
}

static const char *BaseName (const char *pPath)
{
	const char *p = pPath;
	for (const char *q = pPath; *q; q++)
	{
		if (*q == '/')
		{
			p = q + 1;
		}
	}

	return p;
}

// ---------------------------------------------------------------------------
// Information
// ---------------------------------------------------------------------------

static void InfoScreen (int nOSCount)
{
	TInfoRow Rows[INFO_MAX];
	int n = SysInfoGet (Rows, INFO_MAX, nOSCount, PadCount ());
	static const THint Help[] = { { 'B', "Back" } };
	unsigned nTicks = 0;

	for (;;)
	{
		// température et fréquences : mises à jour toutes les 2 s
		if (++nTicks % 200 == 0)
		{
			n = SysInfoGet (Rows, INFO_MAX, nOSCount, PadCount ());
		}
		if (nTicks % 200 == 1)
		{
			Panel ("Information");
			for (int i = 0; i < n; i++)
			{
				Row (LIST_Y + i * 19, Rows[i].Label, Rows[i].Value, FALSE, C_LABEL);
			}
			Hints (Help, 1);
			GfxPresent ();
		}

		unsigned nNav = PadRead ();
		if (nNav & (NAV_BACK | NAV_LEFT | NAV_OK | NAV_INFO))
		{
			return;
		}

		Wait ();
	}
}

// ---------------------------------------------------------------------------
// Button setup : comme le menu des boutons de Next SF-Box
// ---------------------------------------------------------------------------

#define BIND_TICKS	(5000 / TICK_MS)	// 5 s pour appuyer sur le bouton

static void CodesText (u32 nCodes, CString &rOut)
{
	int n = 0;

	rOut = "";
	for (unsigned bit = 0; bit < 32; bit++)
	{
		if (!(nCodes & (1u << bit)))
		{
			continue;
		}
		if (n == 2)
		{
			rOut.Append (", ...");
			break;
		}
		if (n > 0)
		{
			rOut.Append (", ");
		}
		rOut.Append (PadCodeName (1u << bit));
		n++;
	}

	if (n == 0)
	{
		rOut = "(none)";
	}
}

static void SetupScreen (void)
{
	enum { DEFAULTS = ACTION_COUNT, BACK, COUNT };
	int nSel = 0, nBinding = -1, nTicks = 0;
	boolean bDirty = FALSE, bRedraw = TRUE;
	const char *pMessage = 0;
	unsigned nRawPrev = PadRaw (0) | PadRaw (1);

	static const THint HelpList[] =
	{
		{ '+', "Choose" }, { 0, "Any button: change" }, { '<', "Back" }
	};
	static const THint HelpBind[] = { { 0, "Press the button to use (5 s)" } };

	for (;;)
	{
		if (bRedraw)
		{
			bRedraw = FALSE;
			Panel ("Button setup");

			for (int i = 0; i < ACTION_COUNT; i++)
			{
				CString Value;
				if (i == nBinding)
				{
					Value.Format ("Press a button... %d", (BIND_TICKS - nTicks - 1) * TICK_MS / 1000 + 1);
				}
				else
				{
					CodesText (PadMapGet (i), Value);
				}
				Row (LIST_Y + i * LIST_STEP, PadActionName (i), Value, i == nSel);
			}
			Row (LIST_Y + DEFAULTS * LIST_STEP, "Default layout", 0, nSel == DEFAULTS);
			Row (LIST_Y + BACK * LIST_STEP, "Return", 0, nSel == BACK);

			GfxRect (ROW_X0 - 4, SEP_Y, ROW_X1 - ROW_X0 + 8, 1, C_BORDER);
			int y = DETAIL_Y;
			GfxText (ROW_X0, y, "The D-pad always works.", C_LABEL);
			y += DETAIL_STEP;
			GfxText (ROW_X0, y, "Choose a line, press any button,", C_LABEL);
			y += DETAIL_STEP;
			GfxText (ROW_X0, y, "then the button to use for it.", C_LABEL);
			if (pMessage)
			{
				GfxText ((PX0 + PX1) / 2, y + 2 * DETAIL_STEP, pMessage, C_TEXT, AlignCenter);
			}

			if (nBinding >= 0)
			{
				Hints (HelpBind, 1);
			}
			else
			{
				Hints (HelpList, 3);
			}
			GfxPresent ();
		}

		Wait ();

		u32 nRaw = PadRaw (0) | PadRaw (1);
		u32 nFresh = nRaw & ~nRawPrev;
		nRawPrev = nRaw;

		// en attente : le bouton est lu directement sur la manette
		if (nBinding >= 0)
		{
			if (nFresh)
			{
				PadMapSet (nBinding, nFresh & -nFresh);
				nBinding = -1;
				bDirty = TRUE;
				PadRead ();		// cet appui ne navigue pas
			}
			else if (++nTicks >= BIND_TICKS)
			{
				nBinding = -1;
			}
			if (nTicks % (1000 / TICK_MS) == 0 || nBinding < 0)
			{
				bRedraw = TRUE;
			}
			continue;
		}

		unsigned nNav = PadRead ();
		if (nNav & NAV_UP)   { nSel = (nSel + COUNT - 1) % COUNT; bRedraw = TRUE; pMessage = 0; }
		if (nNav & NAV_DOWN) { nSel = (nSel + 1) % COUNT; bRedraw = TRUE; pMessage = 0; }
		if (nNav & NAV_LEFT)
		{
			break;
		}
		// un déplacement ne compte pas comme bouton (croix envoyée en
		// boutons par certaines manettes génériques)
		if (nNav & (NAV_UP | NAV_DOWN))
		{
			continue;
		}
		if (!nFresh && !(nNav & NAV_RIGHT))
		{
			continue;
		}

		bRedraw = TRUE;
		if (nSel == BACK)
		{
			break;
		}
		if (nSel == DEFAULTS)
		{
			PadMapReset ();
			bDirty = TRUE;
			pMessage = "Default layout restored";
			continue;
		}

		nBinding = nSel;		// l'appui qui ouvre la ligne ne compte pas
		nTicks = 0;
		pMessage = 0;
	}

	if (bDirty)
	{
		ConfigSave ();
	}
	PadRead ();
}

// ---------------------------------------------------------------------------
// Liste des OS
// ---------------------------------------------------------------------------

int UIMain (TOS *pList, int nCount, int nSelected)
{
	// lignes : les OS, puis Information et Button setup
	int nItems = nCount + 2;
	int nInfo = nCount, nSetup = nCount + 1;
	int nSel = nSelected >= 0 && nSelected < nCount ? nSelected : 0;
	boolean bRedraw = TRUE;

	PadRead ();

	for (;;)
	{
		if (bRedraw)
		{
			bRedraw = FALSE;
			Panel ("Operating systems");

			int nPage = nSel / LIST_ROWS, nPages = (nItems + LIST_ROWS - 1) / LIST_ROWS;
			for (int r = 0; r < LIST_ROWS; r++)
			{
				int i = nPage * LIST_ROWS + r;
				int y = LIST_Y + r * LIST_STEP;
				if (i >= nItems)
				{
					break;
				}
				if (i < nCount)
				{
					Row (y, pList[i].Name, pList[i].System, i == nSel);
				}
				else
				{
					Row (y, i == nInfo ? "Information" : "Button setup", 0, i == nSel, C_LABEL);
				}
			}

			GfxRect (ROW_X0 - 4, SEP_Y, ROW_X1 - ROW_X0 + 8, 1, C_BORDER);
			int y = DETAIL_Y;
			if (nCount == 0 && nSel < 2)
			{
				GfxText (ROW_X0, y, "No operating system found.", C_ERROR);
				GfxText (ROW_X0, y + DETAIL_STEP, "Put each one in its own folder", C_LABEL);
				GfxText (ROW_X0, y + 2 * DETAIL_STEP, "in /os on the SD card.", C_LABEL);
			}
			else if (nSel < nCount)
			{
				const TOS *pOS = &pList[nSel];
				Row (y, "Emulator", pOS->Emulator[0] ? pOS->Emulator : "-", FALSE, C_LABEL);
				Row (y + DETAIL_STEP, "Version", pOS->Version[0] ? pOS->Version : "-", FALSE, C_LABEL);
				if (pOS->Kernel[0])
				{
					Row (y + 2 * DETAIL_STEP, "Kernel", BaseName (pOS->Kernel), FALSE, C_LABEL);
				}
				else
				{
					Row (y + 2 * DETAIL_STEP, "Kernel", "Missing for this Pi", FALSE, C_LABEL, C_ERROR);
				}
				Row (y + 3 * DETAIL_STEP, "Build", pOS->Build[0] ? pOS->Build : "-", FALSE, C_LABEL);
			}
			else if (nSel == nInfo)
			{
				GfxText (ROW_X0, y, "Raspberry Pi model, clocks,", C_LABEL);
				GfxText (ROW_X0, y + DETAIL_STEP, "temperature, memory, SD card.", C_LABEL);
			}
			else
			{
				GfxText (ROW_X0, y, "Choose the buttons used to boot,", C_LABEL);
				GfxText (ROW_X0, y + DETAIL_STEP, "go back and show information.", C_LABEL);
			}
			PageNumber (nPage, nPages);

			if (nSel < nCount)
			{
				static const THint Help[] = { { '+', "Choose" }, { 'A', "Boot" }, { 'X', "Information" } };
				Hints (Help, 3);
			}
			else
			{
				static const THint Help[] = { { '+', "Choose" }, { 'A', "Open" } };
				Hints (Help, 2);
			}
			GfxPresent ();
		}

		Wait ();

		unsigned nNav = PadRead ();
		if (nNav & NAV_UP)
		{
			nSel = (nSel + nItems - 1) % nItems;
			bRedraw = TRUE;
		}
		if (nNav & NAV_DOWN)
		{
			nSel = (nSel + 1) % nItems;
			bRedraw = TRUE;
		}
		if (nNav & NAV_INFO)
		{
			InfoScreen (nCount);
			bRedraw = TRUE;
			continue;
		}
		if (!(nNav & (NAV_OK | NAV_RIGHT)))
		{
			continue;
		}

		bRedraw = TRUE;
		if (nSel == nInfo)
		{
			InfoScreen (nCount);
		}
		else if (nSel == nSetup)
		{
			SetupScreen ();
		}
		else if (nSel < nCount)
		{
			if (pList[nSel].Kernel[0])
			{
				return nSel;
			}
			UIError ("Cannot boot", pList[nSel].Name, "No kernel for this Raspberry Pi model.");
		}
	}
}

// ---------------------------------------------------------------------------
// Messages
// ---------------------------------------------------------------------------

void UILoading (const TOS *pOS)
{
	Panel ("Booting");
	GfxText ((PX0 + PX1) / 2, (PY0 + PY1) / 2 - 10, pOS->Name, C_TEXT, AlignCenter);
	GfxText ((PX0 + PX1) / 2, (PY0 + PY1) / 2 + 12, "Loading...", C_LABEL, AlignCenter);
	GfxPresent ();
}

void UIError (const char *pTitle, const char *pLine1, const char *pLine2)
{
	static const THint Help[] = { { 'A', "OK" } };

	Panel (pTitle);
	GfxText ((PX0 + PX1) / 2, (PY0 + PY1) / 2 - 10, pLine1, C_ERROR, AlignCenter);
	GfxText ((PX0 + PX1) / 2, (PY0 + PY1) / 2 + 12, pLine2, C_LABEL, AlignCenter);
	Hints (Help, 1);
	GfxPresent ();

	PadRead ();
	for (unsigned i = 0; i < 1000; i++)	// 10 s au plus
	{
		Wait ();
		if (PadRead () & (NAV_OK | NAV_BACK | NAV_LEFT | NAV_RIGHT))
		{
			break;
		}
	}
}
