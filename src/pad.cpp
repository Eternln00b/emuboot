//
// pad.cpp - manettes USB pour le sélecteur
//
// Comme dans les OS (pad.c de Next SF-Box) : un « code » est un bit,
// 0..15 pour une manette connue de Circle (PS3/PS4/Xbox/Switch Pro, boutons
// nommés à la façon Xbox), 16..31 pour les boutons bruts d'une manette
// générique (HID). La croix (hat, stick ou croix d'une manette connue)
// marche toujours ; les trois actions sont configurables dans « Button
// setup », car les boutons indiqués à l'écran ne tombent pas toujours
// au bon endroit selon la manette.
//
#include "pad.h"
#include <circle/devicenameservice.h>
#include <circle/usb/usbgamepad.h>
#include <circle/timer.h>
#include <circle/string.h>
#include <circle/util.h>

// masques des boutons des manettes connues (circle/usb/usbgamepad.h)
#define CB_LT		(1u << 3)
#define CB_RT		(1u << 4)
#define CB_LB		(1u << 5)
#define CB_RB		(1u << 6)
#define CB_Y		(1u << 7)
#define CB_B		(1u << 8)
#define CB_A		(1u << 9)
#define CB_X		(1u << 10)
#define CB_SELECT	(1u << 11)
#define CB_START	(1u << 14)

// bouton brut n (1 = premier) d'une manette générique
#define GEN(n)		(1u << (16 + (n) - 1))

// mêmes positions que dans Next SF-Box : A à droite, B en bas, X en haut
// (disposition Super Nintendo) ; Start valide aussi
static const struct
{
	const char *pName;
	u32 nDefault;
}
s_Actions[ACTION_COUNT] =
{
	{ "Boot / OK",   CB_B | CB_START | GEN (2) | GEN (10) },
	{ "Back",        CB_A | GEN (3) },
	{ "Information", CB_Y | GEN (1) }
};

static u32 s_Map[ACTION_COUNT];

static CUSBHCIDevice *s_pUSB = 0;
static CUSBGamePadDevice *s_pPad[PAD_MAX];
static boolean s_bKnown[PAD_MAX];
static volatile TGamePadState s_State[PAD_MAX];

static unsigned s_nPrev, s_nHeldDir, s_nRepeat;

static void StatusHandler (unsigned nIndex, const TGamePadState *pState)
{
	if (nIndex < PAD_MAX && pState != 0)
	{
		memcpy ((void *) &s_State[nIndex], pState, sizeof *pState);
	}
}

static void RemovedHandler (CDevice *pDevice, void *pContext)
{
	for (unsigned i = 0; i < PAD_MAX; i++)
	{
		if (s_pPad[i] == (CUSBGamePadDevice *) pDevice)
		{
			s_pPad[i] = 0;
			memset ((void *) &s_State[i], 0, sizeof s_State[i]);
		}
	}
}

void PadInit (CUSBHCIDevice *pUSB)
{
	s_pUSB = pUSB;
	PadMapReset ();
}

void PadPoll (void)
{
	if (s_pUSB == 0 || !s_pUSB->UpdatePlugAndPlay ())
	{
		return;
	}

	for (unsigned i = 0; i < PAD_MAX; i++)
	{
		if (s_pPad[i] != 0)
		{
			continue;
		}

		CUSBGamePadDevice *pPad = (CUSBGamePadDevice *)
			CDeviceNameService::Get ()->GetDevice ("upad", i + 1, FALSE);
		if (pPad == 0)
		{
			continue;
		}

		s_bKnown[i] = (pPad->GetProperties () & GamePadPropertyIsKnown) != 0;
		const TGamePadState *pState = pPad->GetInitialState ();
		if (pState != 0)
		{
			memcpy ((void *) &s_State[i], pState, sizeof *pState);
		}

		s_pPad[i] = pPad;
		pPad->RegisterRemovedHandler (RemovedHandler, 0);
		pPad->RegisterStatusHandler (StatusHandler);
	}
}

boolean PadConnected (int nPad)
{
	return nPad >= 0 && nPad < PAD_MAX && s_pPad[nPad] != 0;
}

int PadCount (void)
{
	int n = 0;

	for (int i = 0; i < PAD_MAX; i++)
	{
		n += PadConnected (i);
	}

	return n;
}

unsigned PadRaw (int nPad)
{
	if (!PadConnected (nPad))
	{
		return 0;
	}

	u32 nButtons = s_State[nPad].buttons & 0xFFFF;

	return s_bKnown[nPad] ? nButtons : nButtons << 16;
}

