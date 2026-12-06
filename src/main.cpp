//
// main.cpp - point d'entrée du sélecteur
//
#include "kernel.h"
#include <circle/startup.h>

int main (void)
{
	TShutdownMode ShutdownMode;

	{
		// CKernel est détruit à la fin de ce bloc : USB arrêté, framebuffer
		// rendu au GPU, carte SD démontée, avant le saut vers l'OS
		CKernel Kernel;
		if (!Kernel.Initialize ())
		{
			halt ();
			return EXIT_HALT;
		}

		ShutdownMode = Kernel.Run ();
	}

	if (ShutdownMode == ShutdownChainBoot)
	{
		// sysinit.cpp : EXIT_REBOOT + EnableChainBoot() -> saut vers l'OS
		return EXIT_REBOOT;
	}

	halt ();
	return EXIT_HALT;
}
