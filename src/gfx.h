//
// gfx.h - dessin logiciel dans une image 640x360, agrandie à l'écran
//
// Le sélecteur n'utilise que le framebuffer simple du GPU (pas d'EGL ni de
// dispmanx) : la liaison accélérée avec le GPU reste libre pour l'OS lancé.
//
#ifndef _gfx_h
#define _gfx_h

#include <circle/bcmframebuffer.h>
#include <circle/types.h>

#define GFX_W		640
#define GFX_H		360

#define RGB(r, g, b)	((u32) (((b) & 0xFF) | ((g) & 0xFF) << 8 | ((r) & 0xFF) << 16 | 0xFF000000))

enum TAlign { AlignLeft, AlignCenter, AlignRight };

// framebuffer à la taille de l'écran arrondie à un multiple de 640x360
boolean GfxInit (unsigned nDisplayWidth, unsigned nDisplayHeight);
void GfxDone (void);			// rend le framebuffer au GPU

void GfxRect (int x, int y, int w, int h, u32 nColor);
void GfxChecker (u32 nColor1, u32 nColor2, int nSize);
// texte 8x8 (en majuscules), centré verticalement sur y ; renvoie la largeur
int  GfxText (int x, int y, const char *pText, u32 nColor, TAlign Align = AlignLeft,
	      int nMaxWidth = 0);
int  GfxTextWidth (const char *pText);

void GfxPresent (void);			// copie l'image (agrandie) à l'écran

unsigned GfxScreenWidth (void);
unsigned GfxScreenHeight (void);

#endif
