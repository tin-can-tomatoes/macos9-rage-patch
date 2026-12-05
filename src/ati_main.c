/*
 * Rage 128 1080p Patcher: Mac OS 9 app.
 * Changes the 1920x1080 60 Hz timing in the "ATI Driver Update" extension's four
 * Rage 128 drivers from ATI's own timing (2368-pixel line, 159.84 MHz) to the
 * standard HDTV timing (2200-pixel line, 148.50 MHz) that current monitors expect.
 * Eight bytes per driver are changed in the file's data fork; nothing else is touched.
 */
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <MacTypes.h>
#include <Quickdraw.h>
#include <Fonts.h>
#include <Windows.h>
#include <Menus.h>
#include <TextEdit.h>
#include <Dialogs.h>
#include <Events.h>
#include <Controls.h>
#include <ControlDefinitions.h>
#include <ToolUtils.h>
#include <Devices.h>
#include <Files.h>
#include <Folders.h>
#include <StandardFile.h>
#include "atitiming.h"

#define APP_VERSION "0.1"
enum { kAppleMenu = 128, kFileMenu = 129 };
enum { kRefApply = 1, kRefUndo = 2, kRefChoose = 3, kRefQuit = 4 };

static WindowPtr     gWin;
static ControlHandle gApplyBtn, gUndoBtn, gChooseBtn, gQuitBtn;
static FSSpec        gSpec;
static int           gHaveSpec, gFileOK, gDone;
static int           gState[ATI_NDRIVERS];
static int           gArmed;                 /* 0, kRefApply or kRefUndo */
static OSErr         gLastErr;
static char          gFileLine[120];
static char          gMsg[2][200];

static void c2p(const char *c, Str255 p)
{
    size_t n = strlen(c);
    if (n > 255) n = 255;
    p[0] = (unsigned char)n;
    memcpy(p + 1, c, n);
}

static void Logf(const char *fmt, ...)
{
    char line[300];
    FILE *f;
    va_list ap;
    va_start(ap, fmt);
    vsprintf(line, fmt, ap);
    va_end(ap);
    f = fopen("Rage 128 1080p Patcher Log.txt", "a");
    if (f) { fprintf(f, "%s\n", line); fclose(f); }
}

static void SetMsg(const char *a, const char *b)
{
    strncpy(gMsg[0], a ? a : "", sizeof(gMsg[0]) - 1);
    strncpy(gMsg[1], b ? b : "", sizeof(gMsg[1]) - 1);
    if (a && *a) Logf("%s", a);
    if (b && *b) Logf("%s", b);
}

static void DrawC(short h, short v, const char *s)
{
    MoveTo(h, v);
    DrawText(s, 0, (short)strlen(s));
}

/* ---------- the file ---------- */

static OSErr OpenIt(SInt8 perm, short *ref)
{
    long eof;
    OSErr err = FSpOpenDF(&gSpec, perm, ref);
    if (err == noErr) {
        err = GetEOF(*ref, &eof);
        if (err == noErr && (unsigned long)eof != ATI_FILE_SIZE) err = paramErr;
        if (err) FSClose(*ref);
    }
    gLastErr = err;
    return err;
}

static void UseDefaultFile(void)
{
    short vRef; long dirID;
    OSErr err = FindFolder(kOnSystemDisk, kExtensionFolderType, kDontCreateFolder, &vRef, &dirID);
    if (err == noErr) err = FSMakeFSSpec(vRef, dirID, "\pATI Driver Update", &gSpec);
    gHaveSpec = (err == noErr);
    gLastErr = err;
    strcpy(gFileLine, "File: ATI Driver Update in the Extensions folder");
}

static void ReadStates(void)
{
    short ref; int k, i;
    for (k = 0; k < ATI_NDRIVERS; k++) gState[k] = ST_UNKNOWN;
    gFileOK = 0;
    if (!gHaveSpec || OpenIt(fsRdPerm, &ref) != noErr) return;
    gFileOK = 1;
    for (k = 0; k < ATI_NDRIVERS; k++) {
        u8 b[ATI_NSITES];
        int ok = 1;
        for (i = 0; i < ATI_NSITES && ok; i++) {
            long n = 1;
            if (SetFPos(ref, fsFromStart, (long)ati_site_offset(k, i)) != noErr || FSRead(ref, &n, &b[i]) != noErr) ok = 0;
        }
        gState[k] = ok ? ati_state(b) : ST_ERROR;
    }
    FSClose(ref);
}

static int CountState(int st)
{
    int k, n = 0;
    for (k = 0; k < ATI_NDRIVERS; k++) if (gState[k] == st) n++;
    return n;
}

/* Writes the standard (undo = 0) or ATI's original (undo = 1) timing into every driver
 * that is currently in the other state. Drivers in an unrecognised state are left alone. */
