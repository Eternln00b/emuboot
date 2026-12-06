//
// gfx.cpp - dessin logiciel dans une image 640x360, agrandie à l'écran
//
#include "gfx.h"
#include "font8.h"
#include <circle/util.h>

static u32 s_Canvas[GFX_W * GFX_H];
static CBcmFrameBuffer *s_pFB = 0;
static unsigned s_nScale = 1;

boolean GfxInit (unsigned nDisplayWidth, unsigned nDisplayHeight)
{
	// agrandissement entier (pixels nets) ; le GPU met ensuite l'image à
	// la taille de l'écran (1080p : x3 exactement, 720p : x2)
	unsigned sx = nDisplayWidth / GFX_W, sy = nDisplayHeight / GFX_H;
	s_nScale = sx < sy ? sx : sy;
	if (s_nScale < 1)
	{
		s_nScale = 1;
	}

	s_pFB = new CBcmFrameBuffer (GFX_W * s_nScale, GFX_H * s_nScale, 32);
	if (s_pFB == 0 || !s_pFB->Initialize ())
	{
		delete s_pFB;
		s_pFB = 0;

		return FALSE;
	}

	return TRUE;
}

void GfxDone (void)
{
	delete s_pFB;
	s_pFB = 0;
}

unsigned GfxScreenWidth (void)
{
	return s_pFB ? s_pFB->GetWidth () : 0;
}

unsigned GfxScreenHeight (void)
{
	return s_pFB ? s_pFB->GetHeight () : 0;
}

void GfxRect (int x, int y, int w, int h, u32 nColor)
{
	if (x < 0) { w += x; x = 0; }
	if (y < 0) { h += y; y = 0; }
	if (x + w > GFX_W) w = GFX_W - x;
	if (y + h > GFX_H) h = GFX_H - y;

	for (int j = 0; j < h; j++)
	{
		u32 *p = &s_Canvas[(y + j) * GFX_W + x];
		for (int i = 0; i < w; i++)
		{
			p[i] = nColor;
		}
	}
}

void GfxChecker (u32 nColor1, u32 nColor2, int nSize)
{
	for (int y = 0; y < GFX_H; y++)
	{
		for (int x = 0; x < GFX_W; x++)
		{
			s_Canvas[y * GFX_W + x] = ((x / nSize + y / nSize) & 1) ? nColor2 : nColor1;
		}
	}
}

int GfxTextWidth (const char *pText)
{
	return (int) strlen (pText) * 8;
}

int GfxText (int x, int y, const char *pText, u32 nColor, TAlign Align, int nMaxWidth)
{
	int w = GfxTextWidth (pText);

	if (nMaxWidth > 0 && w > nMaxWidth)
	{
		w = nMaxWidth;
	}
	if (Align == AlignCenter)
	{
		x -= w / 2;
	}
	else if (Align == AlignRight)
	{
		x -= w;
	}
	y -= 4;

	for (int n = 0; pText[n] != 0 && (n + 1) * 8 <= w; n++)
	{
		int c = (unsigned char) pText[n];
		if (c >= 'a' && c <= 'z')
		{
			c -= 'a' - 'A';		// tout en majuscules
		}
		if (c < 32 || c > 126)
		{
			c = '?';
		}

		const unsigned char *pGlyph = font8[c - 32];
		for (int j = 0; j < 8; j++)
		{
			int py = y + j;
			if (py < 0 || py >= GFX_H)
			{
				continue;
			}

			for (int i = 0; i < 8; i++)
			{
				int px = x + n * 8 + i;
				if ((pGlyph[j] & (0x80 >> i)) && px >= 0 && px < GFX_W)
				{
					s_Canvas[py * GFX_W + px] = nColor;
				}
			}
		}
	}

	return w;
}

void GfxPresent (void)
{
	if (s_pFB == 0)
	{
		return;
	}

	u8 *pBase = (u8 *) (uintptr) s_pFB->GetBuffer ();
	unsigned nPitch = s_pFB->GetPitch ();
	unsigned s = s_nScale;

	for (unsigned y = 0; y < GFX_H; y++)
	{
		const u32 *pSrc = &s_Canvas[y * GFX_W];
		u32 *pLine = (u32 *) (pBase + y * s * nPitch);
		u32 *pDst = pLine;

		for (unsigned x = 0; x < GFX_W; x++)
		{
			for (unsigned k = 0; k < s; k++)
			{
				*pDst++ = pSrc[x];
			}
		}

		// lignes suivantes : copie de la première
		for (unsigned k = 1; k < s; k++)
		{
			memcpy (pBase + (y * s + k) * nPitch, pLine, GFX_W * s * 4);
		}
	}
}
