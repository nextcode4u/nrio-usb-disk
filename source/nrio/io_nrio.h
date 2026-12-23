#ifndef NRIO_IOINTERFACE_H
#define NRIO_IOINTERFACE_H

#include <nds.h>
#include <nds/disc_io.h>

/* The six standard callbacks used by the DS-Homebrew common DLDI header. */
bool NRIO_Startup(void);
bool NRIO_IsInserted(void);
bool NRIO_ReadSectors(u32 sector, u32 count, void *buffer);
bool NRIO_WriteSectors(u32 sector, u32 count, const void *buffer);
bool NRIO_ClearStatus(void);
bool NRIO_Shutdown(void);


extern const DISC_INTERFACE io_nrio_;

#endif
