#ifndef ATITIMING_H
#define ATITIMING_H
/*
 * The 1920x1080 60 Hz timing bytes inside Mac OS 9's "ATI Driver Update"
 * extension (ATI's version 2.4.4, data fork of 3010576 bytes), and how to
 * recognise their state. Used by ati_main.c.
 */
typedef unsigned char u8;
typedef unsigned int  u32;

enum { ST_ERROR = -1, ST_UNKNOWN = 0, ST_ORIGINAL = 1, ST_PATCHED = 2 };

#define ATI_FILE_SIZE    3010576U   /* expected size of "ATI Driver Update" */

/* The eight timing bytes of one driver: offsets (of the ATY,Rage128y driver's
 * copy), ATI's values and the standard timing's values. */
#define ATI_NSITES 8
extern const u32 kAtiSiteOffset[ATI_NSITES];
extern const u8  kAtiSiteOrig[ATI_NSITES];
extern const u8  kAtiSiteNew[ATI_NSITES];
int  ati_state(const u8 bytes[ATI_NSITES]);    /* ST_ORIGINAL, ST_PATCHED or ST_UNKNOWN */

/* The four Rage 128 drivers in that file that carry the timing entry. */
#define ATI_NDRIVERS 4
typedef struct { const char *name; u32 firstSite; } AtiDriver;
extern const AtiDriver kAtiDriver[ATI_NDRIVERS];
u32  ati_site_offset(int driver, int site);    /* file offset of one timing byte of one driver */

const char *state_name(int st);
#endif
