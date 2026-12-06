//
// pad.h - manettes USB pour le sélecteur : croix fixe, trois boutons
//         configurables (démarrer, retour, informations)
//
#ifndef _pad_h
#define _pad_h

#include <circle/usb/usbhcidevice.h>
#include <circle/types.h>

// actions renvoyées par PadRead() (boutons nouvellement enfoncés)
#define NAV_UP		(1 << 0)
#define NAV_DOWN	(1 << 1)
#define NAV_LEFT	(1 << 2)
#define NAV_RIGHT	(1 << 3)
#define NAV_OK		(1 << 4)	// démarrer / valider
#define NAV_BACK	(1 << 5)
#define NAV_INFO	(1 << 6)

enum { ACTION_OK, ACTION_BACK, ACTION_INFO, ACTION_COUNT };

#define PAD_MAX		2

void PadInit (CUSBHCIDevice *pUSB);
void PadPoll (void);			// branchements, à appeler souvent

unsigned PadRead (void);		// NAV_* : nouveaux appuis (croix répétée si maintenue)
unsigned PadHeld (void);		// NAV_* : enfoncés en ce moment
unsigned PadRaw (int nPad);		// boutons bruts (codes, voir pad.cpp)
boolean PadConnected (int nPad);
int PadCount (void);

const char *PadActionName (int nAction);
const char *PadCodeName (u32 nCode);	// un seul bit
u32 PadMapGet (int nAction);
void PadMapSet (int nAction, u32 nCode);	// remplace, retire le code des autres
void PadMapLoad (int nAction, u32 nCodes);
void PadMapReset (void);

#endif
