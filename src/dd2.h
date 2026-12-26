#ifndef DD2_H
#define DD2_H

#include "platform.h"
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>

#define SCREENWIDTH 64
#define MAXOBJECTS 164
#define NUMSOUNDS 24
#define ABS(x) ((int)(x) > 0 ? (int)(x) : -(int)(x))
#define EGAWRITEMODE(x) ((void)0)
#define EGAMAPMASK(x) ((void)0)


#define SHOTWALLSND      1
#define SLIMESLOPSND     2
#define JUMPSND          3
#define LANDSND          4
#define SHOTMONSTERSND   5
#define SHOTMISSSND      6
#define NOAMMOSND        7
#define KNIFETHROWSND    8
#define GAMEOVERSND      9
#define DEATHSND         10
#define LEVELDONESND     11
#define OPENDOORSND      12
#define RELOADSND        13
#define GHOSTFADESND     14
#define GHOSTREALSND     15
#define TREASURE1SND     16
#define TREASURE2SND     17
#define TREASURE3SND     18
#define TREASURE4SND     19
#define TREASURE5SND     20
#define EXTRADAVESND     21
#define LEVELSTARTSND    22
#define MASTFIRESND      23
#define HITHEADSND       24

typedef enum {
    nothing, daveobj, zombieobj, throwerobj, slimeobj, spiderobj, ghostobj,
    werewolfobj, skullobj, bonusobj, frankobj, masterobj, delbertobj,
    lastmonsterobj, handobj, mastershotobj, knifeobj, fireballobj, inertobj
} classtype;

#define ex_playing 0
#define ex_completed 1
#define ex_bossdead 100
#define ex_knifed -1
#define ex_slimed -2
#define ex_grabbed -3
#define ex_spider -4
#define ex_ghost -5
#define ex_werewolf -6
#define ex_hit -7
#define ex_deadlytile -8

struct objstruct;
typedef struct statestruct {
    int16_t leftshapenum, rightshapenum;
    int16_t thinkalways;
    int16_t tictime;
    int16_t xmove, ymove;
    void (*think)(void);
    void (*contact)(struct objstruct *ob, struct objstruct *hit);
    void (*react)(void);
    struct statestruct *nextstate;
} statetype;

typedef struct objstruct {
    int16_t obclass;
    int16_t active;
    int16_t shapenum;
    uint16_t x, y;
    uint16_t left, top, right, bottom;
    int16_t tileleft, tiletop, tileright, tilebottom;
    uint16_t oldleft, oldtop, oldright, oldbottom;
    int16_t oldtileleft, oldtiletop, oldtileright, oldtilebottom;
    int16_t xmove, ymove;
    int16_t xspeed, yspeed;
    int16_t hittop, hitright, hitbottom, hitleft;
    int16_t xdir, ydir;
    int16_t hitpoints;
    int16_t ticcount;
    int16_t thinkdelay;
    statetype *state;
    int16_t temp1, temp2, temp3, temp4, temp5, temp6, temp7, temp8;
    void (*contact)(struct objstruct *ob, struct objstruct *hit);
    void (*react)(void);
    struct objstruct *ptr1, *ptr2;
} objtype;

typedef struct {
    uint16_t wide;
    uint16_t height;
    const uint8_t *source;
    uint16_t dest;
    uint16_t planesize;
} updatetype;

typedef struct __attribute__((packed)) {
    int32_t planesize;
    int16_t unk4, unk6;
    uint16_t pictableofs;
    int16_t unkA;
    uint16_t spritetableofs;
    int16_t unkE;
    int16_t tile8count;
    int16_t unk12[8];
    int16_t piccount;
    int16_t unk24[2];
    int16_t picmcount;
    int32_t picbase;
    int16_t spritecount;
} grheadtype;

typedef struct {
    int16_t width, height;
    uint32_t offset;
    char name[8];
} pictype;

