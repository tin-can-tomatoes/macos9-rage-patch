#include "atitiming.h"

/* ---- Mac OS 9 "ATI Driver Update": 1920x1080 timing ---- */

/* Pixel clock (2 bytes, 10 kHz units: 15984 -> 14850), line length (2 bytes:
 * 2368 -> 2200), horizontal front porch (32 -> 88), horizontal sync width
 * (144 -> 44), vertical front porch (3 -> 4), vertical sync width (3 -> 5). */
const u32 kAtiSiteOffset[ATI_NSITES] = { 1230748U, 1230749U, 1230752U, 1230753U, 1230756U, 1230759U, 1230766U, 1230769U };
const u8  kAtiSiteOrig[ATI_NSITES]   = { 0x3e, 0x70, 0x09, 0x40, 0x20, 0x90, 0x03, 0x03 };
const u8  kAtiSiteNew[ATI_NSITES]    = { 0x3a, 0x02, 0x08, 0x98, 0x58, 0x2c, 0x04, 0x05 };

/* The same timing entry sits in each of the four Rage 128 drivers in the file. */
const AtiDriver kAtiDriver[ATI_NDRIVERS] = {
    { "ATY,Rage128y",  1230748U },
    { "ATY,Rage128s",  1167899U },
    { "ATY,Rage128Ps", 1098881U },
    { "ATY,Rage128Pd", 1466048U }
};

u32 ati_site_offset(int driver, int site)
{
    return kAtiDriver[driver].firstSite + (kAtiSiteOffset[site] - kAtiSiteOffset[0]);
}

int ati_state(const u8 bytes[ATI_NSITES])
{
    int i, nOrig = 0, nNew = 0;
    for (i = 0; i < ATI_NSITES; i++) {
        if (bytes[i] == kAtiSiteOrig[i]) nOrig++;
        if (bytes[i] == kAtiSiteNew[i]) nNew++;
    }
    if (nNew == ATI_NSITES) return ST_PATCHED;
    if (nOrig == ATI_NSITES) return ST_ORIGINAL;
    return ST_UNKNOWN;
}

const char *state_name(int st)
{
    switch (st) {
        case ST_ORIGINAL: return "not applied";
        case ST_PATCHED:  return "applied";
        case ST_ERROR:    return "read error";
        default:          return "unrecognised";
    }
}