static int ApplyAll(int undo)
{
    short ref; int k, i, changed = 0;
    int from = undo ? ST_PATCHED : ST_ORIGINAL;
    ReadStates();
    if (!gFileOK) return -1;
    if (CountState(from) == 0) return 0;
    if (OpenIt(fsRdWrPerm, &ref) != noErr) return -1;
    for (k = 0; k < ATI_NDRIVERS; k++) {
        if (gState[k] != from) continue;
        for (i = 0; i < ATI_NSITES; i++) {
            long n = 1; u8 v = undo ? kAtiSiteOrig[i] : kAtiSiteNew[i];
            OSErr err = SetFPos(ref, fsFromStart, (long)ati_site_offset(k, i));
            if (err == noErr) err = FSWrite(ref, &n, &v);
            if (err != noErr) { gLastErr = err; FSClose(ref); return -1; }
        }
        changed++;
    }
    FSClose(ref);
    FlushVol(NULL, gSpec.vRefNum);
    ReadStates();                                   /* read back */
    if (CountState(from) != 0 || CountState(ST_ERROR) != 0) return -2;
    return changed;
}

/* ---------- window ---------- */

static void DrawContents(void)
{
    int k;
    Rect r = gWin->portRect;
    EraseRect(&r);
    TextFont(systemFont); TextSize(12); TextFace(bold);
    DrawC(16, 26, "1920 x 1080 at 60 Hz on Rage 128 cards");
    TextFace(normal);
    TextFont(applFont); TextSize(10);
    DrawC(16, 44, gFileLine);
    if (!gFileOK) {
        char line[120];
        sprintf(line, "This file could not be opened, or is not the expected version (error %d).", (int)gLastErr);
        DrawC(16, 70, line);
        DrawC(16, 84, "Use Choose File to pick a copy of ATI Driver Update (3,010,576 bytes).");
    } else {
        for (k = 0; k < ATI_NDRIVERS; k++) {
            char line[120];
            const char *st = gState[k] == ST_PATCHED ? "standard timing (148.50 MHz, 2200-pixel line)" :
                             gState[k] == ST_ORIGINAL ? "ATI timing (159.84 MHz, 2368-pixel line)" :
                             gState[k] == ST_ERROR ? "read error" : "not recognised; will be left alone";
            sprintf(line, "%s:", kAtiDriver[k].name);
            DrawC(28, 70 + k * 16, line);
            DrawC(130, 70 + k * 16, st);
        }
    }
    DrawC(16, 150, gMsg[0]);
    DrawC(16, 164, gMsg[1]);
    DrawControls(gWin);
}

static void Refresh(void)
{
    Str255 p;
    SetPort(gWin);
    c2p(gArmed == kRefApply ? "Confirm" : "Use Standard", p); SetControlTitle(gApplyBtn, p);
    c2p(gArmed == kRefUndo ? "Confirm" : "Use ATI's", p);     SetControlTitle(gUndoBtn, p);
    HiliteControl(gApplyBtn, (gFileOK && CountState(ST_ORIGINAL) > 0) ? 0 : 255);
    HiliteControl(gUndoBtn,  (gFileOK && CountState(ST_PATCHED) > 0) ? 0 : 255);
    DrawContents();
    ValidRect(&gWin->portRect);
}

static void Rescan(void)
{
    int k;
    gArmed = 0;
    ReadStates();
    Logf("%s", gFileLine);
    if (!gFileOK) Logf("  could not be opened or wrong size (error %d)", (int)gLastErr);
    else for (k = 0; k < ATI_NDRIVERS; k++) Logf("  %s: %s", kAtiDriver[k].name, state_name(gState[k]));
    Refresh();
}

static void Command(int ref)
{
    if (ref == kRefQuit) { gDone = 1; return; }
    if (ref == kRefChoose) {
        StandardFileReply reply;
        gArmed = 0;
        StandardGetFile(NULL, -1, NULL, &reply);
        if (reply.sfGood) {
            char name[64];
            gSpec = reply.sfFile; gHaveSpec = 1;
            memcpy(name, gSpec.name + 1, gSpec.name[0]); name[gSpec.name[0]] = 0;
            sprintf(gFileLine, "File: %s (chosen by hand)", name);
            SetMsg("", "");
        }
        Rescan();
        return;
    }
    if (ref != kRefApply && ref != kRefUndo) return;
    if (gArmed != ref) {
        gArmed = ref;
        SetMsg(ref == kRefApply ? "Click Confirm to write the standard 1920 x 1080 timing into the file."
                                : "Click Confirm to put ATI's original 1920 x 1080 timing back.",
               "Click anywhere else to cancel.");
        Refresh();
        return;
    }
    {
        int n; char line[160];
        gArmed = 0;
        SetCursor(*GetCursor(watchCursor));
        n = ApplyAll(ref == kRefUndo);
        InitCursor();
        if (n >= 0) {
            sprintf(line, "Done: %d driver%s changed and read back.", n, n == 1 ? "" : "s");
            SetMsg(line, "Restart for the change to take effect.");
        } else if (n == -2) {
            SetMsg("The read-back did not match. Use the other button to try to put the file back.", "");
        } else {
            sprintf(line, "The file could not be changed (error %d).", (int)gLastErr);
            SetMsg(line, gLastErr == opWrErr || gLastErr == permErr || gLastErr == fLckdErr || gLastErr == wPrErr ?
                         "It is in use or locked. Patch a copy with Choose File, then swap it in and restart." : "");
        }
        Refresh();
    }
}