typedef struct {
    int16_t width, height, orgx, orgy;
    int16_t xl, yl, xh, yh;
    char name[10];
    uint16_t planesize;
    int16_t xofs, yofs;
} spritetype;

typedef struct {
    int16_t height;
    int16_t location[256];
    uint8_t width[256];
} fontstruct;

typedef struct {
    int16_t width, height, planes, screenx, screeny, screenw, screenh;
    uint16_t planesize;
} LevelDef;

typedef enum { north, northeast, east, southeast, south, southwest, west,
               northwest, nodir } dirtype;

typedef struct {
    dirtype dir;
    uint8_t button1, button2;
    /* Port extension for SDL2 gamepads: Start / Back buttons (0 for the keyboard and for
     * the original joystick emulation).  The game itself only reads button1/button2/dir;
     * these two let the menus, title screen and dialogs accept a pad without a keyboard. */
    uint8_t start, select;
} ControlStruct;

typedef enum { keyboard, mouse, joystick1, joystick2, demo } inputtype;
typedef enum { off, spkr, adlib } soundtype;
typedef enum { text, CGAgr, EGAgr, VGAgr } grtype;
typedef enum { NOcard, MDAcard, CGAcard, EGAcard, MCGAcard, VGAcard,
               HGCcard = 0x80, HGCPcard, HICcard } cardtype;

extern grtype grmode;
extern cardtype videocard;
extern int16_t soundmode;

/* main-file globals */
extern char ch;
extern char str[80];
extern uint8_t ega_planes[4][65536];
extern int16_t kbdstarted;
extern uint16_t originxmax, originymax;
extern int16_t soundstarted;
extern uint16_t originxmin, originymin;
extern int16_t godmode;
extern int32_t grplanesize;
extern uint8_t *northwall, *southwall;
extern int16_t joystickok, loadedlevel;
extern uint16_t playerxmax, playerymax, playerxmin, playerymin;
extern int16_t numpicm;
extern char chunkneeded[5];
extern uint16_t titletics;
extern int16_t numpics;
extern char spriteneeded[800];
extern int16_t noendscreen;
extern uint16_t *tinf;
extern int32_t unused4E02;
extern uint16_t introdest;
extern uint8_t *eastwall, *westwall;
extern grheadtype *grhead;
extern uint16_t titletime, introheight;
extern int16_t introshape;
extern uint16_t introplanesize;
extern int16_t numtile8;
extern uint16_t introwidth;
extern int16_t numsprites;
extern uint8_t *animtile;
extern char tileneeded[1024];
extern int16_t needsprites[10];
extern char *tilenames;
extern uint8_t *intile;
extern int16_t debugok;
extern int16_t handle;
extern objtype objlist[MAXOBJECTS];
extern ControlStruct c;
extern int16_t lastdir, jumpheld, unused8BEC;
extern objtype *new, *check;
extern int32_t savetime;
extern int16_t fireready, lives, lastobjindex;
extern objtype *lastobj, *ob;
extern int32_t unused8C00;
extern objtype obj;
extern int16_t fadein;
extern int32_t unused8C60;
extern int16_t resetgame, singlestep, playstate;
extern int32_t nextextra, lasttimecount;
extern int16_t unused8C72, originxtile, unused8C76;
extern int16_t upxl[3], upxh[3], upyl[3], upyh[3];
extern int16_t statuscount, oldxtile, oldytile, page, originytile;
extern uint16_t tics, bufferofs, statusofs;
extern updatetype updatelist[2][50];
extern int32_t unused9088;

/* DD2DRAW.C globals */
extern updatetype *endupdate;
extern uint16_t framecount;
extern uint16_t originxglobal, originyglobal;
extern int16_t panx, pany;

/* DD2INTRO.C globals */
extern int32_t picoffset;
extern uint16_t px, py, pxl, pxh, pyl, pyh, fontcolor, pdrawmode;
extern int16_t sx, sy, leftedge, screencenterx, screencentery;
extern int16_t win_xl, win_yl, win_xh, win_yh;