static int AxisDir (const volatile TGamePadState &s, int nAxis)
{
	if (nAxis >= s.naxes)
	{
		return 0;
	}

	int nMin = s.axes[nAxis].minimum, nMax = s.axes[nAxis].maximum;
	int nRange = nMax - nMin;
	if (nRange <= 0)
	{
		return 0;
	}

	int nValue = s.axes[nAxis].value - nMin;
	if (nValue < nRange / 4)	return -1;
	if (nValue > nRange * 3 / 4)	return 1;

	return 0;
}

unsigned PadHeld (void)
{
	unsigned nNav = 0;

	for (int i = 0; i < PAD_MAX; i++)
	{
		if (!PadConnected (i))
		{
			continue;
		}

		const volatile TGamePadState &s = s_State[i];

		if (s_bKnown[i])
		{
			if (s.buttons & GamePadButtonUp)	nNav |= NAV_UP;
			if (s.buttons & GamePadButtonDown)	nNav |= NAV_DOWN;
			if (s.buttons & GamePadButtonLeft)	nNav |= NAV_LEFT;
			if (s.buttons & GamePadButtonRight)	nNav |= NAV_RIGHT;
		}

		// stick gauche ou axes 0/1
		int x = AxisDir (s, 0), y = AxisDir (s, 1);
		if (x < 0) nNav |= NAV_LEFT;
		if (x > 0) nNav |= NAV_RIGHT;
		if (y < 0) nNav |= NAV_UP;
		if (y > 0) nNav |= NAV_DOWN;

		// hat (croix des manettes génériques) : 0 = haut, sens horaire
		if (s.nhats > 0 && s.hats[0] >= 0 && s.hats[0] <= 7)
		{
			int h = s.hats[0];
			if (h == 7 || h == 0 || h == 1) nNav |= NAV_UP;
			if (h == 1 || h == 2 || h == 3) nNav |= NAV_RIGHT;
			if (h == 3 || h == 4 || h == 5) nNav |= NAV_DOWN;
			if (h == 5 || h == 6 || h == 7) nNav |= NAV_LEFT;
		}

		u32 nRaw = PadRaw (i);
		if (nRaw & s_Map[ACTION_OK])	nNav |= NAV_OK;
		if (nRaw & s_Map[ACTION_BACK])	nNav |= NAV_BACK;
		if (nRaw & s_Map[ACTION_INFO])	nNav |= NAV_INFO;
	}

	return nNav;
}

unsigned PadRead (void)
{
	unsigned nHeld = PadHeld ();
	unsigned nPressed = nHeld & ~s_nPrev;
	s_nPrev = nHeld;

	// croix maintenue : répétition (~20 Hz après 300 ms, à 100 appels/s)
	unsigned nDir = nHeld & (NAV_UP | NAV_DOWN | NAV_LEFT | NAV_RIGHT);
	if (nDir != 0 && nDir == s_nHeldDir)
	{
		if (++s_nRepeat > 30 && s_nRepeat % 5 == 0)
		{
			nPressed |= nDir;
		}
	}
	else
	{
		s_nHeldDir = nDir;
		s_nRepeat = 0;
	}

	return nPressed;
}

const char *PadActionName (int nAction)
{
	return nAction >= 0 && nAction < ACTION_COUNT ? s_Actions[nAction].pName : "";
}

const char *PadCodeName (u32 nCode)
{
	static const char *const Known[16] =
	{
		"Guide", "?", "?", "LT", "RT", "LB", "RB", "Y",
		"B", "A", "X", "Select", "L3", "R3", "Start", "?"
	};
	static CString Buf;

	for (unsigned i = 0; i < 32; i++)
	{
		if (nCode == (1u << i))
		{
			if (i < 16)
			{
				return Known[i];
			}

			Buf.Format ("Button %u", i - 16 + 1);

			return Buf;
		}
	}

	return "-";
}

u32 PadMapGet (int nAction)
{
	return nAction >= 0 && nAction < ACTION_COUNT ? s_Map[nAction] : 0;
}

void PadMapSet (int nAction, u32 nCode)
{
	if (nAction < 0 || nAction >= ACTION_COUNT)
	{
		return;
	}

	for (int i = 0; i < ACTION_COUNT; i++)
	{
		s_Map[i] &= ~nCode;
	}

	s_Map[nAction] = nCode;
}

void PadMapLoad (int nAction, u32 nCodes)
{
	if (nAction >= 0 && nAction < ACTION_COUNT)
	{
		s_Map[nAction] = nCodes;
	}
}

void PadMapReset (void)
{
	for (int i = 0; i < ACTION_COUNT; i++)
	{
		s_Map[i] = s_Actions[i].nDefault;
	}
}