static void MakeWindow(void)
{
    Rect r;
    SetRect(&r, 80, 80, 80 + 500, 80 + 220);
    gWin = NewCWindow(NULL, &r, "\pRage 128 1080p Patcher", true, noGrowDocProc, (WindowPtr)-1, true, 0);
    SetPort(gWin);
    SetRect(&r, 16, 184, 126, 204);
    gApplyBtn = NewControl(gWin, &r, "\pUse Standard", true, 0, 0, 1, pushButProc, kRefApply);
    SetRect(&r, 136, 184, 236, 204);
    gUndoBtn = NewControl(gWin, &r, "\pUse ATI's", true, 0, 0, 1, pushButProc, kRefUndo);
    SetRect(&r, 276, 184, 386, 204);
    gChooseBtn = NewControl(gWin, &r, "\pChoose File", true, 0, 0, 1, pushButProc, kRefChoose);
    SetRect(&r, 404, 184, 484, 204);
    gQuitBtn = NewControl(gWin, &r, "\pQuit", true, 0, 0, 1, pushButProc, kRefQuit);
}

static void MakeMenus(void)
{
    MenuHandle m;
    m = NewMenu(kAppleMenu, "\p\024");
    AppendMenu(m, "\pAbout Rage 128 1080p Patcher;(-");
    AppendResMenu(m, 'DRVR');
    InsertMenu(m, 0);
    m = NewMenu(kFileMenu, "\pFile");     /* same commands as the buttons */
    AppendMenu(m, "\pUse Standard Timing;Use ATI's Timing;(-;Choose File/O;(-;Quit/Q");
    InsertMenu(m, 0);
    DrawMenuBar();
}

static void DoMenu(long choice)
{
    short menu = HiWord(choice), item = LoWord(choice);
    if (menu == kAppleMenu) {
        if (item == 1) {
            gArmed = 0;
            SetMsg("Rage 128 1080p Patcher " APP_VERSION ": makes 1920 x 1080 at 60 Hz on ATI Rage 128 cards",
                   "use the standard HDTV timing, so current monitors show it correctly over VGA.");
            Refresh();
        } else if (item > 1) { Str255 name; GetMenuItemText(GetMenuHandle(kAppleMenu), item, name); OpenDeskAcc(name); }
    } else if (menu == kFileMenu) {
        Logf("menu: File item %d", (int)item);
        if (item == 1) Command(kRefApply);
        else if (item == 2) Command(kRefUndo);
        else if (item == 4) Command(kRefChoose);
        else if (item == 6) Command(kRefQuit);
    }
    HiliteMenu(0);
}

static void DoClick(EventRecord *e)
{
    WindowPtr w; ControlHandle c; Point pt;
    short part = FindWindow(e->where, &w);
    switch (part) {
        case inMenuBar: DoMenu(MenuSelect(e->where)); break;
        case inSysWindow: SystemClick(e, w); break;
        case inDrag: DragWindow(w, e->where, &qd.screenBits.bounds); break;
        case inGoAway: if (TrackGoAway(w, e->where)) gDone = 1; break;
        case inContent:
            if (w != FrontWindow()) { SelectWindow(w); break; }
            SetPort(w); pt = e->where; GlobalToLocal(&pt);
            c = NULL;
            part = FindControl(pt, w, &c);
            if (part && c) {
                long ref = GetControlReference(c);
                short tracked = TrackControl(c, pt, NULL);
                Logf("click at %d,%d: control %ld, part %d, tracked %d", (int)pt.h, (int)pt.v, ref, (int)part, (int)tracked);
                if (tracked) Command((int)ref);
            } else {
                Logf("click at %d,%d: no control", (int)pt.h, (int)pt.v);
                if (gArmed) { gArmed = 0; SetMsg("Cancelled; nothing was written.", ""); Refresh(); }
            }
            break;
    }
}

int main(void)
{
    EventRecord e;

    MaxApplZone();
    InitGraf(&qd.thePort); InitFonts(); InitWindows(); InitMenus(); TEInit(); InitDialogs(NULL); InitCursor();
    FlushEvents(everyEvent, 0);

    MakeMenus();
    MakeWindow();
    SetMsg("", "");
    Logf("--- Rage 128 1080p Patcher " APP_VERSION " started ---");
    UseDefaultFile();
    Rescan();

    while (!gDone) {
        if (!WaitNextEvent(everyEvent, &e, 30, NULL)) continue;
        switch (e.what) {
            case mouseDown: DoClick(&e); break;
            case keyDown: case autoKey:
                if (e.modifiers & cmdKey) DoMenu(MenuKey((char)(e.message & charCodeMask)));
                break;
            case updateEvt:
                if ((WindowPtr)e.message == gWin) { SetPort(gWin); BeginUpdate(gWin); DrawContents(); EndUpdate(gWin); }
                else { BeginUpdate((WindowPtr)e.message); EndUpdate((WindowPtr)e.message); }
                break;
        }
    }
    return 0;
}