/* IDLIB.C graphics */
extern spritetype image;
extern spritetype *spritetable;
extern uint8_t *spritesegs[870];
extern fontstruct *fontseg;
extern pictype *pictable;
extern uint8_t *picsegs[4];
extern uint8_t *tilesegs[1024];
extern uint8_t *levelseg;
extern uint8_t *progpic;
extern uint8_t *sound_data;
extern uint8_t *grhead_data;
extern uint8_t *egagraph_data;
extern int32_t score, highscore;
extern int16_t level;
extern LevelDef *levelheader;
extern uint16_t *mapplane[4];
extern int16_t mapbwide, mapwwide, mapwidthextra, mapheight;
extern uint16_t *maphead;
extern uint8_t *endscreen;
extern uint8_t *font_data;
extern uint8_t *sounds_data;
extern uint8_t *egahead_data;
extern uint8_t *egagraph_asset;

/* Key bindings / controls */
extern inputtype playermode[3];
extern char key[8], keyB1, keyB2;
extern int16_t buttonflip;
extern int16_t JoyXlow[3], JoyXhigh[3], JoyYlow[3], JoyYhigh[3];
extern int16_t lastkey;

/* EGA graphics config */
extern uint16_t picsegs_placeholder;

/* Functions */

/* game_main.c */
void Quit(char *error);
objtype *GetNewObj(void);
void SpawnNewObj(int16_t obclass, uint16_t x, uint16_t y, int16_t xdir, statetype *state);
int16_t CheckContact(objtype *ob1, objtype *ob2);
void CalcBounds(void);
void DoGravity(void);
void ClipToWalls(void);
void ClipYMove(void);
void ClipXMove(void);
void CheckGround(void);
void ChangeState(statetype *state);
void DoActor(void);
void HelpScreen(void);
void MemoryScreen(void);
void DebugKeys(void);
int16_t CheckKeys(void);
int16_t DiskError(int16_t errval, int16_t ax, int16_t bp, int16_t si);
void SetupTileInfo(void);
void PatchPointers(void);
void InitGraphics(void);
void CacheTiles(void);
void LoadSpriteChunk(int16_t chunk);
void SpriteTest(void);
void LoadNeededChunks(void);
void LoadLevel(void);
void WinGame(void);
void TitleTimer(void);
void WaitTitle(void);
void LevelIntro(void);
void DrawTitle(void);
void TitleLoop(void);
void GameLoop(void);
void PlayLoop(void);
void Dummy(void);
void BadReact(void);
void ScrollScreen(void);
void CenterScreen(void);

/* game_actors.c */
void ScanInfoPlane(void);
void GivePoints(uint16_t x, uint16_t y, int16_t type);
void CheckTiles(void);

/* game_draw.c */
void CalcTics(void);
void RefreshScreen(void);
void InitRefresh(void);
void ScrollOrigin(void);
int16_t QueueSprite(register int16_t x, int16_t y, int16_t num);
int16_t QueueXorSprite(register int16_t x, int16_t y, int16_t num);
void QueueSpriteAt(int16_t x, int16_t y, int16_t num);

/* game_intro.c */
void CompileShape(const uint8_t *source, int16_t width, int16_t height, void *shape);
void InitScaler(void);
void DrawScaled(unsigned x, unsigned y, unsigned scale, void *shape);
void Intro(void);

