//
// kernel.cpp - sélecteur d'OS
//
// Démarré par le firmware à la place d'un OS : liste les OS de /os, attend
// le choix, charge le noyau de l'OS en mémoire puis s'efface devant lui
// (EnableChainBoot de Circle : le noyau est recopié en 0x8000 et lancé, sans
// redémarrer le Pi). Les cœurs 1 à 3 restent en attente (le sélecteur n'en
// utilise qu'un) et le GPU n'a vu qu'un framebuffer simple, rendu avant le
// saut : l'OS lancé démarre comme après un démarrage normal. Son icône
// « Restart » redémarre le Pi, donc ramène ici.
//
#include "kernel.h"
#include "gfx.h"
#include "pad.h"
#include "oslist.h"
#include "config.h"
#include "ui.h"
#include <circle/chainboot.h>
#include <circle/bcmpropertytags.h>
#include <circle/util.h>

static const char FromKernel[] = "emuboot";

static TOS s_OS[OS_MAX];

CKernel::CKernel (void)
:	m_Timer (&m_Interrupt),
	m_Logger (m_Options.GetLogLevel (), &m_Timer),
	m_USBHCI (&m_Interrupt, &m_Timer, TRUE),	// TRUE : branchements à chaud
	m_EMMC (&m_Interrupt, &m_Timer, &m_ActLED),
	m_bMounted (FALSE)
{
}

CKernel::~CKernel (void)
{
	GfxDone ();
	if (m_bMounted)
	{
		f_mount (0, "SD:", 0);
	}
}

boolean CKernel::Initialize (void)
{
	boolean bOK = m_Serial.Initialize (115200);

	if (bOK)
	{
		bOK = m_Logger.Initialize (&m_Serial);
	}
	if (bOK)
	{
		bOK = m_Interrupt.Initialize ();
	}
	if (bOK)
	{
		bOK = m_Timer.Initialize ();
	}

	// image à la taille de l'écran (multiple de 640x360)
	if (bOK)
	{
		CBcmPropertyTags Tags;
		TPropertyTagDisplayDimensions Dim;
		unsigned w = 1920, h = 1080;
		if (Tags.GetTag (PROPTAG_GET_DISPLAY_DIMENSIONS, &Dim, sizeof Dim)
		    && Dim.nWidth >= 320 && Dim.nHeight >= 200)
		{
			w = Dim.nWidth;
			h = Dim.nHeight;
		}
		bOK = GfxInit (w, h);
	}

	if (bOK)
	{
		bOK = m_USBHCI.Initialize ();
	}
	if (bOK)
	{
		bOK = m_EMMC.Initialize ();
	}

	return bOK;
}

boolean CKernel::LoadKernel (const char *pPath)
{
	FIL File;
	if (f_open (&File, pPath, FA_READ | FA_OPEN_EXISTING) != FR_OK)
	{
		return FALSE;
	}

	size_t nSize = f_size (&File);
	u8 *pBuffer = nSize > 0 ? new u8[nSize] : 0;
	if (pBuffer == 0)
	{
		f_close (&File);
		return FALSE;
	}

	size_t nDone = 0;
	while (nDone < nSize)
	{
		UINT nRead;
		if (f_read (&File, pBuffer + nDone, nSize - nDone, &nRead) != FR_OK || nRead == 0)
		{
			break;
		}
		nDone += nRead;
	}
	f_close (&File);

	if (nDone != nSize)
	{
		delete [] pBuffer;
		return FALSE;
	}

	m_Logger.Write (FromKernel, LogNotice, "%s: %u bytes", pPath, nSize);

	// le noyau sera recopié en 0x8000 après la destruction de CKernel
	// (le tampon reste alloué : la mémoire n'est plus gérée à ce moment-là)
	EnableChainBoot (pBuffer, nSize);

	return TRUE;
}

TShutdownMode CKernel::Run (void)
{
	if (f_mount (&m_FileSystem, "SD:", 1) != FR_OK)
	{
		m_Logger.Write (FromKernel, LogError, "Cannot mount SD card");
		PadInit (&m_USBHCI);
		UIError ("Error", "Cannot read the SD card.", "Check the card and restart.");
		return ShutdownHalt;
	}
	m_bMounted = TRUE;

	PadInit (&m_USBHCI);
	ConfigLoad ();

	int nCount = OSListScan (s_OS, OS_MAX);
	m_Logger.Write (FromKernel, LogNotice, "%d OS found", nCount);

	int nSel = 0;
	for (int i = 0; i < nCount; i++)
	{
		if (strcmp (s_OS[i].Folder, g_LastOS) == 0)
		{
			nSel = i;
		}
	}

	for (;;)
	{
		nSel = UIMain (s_OS, nCount, nSel);

		UILoading (&s_OS[nSel]);
		strncpy (g_LastOS, s_OS[nSel].Folder, sizeof g_LastOS - 1);
		ConfigSave ();

		if (LoadKernel (s_OS[nSel].Kernel))
		{
			return ShutdownChainBoot;
		}

		UIError ("Cannot boot", s_OS[nSel].Name, "Cannot read the kernel file.");
	}
}
