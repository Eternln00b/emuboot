//
// sysinfo.cpp - informations sur le Pi (page « Information »)
//
#include "sysinfo.h"
#include "gfx.h"
#include <circle/bcmpropertytags.h>
#include <circle/machineinfo.h>
#include <circle/string.h>
#include <circle/util.h>
#include <fatfs/ff.h>

#define VERSION		"1.0"

static void Set (TInfoRow *pRow, const char *pLabel, const char *pValue)
{
	strncpy (pRow->Label, pLabel, sizeof pRow->Label - 1);
	pRow->Label[sizeof pRow->Label - 1] = 0;
	strncpy (pRow->Value, pValue, sizeof pRow->Value - 1);
	pRow->Value[sizeof pRow->Value - 1] = 0;
}

static unsigned Clock (u32 nTag, u32 nId)
{
	CBcmPropertyTags Tags;
	TPropertyTagClockRate Rate;

	Rate.nClockId = nId;
	if (!Tags.GetTag (nTag, &Rate, sizeof Rate, 4))
	{
		return 0;
	}

	return Rate.nRate / 1000000;
}

// date (AAAA-MM-JJ) d'un horodatage Unix (date de compilation du firmware)
static void UnixDate (u32 nTime, CString &rOut)
{
	int z = (int) (nTime / 86400) + 719468;
	int era = z / 146097;
	int doe = z - era * 146097;
	int yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
	int y = yoe + era * 400;
	int doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
	int mp = (5 * doy + 2) / 153;
	int d = doy - (153 * mp + 2) / 5 + 1;
	int m = mp < 10 ? mp + 3 : mp - 9;
	if (m <= 2)
	{
		y++;
	}

	rOut.Format ("%04d-%02d-%02d", y, m, d);
}

int SysInfoGet (TInfoRow *pRows, int nMax, int nOSCount, int nPads)
{
	CBcmPropertyTags Tags;
	CString s;
	int n = 0;

	if (nMax < INFO_MAX)
	{
		return 0;
	}

	Set (&pRows[n++], "Version", VERSION);
	Set (&pRows[n++], "Model", CMachineInfo::Get ()->GetMachineName ());

#if RASPPI == 1
	Set (&pRows[n++], "CPU", "ARM1176JZF-S");
#elif RASPPI == 2
	Set (&pRows[n++], "CPU", "Cortex-A7 x4");
#else
	Set (&pRows[n++], "CPU", "Cortex-A53 x4");
#endif

	s.Format ("%u / %u MHz", Clock (PROPTAG_GET_CLOCK_RATE, CLOCK_ID_ARM),
		  Clock (PROPTAG_GET_MAX_CLOCK_RATE, CLOCK_ID_ARM));
	Set (&pRows[n++], "CPU frequency", s);

	s.Format ("%u MHz", Clock (PROPTAG_GET_CLOCK_RATE, CLOCK_ID_CORE));
	Set (&pRows[n++], "GPU frequency", s);

	TPropertyTagTemperature Temp;
	Temp.nTemperatureId = TEMPERATURE_ID;
	if (Tags.GetTag (PROPTAG_GET_TEMPERATURE, &Temp, sizeof Temp, 4))
	{
		s.Format ("%u.%u C", Temp.nValue / 1000, Temp.nValue % 1000 / 100);
	}
	else
	{
		s = "-";
	}
	Set (&pRows[n++], "CPU temperature", s);

	TPropertyTagMemory Arm, Vc;
	if (Tags.GetTag (PROPTAG_GET_ARM_MEMORY, &Arm, sizeof Arm)
	    && Tags.GetTag (PROPTAG_GET_VC_MEMORY, &Vc, sizeof Vc))
	{
		s.Format ("%u MB / %u MB", Arm.nSize >> 20, Vc.nSize >> 20);
	}
	else
	{
		s = "-";
	}
	Set (&pRows[n++], "RAM (ARM / GPU)", s);

	DWORD nFree;
	FATFS *pFS;
	if (f_getfree ("SD:", &nFree, &pFS) == FR_OK)
	{
		u64 nTotal = (u64) (pFS->n_fatent - 2) * pFS->csize * 512;
		u64 nAvail = (u64) nFree * pFS->csize * 512;
		unsigned t10 = (unsigned) (nTotal / (1024 * 1024 * 1024 / 10));
		unsigned a10 = (unsigned) (nAvail / (1024 * 1024 * 1024 / 10));
		s.Format ("%u.%u GB, %u.%u GB free", t10 / 10, t10 % 10, a10 / 10, a10 % 10);
	}
	else
	{
		s = "-";
	}
	Set (&pRows[n++], "SD card", s);

	TPropertyTagDisplayDimensions Dim;
	if (Tags.GetTag (PROPTAG_GET_DISPLAY_DIMENSIONS, &Dim, sizeof Dim))
	{
		s.Format ("%ux%u", Dim.nWidth, Dim.nHeight);
	}
	else
	{
		s.Format ("%ux%u", GfxScreenWidth (), GfxScreenHeight ());
	}
	Set (&pRows[n++], "Display", s);

	s.Format ("%d installed", nOSCount);
	Set (&pRows[n++], "Operating systems", s);

	s.Format ("%d connected", nPads);
	Set (&pRows[n++], "Controllers", s);

	TPropertyTagSimple Rev;
	if (Tags.GetTag (PROPTAG_GET_FIRMWARE_REVISION, &Rev, sizeof Rev))
	{
		UnixDate (Rev.nValue, s);
	}
	else
	{
		s = "-";
	}
	Set (&pRows[n++], "Firmware", s);

	return n;
}