/* idlib.c */
void CalibrateJoy(int16_t joynum);
void printscan(int16_t sc);
void calibratekeys(void);
ControlStruct ControlKBD(void);
void ReadJoystick(int16_t joynum, int16_t *xcount, int16_t *ycount);
int JoyButton(void);
ControlStruct ControlJoystick(int16_t joynum);
ControlStruct ControlPlayer(int16_t player);
void ClearKeys(void);
void Ack(void);
uint32_t LoadFile(char *filename, void *buffer);
void SaveFile(char *filename, void *buffer, int32_t size);
void BloadinMM(char *filename, void **spot);
void BloadinRLEMM(char *filename, void **spot);
void BloadinHUFFMM(char *filename, void **spot);
int32_t Verify(char *filename);
void StopDrive(void);
void HuffExpandFile(const uint8_t *infile, uint8_t *outfile);
void HuffExpand(const uint8_t *source, uint8_t *dest, int32_t length, void *hufftable);
void RLEWExpand(uint16_t *source, uint16_t *dest);
void RLEBExpand(const uint8_t *source, uint8_t *dest);
void LoadPage(char *filename, unsigned dest);
void GenYlookup(void);
void SetScreenMode(grtype mode);
void DrawSprite(int16_t xcoord, int16_t ycoord, int16_t spritenum);
void EGASplitScreen(int16_t linenum);
void EGAVirtualScreen(int16_t width);
void SetDefaultColors(void);
void FadeIn(void);
void SetNormalPalette(void);
void FadeOut(void);
void DrawWindow(int16_t xl, int16_t yl, int16_t xh, int16_t yh);
void CenterWindow(int16_t width, int16_t height);
void CharBar(int16_t xl, int16_t yl, int16_t xh, int16_t yh, int16_t ch);
void ExpWin(int16_t width, int16_t height);
void ExpWinH(int16_t width, int16_t height);
void ExpWinV(int16_t width, int16_t height);
void DrawFrame(int16_t x1, int16_t y1, int16_t x2, int16_t y2, int16_t type);
int16_t Get(void);
void Print(const char *str);
void Printxy(int16_t x, int16_t y, char *string);
void PrintInt(int16_t val);
void PrintLong(int32_t val);
void PrintHexB(uint8_t value);
void PrintHex(uint16_t value);
void PrintBin(uint16_t value);
void PrintC(char *string);
uint16_t InputInt(void);
int16_t Input(char *string, int16_t max);
void PPrint(const char *str);
int16_t PGet(void);
int16_t PSize(const char *str);
void CPPrint(const char *str);
void PWrap(const char *str);
void PPrintInt(int16_t val);
void PPrintUnsigned(uint16_t val);
void PPrintLong(int32_t val);
int16_t PInput(char *string, int16_t max);
void PPrintHexB(uint8_t value);
void PPrintHex(uint16_t value);
void LoadCtrls(void);
void SaveCtrls(void);

/* idasm.c */
void StartupKbd(void);
void ShutdownKbd(void);
int NoBiosKey(int parm);
void InitRnd(int randomize);
int Rnd(int maxval);
void InitRndT(int randomize);
int RndT(void);
void WaitVBL(int number);

/* devmenu.c - engineering menu (enabled/disabled by DEV_MENU_ENABLED there) */
int devmenu_enabled(void);
void devmenu_request(void);
int devmenu_take_request(void);
void devmenu_run(void);
int devmenu_invincible(void);
int devmenu_infinite_lives(void);
int devmenu_high_jump(void);
int devmenu_jump_time(void);
int devmenu_jump_speed(void);
int devmenu_infinite_ammo(void);
int devmenu_has_level_jump(void);
int devmenu_take_level_jump(int16_t *level_out);

/* helpers */
static inline uint16_t rd16(const void *p) {
    const uint8_t *b = (const uint8_t *)p;
    return (uint16_t)(b[0] | ((uint16_t)b[1] << 8));
}
static inline uint32_t rd32(const void *p) {
    const uint8_t *b = (const uint8_t *)p;
    return (uint32_t)b[0] | ((uint32_t)b[1] << 8) | ((uint32_t)b[2] << 16) | ((uint32_t)b[3] << 24);
}
static inline void wr16(void *p, uint16_t v) {
    uint8_t *b = (uint8_t *)p;
    b[0] = (uint8_t)(v & 0xff);
    b[1] = (uint8_t)(v >> 8);
}

#endif
