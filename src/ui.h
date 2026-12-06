//
// ui.h - écrans du sélecteur (style RePlay : panneau bleu, ligne rouge)
//
#ifndef _ui_h
#define _ui_h

#include "oslist.h"

// liste des OS : renvoie l'indice de l'OS à démarrer (attend le choix)
int UIMain (TOS *pList, int nCount, int nSelected);

void UILoading (const TOS *pOS);
void UIError (const char *pTitle, const char *pLine1, const char *pLine2);

#endif
