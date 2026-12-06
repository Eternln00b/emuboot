//
// config.h - réglages du sélecteur : /emuboot/config.cfg
//
#ifndef _config_h
#define _config_h

#define CONFIG_DIR	"SD:/emuboot"
#define CONFIG_FILE	CONFIG_DIR "/config.cfg"

extern char g_LastOS[64];	// dossier du dernier OS lancé (curseur au démarrage)

void ConfigLoad (void);
void ConfigSave (void);

#endif
