//
// sysinfo.h - informations sur le Pi (page « Information »)
//
#ifndef _sysinfo_h
#define _sysinfo_h

#define INFO_MAX	12

struct TInfoRow
{
	char Label[24];
	char Value[48];
};

// remplit les lignes (n'appeler qu'en ouvrant la page : lit la carte SD)
int SysInfoGet (TInfoRow *pRows, int nMax, int nOSCount, int nPads);

#endif
