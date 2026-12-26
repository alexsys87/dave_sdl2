/* target: MAIN */
/* opts: -ms -a -O -G -Z -k- -K -y */
/*
 * DD2MAIN.C: the main file of Dangerous Dave in the Haunted Mansion: the help and status
 * windows, the function keys, loading, the object list and its movement code, the game
 * loop, game over and the high scores.
 *
 * name: the file name is descriptive (Hovertank 3-D has HOVMAIN.C); so are most function
 * and variable names. Code _TEXT 0239-2572, _DATA DS:00AA-0743, _BSS DS:4AB0-908B.
 */








#include "dd2.h"
#include "gamepad.h"
#include <math.h>

//
// _BSS (DS:4AB0-908B), in address order: see DD2DEF.H
//
int16_t	kbdstarted;
uint16_t	originxmax;
uint16_t	originymax;
int16_t	soundstarted;
uint16_t	originxmin;
uint16_t	originymin;
int16_t	godmode;
int32_t	grplanesize;
byte	*northwall;
byte	*southwall;
int16_t	joystickok;
int16_t	loadedlevel;
uint16_t	playerxmax;
uint16_t	playerymax;
uint16_t	playerxmin;
uint16_t	playerymin;
int16_t	numpicm;
char	chunkneeded[5];
uint16_t	titletics;
int16_t	numpics;
char	spriteneeded[800];
int16_t	noendscreen;
uint16_t	*tinf;
int32_t	unused4E02;
uint16_t	introdest;
byte	*eastwall;
grheadtype *grhead;
byte	*westwall;
uint16_t	titletime;
uint16_t	introheight;
int16_t	introshape;
uint16_t	introplanesize;
int16_t	numtile8;
uint16_t	introwidth;
int16_t	numsprites;
byte	*animtile;
char	tileneeded[1024];
int16_t	needsprites[10];
char	*tilenames;
byte	*intile;
int16_t	debugok;
int16_t	handle;
objtype	objlist[MAXOBJECTS];
ControlStruct	c;
int16_t	lastdir;
int16_t	jumpheld;
int16_t	unused8BEC;
objtype	*new;
objtype	*check;
int32_t	savetime;
int16_t	fireready;
int16_t	lives;
int16_t	lastobjindex;
objtype	*lastobj;
objtype	*ob;
int32_t	unused8C00;
objtype	obj;
int16_t	fadein;
int32_t	unused8C60;
int16_t	resetgame;
int16_t	singlestep;
int16_t	playstate;
int32_t	nextextra;
int32_t	lasttimecount;
int16_t	unused8C72;
int16_t	originxtile;
int16_t	unused8C76;
int16_t	upxl[3];
int16_t	upxh[3];
int16_t	upyl[3];
int16_t	upyh[3];
int16_t	statuscount;
int16_t	oldxtile;
int16_t	oldytile;
int16_t	page;
int16_t	originytile;
uint16_t	tics;
uint16_t	bufferofs;
uint16_t	statusofs;
updatetype	updatelist[2][50];
int32_t	unused9088;

extern int16_t shells;
static int32_t play_frame_limit = 0;
static int32_t play_frame_delay_ms = 0;

void	GivePoints (uint16_t x, uint16_t y, int16_t type);
void	InitRefresh (void);
uint16_t MMUnusedMemory (void);
uint16_t MMTotalFree (void);
void	PPrintUnsigned (uint16_t value);
void	Ack (void);
void	SetNormalPalette (void);

extern char		keydown[128];
extern char		str[80];
extern uint8_t *maphead_asset;
extern uint8_t *endscreen_asset;
extern uint8_t *font_data;
extern uint8_t *sounds_data;
extern uint8_t *egahead_data;
extern uint8_t *egagraph_asset;
extern const uint8_t *asset_get (const char *name, size_t *size);

uint16_t totalmem = 64000;
uint16_t MMUnusedMemory (void) { return 60000; }
uint16_t MMTotalFree (void) { return 64000; }

void	SpriteTest (void);
void	ScanInfoPlane (void);



/*
=================
=
= HelpScreen
=
=================
*/

void HelpScreen (void)
{
	CenterWindow (30,22);
	CPPrint ("Dangerous Dave Commands\n");
	CPPrint ("-----------------------\n\n");
	PPrint ("F2  : Sound on / off\n");
	PPrint ("F3  : Keyboard remap\n");
	PPrint ("F4  : Gamepad info\n");
	PPrint ("F5  : Reset game\n");
	PPrint ("ESC : Quit\n");
	PPrint ("TAB : Status window\n\n");
	PPrint ("CTRL: Button 1 (jump)\n");
	PPrint ("  DOWN + CTRL : Drop down\n");
	PPrint ("ALT : Button 2 (fire)\n");
	PPrint ("UP / DOWN : Aim gun\n");
	PPrint ("LEFT / RIGHT : move\n");
	PPrint ("PAD : D-pad/stick = move+aim\n");
	PPrint ("PAD : A jump/OK, B/X fire\n");
	PPrint ("PAD : Start = OK, Back = No\n");
	CPPrint ("");
	PGet ();
}


/*
=================
=
= MemoryScreen
=
=================
*/

void MemoryScreen (void)
{
	CenterWindow (16,7);
	CPPrint ("Memory Usage\n");
	CPPrint ("------------");
	PPrint ("\nTotal     :");
	PPrintUnsigned (totalmem>>6);
	PPrint ("k\nFree      :");
	PPrintUnsigned (MMUnusedMemory()>>6);
	PPrint ("k\nWith purge:");
	PPrintUnsigned (MMTotalFree()>>6);
	PPrint ("k\n");
	CPPrint ("");
	PGet ();
}


/*
=================
=
= DebugKeys
=
=================
*/


void DebugKeys (void)
{
	if (keydown[0x22])		// G
	{
		ExpWin (12,1);
		if (godmode)
			CPPrint ("God mode off");
		else
			CPPrint ("God mode on");
		Ack ();
		godmode ^= 1;
	}
	else if (keydown[0x32])		// M
		MemoryScreen ();
	else if (keydown[0x19])		// P
		Ack ();
	else if (keydown[0x1f])		// S
		singlestep = 1;
	else if (keydown[0x14])		// T
	{
		SpriteTest ();
		InitRefresh ();
	}
	else if (keydown[0x11] && debugok)	// W
	{
		ExpWin (24,1);
		PPrint ("Warp to which level(1-8):");
		ch = PGet ();
		if (ch >= '1' && ch <= '8')
		{
			level = ch-'1';
			playstate = ex_completed;
		}
		InitRefresh ();
	}
	else if (keydown[0x21] && debugok)	// F
		GivePoints (objlist[0].x,objlist[0].y,5);
}


/*
=================
=
= CheckKeys
=
= The function keys; true if a window was shown
=
=================
*/


int16_t CheckKeys (void)
{
	int16_t n;
	register int16_t x,i;

	if (!NBKscan)
		return 0;

	switch (NBKscan&0x7f)
	{
	case 0x3b:			// F1
		ClearKeys ();
		HelpScreen ();
		break;

	case 0x3c:			// F2
		ClearKeys ();
		ExpWin (13,1);
		PPrint ("Sound (Y/N)?");
		ch = toupper(PGet());
		if (ch == 'N')
			soundmode = 0;
		else if (ch == 'Y')
			soundmode = 1;
		break;

	case 0x3d:			// F3
		ClearKeys ();
		calibratekeys ();
		break;

	case 0x3e:			// F4
		ClearKeys ();
		CalibrateJoy (1);
		break;

	case 0x3f:			// F5
		ClearKeys ();
		ExpWin (18,1);
		PPrint ("RESET GAME (Y/N)?");
		ch = toupper(PGet());
		if (ch == 'Y')
			resetgame = 1;
		break;

	case 0x58:			// F12
		DebugKeys ();
		break;

	case 1:				// ESC
		ClearKeys ();
		ExpWin (12,1);
		PPrint ("QUIT (Y/N)?");
		ch = toupper(PGet());
		if (ch == 'Y')
			Quit ("");
		break;

	case 0xf:			// TAB
		if (!debugok)
			return 0;
		ClearKeys ();
		ExpWin (14,14);
		py += 4;
		CPPrint ("Score\n");
		snprintf (str, sizeof(str), "%ld", (long)score);
		CPPrint (str);
		PPrint ("\n\n");
		CPPrint ("High Score\n");
		snprintf (str, sizeof(str), "%ld", (long)highscore);
		CPPrint (str);
		PPrint ("\n\n");
		CPPrint ("Daves\n");
		n = lives;
		if (n > 8)
			n = 8;
		x = 0xa4-n*8;
		for (i=1;i<n;i++,x+=16)
			DrawSprite (x,py,1);
		Ack ();
		break;

	default:
		return 0;
	}

	ClearKeys ();
	InitRefresh ();
	return 1;
}


/*
=================
=
= Quit
=
=================
*/


void Quit (char *error)
{
	if (!*error)
		SaveCtrls ();
	else
		fprintf (stderr, "%s\n", error);
	if (kbdstarted)
		ShutdownKbd ();
	if (soundstarted)
		ShutdownSound ();
	platform_shutdown ();
	exit (0);
}


/*
=================
=
= DiskError
=
= The harderr handler
=
=================
*/

int16_t DiskError (int16_t errval, int16_t ax, int16_t bp, int16_t si)
{
	(void)errval; (void)ax; (void)bp; (void)si;
	return 2;
}


/*
=================
=
= SetupTileInfo
=
=================
*/


void SetupTileInfo (void)
{
	tinf = (uint16_t *)maphead_asset;
	northwall = (byte *)tinf + tinf[2];
	southwall = (byte *)tinf + tinf[3];
	eastwall = (byte *)tinf + tinf[4];
	westwall = (byte *)tinf + tinf[5];
	animtile = (byte *)tinf + tinf[6];
	intile = (byte *)tinf + tinf[7];
	tilenames = (char *)tinf + tinf[8];
}


/*
=================
=
= PatchPointers
=
=================
*/

void PatchPointers (void)
{
	register int16_t i;

	levelheader = (LevelDef *)levelseg;
	for (i=0;i<levelheader->planes;i++)
		mapplane[i] = (uint16_t *)((byte *)levelheader+levelheader->planesize*i+32);
}


/*
=============================================================================

				GRAPHICS LOADING

=============================================================================
*/

extern int32_t picoffset;
extern uint8_t *spritesegs[870];
extern spritetype *spritetable;
extern spritetype image;
extern uint16_t originxglobal;
extern uint8_t *picsegs[4];
extern uint8_t *tilesegs[1024];


int16_t	chunkfirst[10] = {0,85,103,121,130,148,156,162,174,187};
int16_t	chunklast[10] = {84,102,120,129,147,155,161,173,186,198};

void LoadSpriteChunk (int16_t chunk);


void InitGraphics (void)
{
	int16_t i,shape;
	size_t tiles_size = 0;
	const uint8_t *tiles_data;

	grhead = (grheadtype *)egahead_data;
	numtile8 = grhead->tile8count;
	numpics = grhead->piccount;
	numpicm = grhead->picmcount;
	numsprites = grhead->spritecount;
	picoffset = (int32_t)(uint16_t)grhead->picbase;
	grplanesize = grhead->planesize;
	pictable = (pictype *)(egahead_data + grhead->pictableofs);
	spritetable = (spritetype *)(egahead_data + grhead->spritetableofs);

	for (shape=0;shape<numsprites*4;shape++)
	{
		spritetable[shape].planesize = (uint16_t)(spritetable[shape].width*spritetable[shape].height);
	}

	picsegs[0] = egagraph_asset;
	picsegs[1] = picsegs[0] + grplanesize;
	picsegs[2] = picsegs[1] + grplanesize;
	picsegs[3] = picsegs[2] + grplanesize;

	memset (spriteneeded,0,sizeof(spriteneeded));
	for (i=chunkfirst[0]*4;i<=chunklast[0]*4;i+=4)
	{
		spriteneeded[i] = 1;
		spriteneeded[i+1] = 1;
	}
	LoadSpriteChunk (0);

	tiles_data = asset_get("EGATILES.DD2", &tiles_size);
	if (!tiles_data) Quit ("Unable to open tile file!");
	for (i=0;i<1024;i++) tilesegs[i] = NULL;
	for (i=0;i<1024 && (size_t)(i+1)*128 <= tiles_size;i++)
		tilesegs[i] = (uint8_t *)(tiles_data + (size_t)i*128);
}


/*
=================
=
= CacheTiles
=
= Tiles are embedded and always available; nothing to cache.
=
=================
*/

void CacheTiles (void)
{
}


/*
=================
=
= LoadSpriteChunk
=
= Loads one file of sprites and makes the shifted copies the level needs: each sprite has
= four shapes, the odd ones drawn from the one before, a pixel over
=
=================
*/

int16_t	chunkfirst2[10] = {0,85,121,174,187,0,0,0,0,0};	// DS:00D2: sprite numbers in each file
int16_t	chunklast2[10] = {84,120,173,186,198,0,0,0,0,0};	// DS:00E6

void LoadSpriteChunk (int16_t chunk)
{
	int16_t s,plane,shape;
	uint16_t srcofs,planesize;
	int16_t planeofs[5];
	int16_t lines,width,height;
	char *name = NULL;
	uint8_t *buf = NULL;
	uint16_t chunksize;

	switch (chunk)
	{
	case 0: name = "S_DAVE.DD2"; break;
	case 1: name = "S_CHUNK1.DD2"; break;
	case 2: name = "S_CHUNK2.DD2"; break;
	case 3: name = "S_FRANK.DD2"; break;
	case 4: name = "S_MASTER.DD2"; break;
	}
	if (!name) return;

	BloadinHUFFMM (name,(void **)&buf);
	chunksize = rd16(buf);
	for (s=0;s<5;s++) planeofs[s] = (int16_t)(chunksize * s + 2);

	srcofs = 0;
	for (s=chunkfirst2[chunk];s<=chunklast2[chunk];s++)
	{
		shape = (int16_t)(s*4);
		planesize = spritetable[shape].planesize;
		if (spriteneeded[shape] && !spritesegs[shape])
		{
			spritesegs[shape] = (uint8_t *)malloc((size_t)planesize*5+16);
			for (plane=0;plane<5;plane++)
				memcpy(spritesegs[shape]+plane*planesize,
					buf+planeofs[plane]+srcofs,planesize);
		}
		srcofs += spritetable[s*4].planesize;

		shape++;
		if (spriteneeded[shape] && !spritesegs[shape])
		{
			uint8_t *src = spritesegs[shape-1];
			uint8_t *dst;
			int16_t dx;
			planesize = spritetable[shape].planesize;
			spritesegs[shape] = (uint8_t *)malloc((size_t)planesize*5+16);
			dst = spritesegs[shape];
			lines = spritetable[shape].height;
			width = spritetable[shape-1].width;
			height = lines;
			lines = (int16_t)(lines*5);
			{
				uint8_t mask = 0;
				for (dx=lines;dx>0;dx--)
				{
					int pass;
					if (dx == height) mask = 0xff;
					memcpy(dst, src, (size_t)width);
					dst[width] = mask;
					src += width;
					for (pass=0;pass<4;pass++)
					{
						uint8_t cf = (uint8_t)(mask & 1);
						int j;
						for (j=0;j<=width;j++)
						{
							uint8_t v = dst[j];
							dst[j] = (uint8_t)((v >> 1) | (cf << 7));
							cf = (uint8_t)(v & 1);
						}
					}
					dst += width + 1;
				}
			}
		}
	}

	free (buf);
}


/*
=================
=
= SpriteTest
=
= Debug key T: shows each loaded sprite shape, arrows to step
=
=================
*/

void SpriteTest (void)
{
	int16_t y,step,w,h,dest;
	uint8_t *seg;
	register int16_t i,x;

	SetDefaultColors ();
	CenterWindow (30,20);
	CPPrint ("Sprite Test\n\n");
	y = py;
	x = (px+64)&0x1f8;
	PPrint ("Sprite:\nWidth:\nHeight:\nSource:");
	i = -1;
	step = 1;
	do
	{
		do
		{
			i += step;
			if (i >= numsprites*4)
				i = 0;
			else if (i < 0)
				i = numsprites*4-1;
		} while (!spritesegs[i]);

		w = spritetable[i].width;
		h = spritetable[i].height;
		seg = spritesegs[i];
		dest = screenofs+y*linewidth+x/8+6;

		px = x;
		py = y;
		PPrintUnsigned (i);
		PPrint ("\n");
		px = x;
		PPrintUnsigned (w);
		PPrint ("\n");
		px = x;
		PPrintUnsigned (h);
		PPrint ("\n");
		px = x;
		PPrintUnsigned ((uint16_t)(uintptr_t)seg);
		DrawSpriteT (w,h,seg,dest,spritetable[i].planesize);
		PGet ();
		Bar (x/8,y,8,40,0xff);
		Bar (x/8+6,y,w,h,0xff);

		switch (NBKscan)
		{
		case 0x48:
		case 0x4b:
			step = -1;
			break;
		case 0x4d:
		case 0x50:
			step = 1;
			break;
		}
	} while (NBKscan != 1);
}


void LoadNeededChunks (void)
{
	register int16_t i;

	for (i=0;i<5;i++)
		if (chunkneeded[i])
			LoadSpriteChunk (i);
}


/*
=============================================================================

				LEVELS

=============================================================================
*/

void	RLEWExpand (uint16_t *source, uint16_t *dest);


int16_t	chunkof[10] = {0,1,1,2,2,2,2,2,3,4};	// DS:00FA: which file each sprite set is in


/*
=================
=
= LoadLevel
=
=================
*/

void LoadLevel (void)
{
	const uint8_t *raw;
	size_t rawsize;
	uint32_t bytes;
	int16_t i, set, shape, k;
	uint16_t *p, *end;
	char name[30];

	EGAplane (0);
	snprintf (name, sizeof(name), "LEVEL%02d.DD2", (int)level);
	raw = asset_get (name, &rawsize);
	if (!raw)
	{
		fprintf (stderr, "Missing level asset: %s\n", name);
		Quit ("Can't find level file!");
		return;
	}
	bytes = rd32(raw);
	free (levelseg);
	levelseg = (uint8_t *)malloc ((size_t)bytes + 32);
	if (!levelseg) Quit ("Out of memory!");
	RLEWExpand ((uint16_t *)raw, (uint16_t *)levelseg);

	levelheader = (LevelDef *)levelseg;
	for (i=0;i<levelheader->planes;i++)
		mapplane[i] = (uint16_t *)(levelseg + levelheader->planesize*i + 32);
	mapwwide = levelheader->width;
	mapheight = levelheader->height;
	mapbwide = (int16_t)(mapwwide*2);

	originxmin = originymin = playerxmin = playerymin = 0x200;
	originxmax = (uint16_t)((mapwwide-22)<<8);
	originymax = (uint16_t)((mapheight-15)<<8);
	playerxmax = (uint16_t)((mapwwide-2)<<8);
	playerymax = (uint16_t)(((mapheight-2)<<8)-0x80);

	if (level == loadedlevel)
		ScanInfoPlane ();
	else
	{
		memset (tileneeded,0,sizeof(tileneeded));
		p = mapplane[0];
		end = mapplane[0]+mapwwide*mapheight;
		while (p != end)
		{
			uint16_t v = *p++;
			if (v < 1024) tileneeded[v] = 1;
		}

		ScanInfoPlane ();
		memset (spriteneeded,0,sizeof(spriteneeded));
		memset (chunkneeded,0,sizeof(chunkneeded));
		for (set=1;set<10;set++)
		{
			if (needsprites[set])
			{
				for (shape=chunkfirst[set]*4;shape<=chunklast[set]*4;shape+=4)
				{
					for (k=0;k<2;k++)
					{
						int16_t sh = (int16_t)(shape+k);
						if (sh < 800 && !spritesegs[sh])
						{
							spriteneeded[sh] = 1;
							chunkneeded[chunkof[set]] = 1;
						}
					}
				}
			}
		}
		CacheTiles ();
		LoadNeededChunks ();
	}
}


/*
=================
=
= WinGame
=
=================
*/

void WinGame (void)
{
	DrawPic (7,8,40);
	WaitVBL (180);
	ExpWin (28,5);
	CPPrint ("Congratulations!\n");
	CPPrint ("You have freed Delbert from\n");
	CPPrint ("the wicked grasp of\n");
	CPPrint ("Silas' Master!\n");
	ClearKeys ();
	Ack ();
	ExpWin (28,5);
	CPPrint ("Delbert mentions that\n");
	CPPrint ("he  was thinking of going\n");
	CPPrint ("with his friends to \n");
	CPPrint ("Booger Hollow, where\n");
	ClearKeys ();
	Ack ();
	ExpWin (28,5);
	py += 9;
	CPPrint ("old Man Clinton's ghost is\n");
	CPPrint ("rumored to haunt his shack...");
	ClearKeys ();
	Ack ();
	ExpWin (28,5);
	py += 4;
	CPPrint ("You thwack Delbert solidly\n");
	CPPrint ("on the head and hope he\n");
	CPPrint ("comes to his senses.");
	ClearKeys ();
	Ack ();
	ExpWin (28,5);
	py += 14;
	CPPrint ("You win!");
	ClearKeys ();
	Ack ();
}


/*
=================
=
= the title screen's timer: int8hook counts twentieths of seconds
=
=================
*/


void TitleTimer (void)
{
	if (++titletics >= 20)
	{
		titletics = 0;
		titletime++;
		EGAplane (0);
	}
}


void WaitTitle (void)
{
	GamepadEdge edge;
	GamepadState pressed;

	/* A button held when the wait starts does not skip it: only a fresh press does. */
	gamepad_edge_reset (&edge);
	while (titletime < 20 && !devmenu_has_level_jump())
	{
		platform_update ();
		if (NBKscan & 0x80)
		{
			ClearKeys ();
			break;
		}
		gamepad_poll_pressed (&edge, &pressed);
		if (pressed.a || pressed.b || pressed.start || pressed.select ||
		    pressed.up || pressed.down || pressed.left || pressed.right)
		{
			ClearKeys ();
			break;
		}
		platform_sleep_ms (1);
	}
	int8hook = 0;
}


/*
=================
=
= LevelIntro
=
= The map of the mansion (PROGPIC.DD2) with Dave standing at the level's place
=
=================
*/

void	FadeIn (void);
void	PPrintLong (int32_t value);

int16_t	levelx[9] = {0,0x14,0x96,0xb6,0xe2,0xf4,0x122,0x46,0x3e};	// DS:010E: where Dave stands
int16_t	levely[9] = {0,0x50,0x16,0x65,0x50,0x50,0x60,0x6a,0x92};	// DS:0120


void LevelIntro (void)
{
	uint16_t x;
	int16_t shape,sprite,width,height,lx,n;
	register int16_t plane,y;

	if (!progpic)
	{
		BloadinHUFFMM ("PROGPIC.DD2",(void **)&progpic);
		StopDrive ();
	}
	CRTCstart (0);

	width = rd16 ((const uint8_t *)progpic + 4);
	height = rd16 ((const uint8_t *)progpic + 6);
	{
		uint8_t *pic = (uint8_t *)progpic + 8;
		int x;
		for (plane=0;plane<4;plane++)
		{
			for (y=0;y<height;y++)
			{
				uint16_t d = (uint16_t)((uint32_t)y*linewidth);
				const uint8_t *s = pic + (uint32_t)width*y;
				for (x=0;x<width;x++)
					ega_planes[plane][(uint16_t)(d+x)] = s[x];
			}
			pic += (uint32_t)width*height;
		}
	}

	SetScreen (0,0);
	screenofs = 0;
	pxl = 0;
	pxh = 320;
	py = 5;
	DrawWindow (0,0,10,3);
	py += 3;
	switch (level)
	{
	case 1:
		CPPrint ("LEVEL 1\n");
		break;
	case 2:
		CPPrint ("LEVEL 2\n");
		break;
	case 3:
		CPPrint ("LEVEL 3\n");
		break;
	case 4:
		CPPrint ("LEVEL 4\n");
		break;
	case 5:
		CPPrint ("LEVEL 5\n");
		break;
	case 6:
		CPPrint ("LEVEL 6\n");
		break;
	case 7:
		CPPrint ("LEVEL 7\n");
		break;
	case 8:
		CPPrint ("LEVEL 8\n");
		break;
	}

	py = 0xa5;
	lx = 0x2c;
	n = lives;
	if (n > 8)
		n = 8;
	for (plane=1;plane<n;plane++,lx+=16)
		DrawSprite (lx,py,1);
	px = 0xf4;
	py = 0xa6;
	PPrintLong (score);
	px = 0xf4;
	py = 0xb9;
	PPrintLong (highscore);
	FadeIn ();
	ClearKeys ();

	sprite = 0x43;
	x = levelx[level];
	introshape = shape = sprite*4+((x&7)>>2);
	image = spritetable[shape];
	x = ((x+0x40)>>3)-8;
	introwidth = image.width;
	introheight = image.height;
	introdest = levely[level]*linewidth+x+screenofs;
	introplanesize = image.planesize;
	titletics = titletime = 0;
	DrawSpriteT (introwidth,introheight,spritesegs[introshape+(titletime&1)*4],introdest,
		introplanesize);
	int8hook = TitleTimer;
	if (level != loadedlevel)
	{
		DrawWindow (0,5,10,8);
		py += 3;
		CPPrint ("LOADING\n");
	}
}


/*
=================
=
= title
=
=================
*/

void	FadeOut (void);
void	GameLoop (void);

void DrawTitle (void)
{
	LoadPage ("TITLE1.DD2",0);
	LoadPage ("TITLE2.DD2",40);
	EGAWRITEMODE(0);
	EGAWRITEMODE(1);
	EGAMAPMASK(15);
	CopyEGA (80,200,0,0x4000);
}


void TitleLoop (void)
{
	ControlStruct k;
	GamepadEdge edge;
	GamepadState pressed;
	register int16_t i;

	noendscreen = 0;
	FadeOut ();
	SetLineWidth (80);
	SetScreen (0,0);
	screenofs = 0;
	StopDrive ();
	DrawTitle ();
	FadeIn ();

	if (devmenu_has_level_jump())
	{
		ClearKeys ();
		PlaySound (LEVELSTARTSND);
		GameLoop ();
		return;
	}

	i = originxglobal = 0;
	/* A pad button held before the title appears does not start the game: fresh press only. */
	gamepad_edge_reset (&edge);
	do
	{
		if (i > 200 && i <= 280)
			originxglobal += 4;
		if (i > 400 && i <= 480)
			originxglobal -= 4;
		if (i > 480)
			i = 0;
		SetScreen (originxglobal>>3,originxglobal&7);
		i++;
		screenofs = originxglobal>>3;
		if (CheckKeys ())
		{
			EGAWRITEMODE(1);
			EGAMAPMASK(15);
			CopyEGA (80,200,0x4000,0);
		}
		k = ControlKBD ();
		gamepad_poll_pressed (&edge, &pressed);
		if (devmenu_has_level_jump ())
			break;
	} while (!(k.button1 || keydown[0x39] || pressed.a || pressed.start));

	ClearKeys ();
	PlaySound (LEVELSTARTSND);
	GameLoop ();
}


/*
=================
=
= main
=
=================
*/

static void load_embedded_assets (void)
{
	size_t sz;
	maphead_asset = (uint8_t *)asset_get ("MAPHEAD", &sz);
	font_data = (uint8_t *)asset_get ("FONT", &sz);
	endscreen_asset = (uint8_t *)asset_get ("ENDSCRN", &sz);
	{
		const uint8_t *raw = asset_get ("EGAHEAD", &sz);
		egahead_data = (uint8_t *)malloc (sz ? sz : 1);
		if (raw && egahead_data) memcpy (egahead_data, raw, sz);
	}
	egagraph_asset = (uint8_t *)asset_get ("EGAGRAPH", &sz);
	sounds_data = (uint8_t *)asset_get ("SOUNDS", &sz);
	if (!maphead_asset || !font_data || !egahead_data || !egagraph_asset || !sounds_data)
	{
		fprintf (stderr, "Embedded game data is missing!\n");
		exit (1);
	}
}


static void init_game_common (void)
{
	load_embedded_assets ();
	sound_data = sounds_data;
	platform_set_sounds (sounds_data);
	fontseg = (fontstruct *)font_data;
	grmode = EGAgr;
	videocard = VGAcard;
	SetupTileInfo ();
	SetScreenMode (grmode);
	SetLineWidth (64);
	InitGraphics ();
	timerspeed = 0x2147;
	StartupSound ();
	soundstarted = 1;
	StartupKbd ();
	kbdstarted = 1;
	InitRndT (1);
	InitRnd (1);
	LoadCtrls ();
	playermode[1] = keyboard;
	screencenterx = 19;
	screencentery = 11;
	timecount = lasttimecount = 0;
}


static int run_smoke_test (void)
{
	int i, p;
	uint32_t nonzero = 0;

	init_game_common ();
	level = 1;
	loadedlevel = -1;
	levelseg = NULL;
	progpic = NULL;
	memset (objlist, 0, sizeof(objlist));
	lastobjindex = 1;
	page = 0;
	bufferofs = 0;
	statuscount = 0;
	memset (updatelist, 0, sizeof(updatelist));
	LoadLevel ();
	CenterScreen ();
	InitRefresh ();
	for (i = 0; i < 4; i++) RefreshScreen ();
	for (p = 0; p < 4; p++)
		for (i = 0; i < 65536; i++) nonzero += ega_planes[p][i] != 0;
	{ const char *ppm = getenv ("DAVE_SMOKE_PPM"); if (ppm) ega_write_ppm (ppm); }
	printf ("smoke: %u non-zero plane bytes\n", nonzero);
	if (nonzero < 1000)
	{
		printf ("SMOKE FAILED\n");
		return 1;
	}
	printf ("SMOKE OK\n");
	return 0;
}


static int run_capture_title (const char *outpath)
{
	init_game_common ();
	level = 1;
	loadedlevel = -1;
	levelseg = NULL;
	progpic = NULL;
	noendscreen = 0;
	lives = 4;
	score = highscore = 0;
	page = 0;
	bufferofs = 0;
	screenofs = 0;
	int8hook = 0;
	SetLineWidth (80);
	SetScreen (0, 0);
	screenofs = 0;
	ega_set_palette_step (3);
	DrawTitle ();
	SetScreen (0, 0);
	ega_write_ppm (outpath ? outpath : "title.ppm");
	int8hook = 0;
	printf ("capture-title\n");
	return 0;
}


static int run_capture_pic (int picnum, const char *outpath)
{
	init_game_common ();
	ega_set_palette_step (3);
	memset (ega_planes, 0, sizeof(ega_planes));
	screenofs = 0;
	DrawPic ((int16_t)((40 - pictable[picnum].width) / 2),
	         (int16_t)((200 - pictable[picnum].height) / 2), (int16_t)picnum);
	ega_write_ppm (outpath ? outpath : "pic.ppm");
	int8hook = 0;
	printf ("capture-pic: pic=%d\n", picnum);
	return 0;
}


static int run_capture_map (int lvl, const char *outpath)
{
	init_game_common ();
	level = (int16_t)lvl;
	loadedlevel = -1;
	levelseg = NULL;
	progpic = NULL;
	noendscreen = 0;
	lives = 4;
	score = highscore = 0;
	timecount = lasttimecount = 0;
	page = 0;
	bufferofs = 0;
	int8hook = 0;
	LevelIntro ();
	ega_write_ppm (outpath ? outpath : "map.ppm");
	int8hook = 0;
	printf ("capture-map: level=%d\n", lvl);
	return 0;
}


static int run_capture (int frames, const char *input, const char *outpath)
{
	int k;
	init_game_common ();
	level = 1;
	if (input && !strncmp(input, "level", 5)) level = (int16_t)atoi(input + 5);
	loadedlevel = -1;
	levelseg = NULL;
	progpic = NULL;
	noendscreen = 1;
	lastobjindex = 1;
	timecount = lasttimecount = tics = 0;
	playstate = ex_playing;
	memset (objlist, 0, sizeof(objlist));
	page = 0;
	bufferofs = 0;
	int8hook = 0;
	LoadLevel ();
	loadedlevel = level;
	StopDrive ();
	ega_set_palette_step (3);
	CenterScreen ();
	fadein = 1;
	shells = 8;
	debugok = 1;
	if (input && !strcmp(input, "right")) keydown[0x4d] = 1;
	if (input && !strcmp(input, "left")) keydown[0x4b] = 1;
	if (input && !strcmp(input, "jump")) keydown[0x1d] = 1;
	if (input && !strcmp(input, "fire")) keydown[0x38] = 1;
	play_frame_limit = frames > 0 ? frames : 30;
	play_frame_delay_ms = 15;
	PlayLoop ();
	for (k = 0; k < 2; k++) { if (play_frame_delay_ms > 0) platform_update (); }
	ega_write_ppm (outpath ? outpath : "capture.ppm");
	printf ("capture: level=%d frames=%d state=%d x=%d y=%d\n",
	        (int)level, frames, (int)playstate, (int)objlist[0].x, (int)objlist[0].y);
	return 0;
}


int main (int argc, char **argv)
{
	int smoke = (argc > 1 && strcmp (argv[1], "--smoke-test") == 0);
	if (!platform_init (smoke))
		return 1;
	if (smoke)
	{
		int rc = run_smoke_test ();
		platform_shutdown ();
		return rc;
	}

	printf ("Dangerous Dave in the Haunted Mansion\n");
	init_game_common ();

	if (argc > 1 && !strcmp (argv[1], "--capture-title"))
	{
		int rc = run_capture_title (argc > 2 ? argv[2] : "title.ppm");
		platform_shutdown ();
		return rc;
	}

	if (argc > 1 && !strcmp (argv[1], "--capture-pic"))
	{
		int rc = run_capture_pic (argc > 2 ? atoi (argv[2]) : 40,
		                          argc > 3 ? argv[3] : "pic.ppm");
		platform_shutdown ();
		return rc;
	}

	if (argc > 1 && !strcmp (argv[1], "--capture-map"))
	{
		int rc = run_capture_map (argc > 2 ? atoi (argv[2]) : 1,
		                          argc > 3 ? argv[3] : "map.ppm");
		platform_shutdown ();
		return rc;
	}

	if (argc > 1 && !strcmp (argv[1], "--capture"))
	{
		int rc = run_capture (argc > 2 ? atoi (argv[2]) : 30,
		                      argc > 3 ? argv[3] : "",
		                      argc > 4 ? argv[4] : "capture.ppm");
		platform_shutdown ();
		return rc;
	}

	if (argc > 1 && !strcmp (argv[1], "/LEVEL"))
	{
		FadeOut ();
		LoadFile ("TEDLEVEL.DD2", (char *)&level);
		noendscreen = 1;
		level--;
		GameLoop ();
		Quit ("Exiting to ted...");
	}

	if (!(argc > 1 && !strcmp (argv[1], "--skip-intro")))
	{
		if (!keydown[1])
			Intro ();
	}
	debugok = 0;
	if (devmenu_has_level_jump ())
	{
		ClearKeys ();
		GameLoop ();
	}
	for (;;)
		TitleLoop ();
	Quit ("");
	return 0;
}


void Dummy (void)
{
}


void BadReact (void)
{
	Quit ("BadReact called!");
}


/*
=============================================================================

				OBJECTS

=============================================================================
*/


extern uint16_t	originyglobal;
void	ScrollOrigin (void);
void	MoveObj (void);


objtype *GetNewObj (void)
{
	register int16_t i;

	for (i=1,new=&objlist[1];new->obclass && i<lastobjindex;i++,new++)
	;
	if (i >= lastobjindex)
	{
		lastobjindex++;
		if (lastobjindex >= MAXOBJECTS)
			Quit ("Object list overflow!");
	}
	memset (new,0,sizeof(objtype));
	new->react = BadReact;
	return new;
}


void SpawnNewObj (int16_t obclass, uint16_t x, uint16_t y, int16_t xdir, register statetype *state)
{
	int16_t shape;

	GetNewObj ();
	new->obclass = obclass;
	new->x = x;
	new->y = y;
	new->xdir = xdir;
	new->state = state;
	if (new->xdir > 0)
		new->shapenum = state->rightshapenum;
	else
		new->shapenum = state->leftshapenum;
	new->react = state->react;
	new->ticcount = 0;

	shape = new->shapenum*4+((new->x>>5)&3);
	image = spritetable[shape];
	new->left = new->x+image.xl+image.xofs;
	new->right = new->x+image.xh+image.xofs;
	new->top = new->y+image.yl+image.yofs;
	new->bottom = new->y+image.yh+image.yofs;
	new->tileleft = new->oldtileleft = new->left>>8;
	new->tileright = new->oldtileright = new->right>>8;
	new->tiletop = new->oldtiletop = new->top>>8;
	new->tilebottom = new->oldtilebottom = new->bottom>>8;
}


int16_t CheckContact (register objtype *ob1, register objtype *ob2)
{
	if (!ob1->left || !ob2->left)
		return 0;
	if (ob1->right < ob2->left)
		return 0;
	if (ob1->bottom < ob2->top)
		return 0;
	if (ob1->left > ob2->right)
		return 0;
	if (ob1->top > ob2->bottom)
		return 0;
	return 1;
}


void CalcBounds (void)
{
	int16_t shape;

	shape = obj.shapenum*4+((obj.x>>6)&1);
	image = spritetable[shape];
	obj.left = obj.x+image.xl+image.xofs;
	obj.right = obj.x+image.xh+image.xofs;
	obj.top = obj.y+image.yl+image.yofs;
	obj.bottom = obj.y+image.yh+image.yofs;
	obj.tileleft = obj.left>>8;
	obj.tileright = obj.right>>8;
	obj.tiletop = obj.top>>8;
	obj.tilebottom = obj.bottom>>8;
}


void DoGravity (void)
{
	register uint16_t i;

	for (i=0;i<tics;i++)
	{
		obj.yspeed += 3;
		if (obj.yspeed > 80)
			obj.yspeed = 80;
		obj.ymove += obj.yspeed;
	}
}


void ClipToWalls (void)
{
	ClipXMove ();
	ClipYMove ();
}


void ClipYMove (void)
{
	int16_t y;
	register int16_t x,move;

	for (y=obj.oldtilebottom+1;y<=obj.tilebottom;y++)
		for (x=obj.tileleft;x<=obj.tileright;x++)
			if (northwall[mapplane[0][y*mapwwide+x]])
			{
				move = obj.bottom+1-(y<<8);
				obj.y -= move;
				obj.top -= move;
				obj.bottom -= move;
				obj.tilebottom--;
				obj.hitbottom = 1;
				goto ceiling;
			}

ceiling:
	for (y=obj.oldtiletop-1;y>=obj.tiletop;y--)
		for (x=obj.tileleft;x<=obj.tileright;x++)
			if (southwall[mapplane[0][y*mapwwide+x]])
			{
				move = ((y+1)<<8)-obj.top;
				obj.y += move;
				obj.top += move;
				obj.bottom += move;
				obj.tiletop++;
				obj.hittop = 1;
				return;
			}
}


void ClipXMove (void)
{
	int16_t move;
	register int16_t y,x;

	for (x=obj.oldtileright+1;x<=obj.tileright;x++)
		for (y=obj.tiletop;y<=obj.tilebottom;y++)
			if (westwall[mapplane[0][y*mapwwide+x]])
			{
				move = obj.right+1-(x<<8);
				obj.x -= move;
				obj.left -= move;
				obj.right -= move;
				obj.tileright = x-1;
				obj.hitright = 1;
				goto left;
			}

left:
	for (x=obj.oldtileleft-1;x>=obj.tileleft;x--)
		for (y=obj.tiletop;y<=obj.tilebottom;y++)
			if (eastwall[mapplane[0][y*mapwwide+x]])
			{
				move = ((x+1)<<8)-obj.left;
				obj.x += move;
				obj.left += move;
				obj.right += move;
				obj.tileleft = x+1;
				obj.hitleft = 1;
				return;
			}
}


void CheckGround (void)
{
	register int16_t x;

	if (obj.bottom & 1)
		for (x=obj.tileleft;x<=obj.tileright;x++)
			if (northwall[mapplane[0][(obj.tilebottom+1)*mapwwide+x]])
			{
				obj.hitbottom = 1;
				return;
			}
}


/*
=================
=
= ScrollScreen
=
= Keeps the player inside a box in the middle of the screen
=
=================
*/

void ScrollScreen (void)
{
	uint16_t y;
	register uint16_t move,x;

	x = objlist[0].x;
	y = objlist[0].y;

	if (originxglobal+0x900 > x)
	{
		move = originxglobal+0x900-x;
		if (originxglobal-originxmin < move)
			originxglobal = originxmin;
		else
			originxglobal -= move;
	}
	else if (originxglobal+0xb00 < x)
	{
		move = x-(originxglobal+0xb00);
		if (move+originxglobal > originxmax)
			originxglobal = originxmax;
		else
			originxglobal += move;
	}

	if (originyglobal+0x400 > y)
	{
		move = originyglobal+0x400-y;
		if (originyglobal-originymin < move)
			originyglobal = originymin;
		else
			originyglobal -= move;
	}
	else if (originyglobal+0x800 < y)
	{
		move = y-(originyglobal+0x800);
		if (move+originyglobal > originymax)
			originyglobal = originymax;
		else
			originyglobal += move;
	}

	ScrollOrigin ();
}


void CenterScreen (void)
{
	originxglobal = objlist[0].x-0xa00;
	originyglobal = objlist[0].y-0x700;
	if (originxglobal < originxmin || objlist[0].x < 0xa00)
		originxglobal = originxmin;
	if (originyglobal < originymin || objlist[0].y < 0x700)
		originyglobal = originymin;
	if (originxglobal > originxmax)
		originxglobal = originxmax;
	if (originyglobal > originymax)
		originyglobal = originymax;
	originxtile = (originxglobal>>8)&0xfe;
	originytile = (originyglobal>>8)&0xfe;
	InitRefresh ();
}


/*
=================
=
= ChangeState
=
=================
*/

void ChangeState (statetype *state)
{
	obj.state = state;
	obj.shapenum = obj.xdir > 0 ? obj.state->rightshapenum : obj.state->leftshapenum;
	if (obj.state->tictime < obj.ticcount)
		obj.ticcount = obj.state->tictime-1;
	obj.react = obj.state->react;
	obj.contact = obj.state->contact;
}


/*
=================
=
= DoActor
=
= Runs obj's state machine for this frame and moves it, then copies it back to its slot
=
=================
*/

void DoActor (void)
{
	statetype *oldstate;
	register int16_t changed;

	changed = 0;
	obj.hittop = obj.hitright = obj.hitbottom = obj.hitleft = 0;
	obj.ticcount = obj.ticcount+tics;

	if (obj.state->tictime <= obj.ticcount)
	{
		obj.ticcount -= obj.state->tictime;
		CalcBounds ();
		memcpy (&obj.oldleft,&obj.left,16);
		obj.xmove = obj.state->xmove*obj.xdir;
		obj.ymove = obj.state->ymove*obj.ydir;
		if (!obj.state->tictime)
		{
			obj.ticcount = 0;
			obj.xmove = obj.xmove*tics;
			obj.ymove = obj.ymove*tics;
		}
		if (obj.state->think)
		{
			if (obj.thinkdelay)
			{
				obj.thinkdelay--;
				changed = 1;
			}
			else
			{
				oldstate = obj.state;
				obj.state->think ();
				if (oldstate == obj.state)
					changed = 1;
			}
		}
		else
			changed = 1;
		if (changed)
		{
			if (obj.state->nextstate)
				ChangeState (obj.state->nextstate);
			else
				obj.active = obj.obclass = 0;
		}
		MoveObj ();
	}
	else if (obj.state->thinkalways)
	{
		CalcBounds ();
		memcpy (&obj.oldleft,&obj.left,16);
		obj.xmove = 0;
		obj.ymove = 0;
		if (obj.state->think)
			obj.state->think ();
		MoveObj ();
	}
	*ob = obj;
}


/*
=============================================================================

				THE GAME

=============================================================================
*/

void	CalcTics (void);
void	RefreshScreen (void);
void	QueueSpriteAt (int16_t x, int16_t y, int16_t num);
void	CheckTiles (void);
void	PPrintInt (int16_t value);
void	WaitEndSound (void);

extern statetype	s_delbertfall;
extern int16_t		shells;



/*
=================
=
= PlayLoop
=
=================
*/

void PlayLoop (void)
{
	register int16_t i,j;

	lastdir = nodir;
	fireready = 0;
	do
	{
		if (devmenu_has_level_jump ())
		{
			playstate = ex_completed;
			break;
		}
		if (devmenu_infinite_ammo ())
			shells = 8;
		CalcTics ();
		c = ControlPlayer (1);
		if (!c.button2)
			fireready = 1;

//
// think
//
		lastobj = &objlist[lastobjindex];
		for (ob=objlist;ob<lastobj;ob++)
			if (ob->obclass)
			{
				obj = *ob;
				if (!obj.active && originxtile-2 < obj.tileright
				&& originytile-2 < obj.tilebottom && originxtile+23 > obj.tileleft
				&& originytile+12 > obj.tiletop)
					obj.active = 1;
				if (obj.active)
					DoActor ();
			}

//
// contacts
//
		ob = objlist;
		for (ob=objlist;ob<lastobj;ob++)
			if (ob->active)
			{
				check = &objlist[j]+1;		// sic: j is never set, and the next line replaces it
				for (check=ob+1;check<lastobj;check++)
					if (check->active && CheckContact (ob,check))
					{
						if (ob->contact)
							ob->contact (ob,check);
						if (check->contact)
							check->contact (check,ob);
					}
			}

//
// reacts
//
		ob = &objlist[lastobjindex-1];
		for (ob=lastobj-1;ob>=objlist;ob--)
			if (ob->active && ob->react)
			{
				obj = *ob;
				obj.react ();
				*ob = obj;
			}

		ScrollScreen ();
		CheckTiles ();
		QueueSpriteAt (originxglobal+0x80,originyglobal+0x80,shells+19);
		RefreshScreen ();

		if (fadein)
		{
			fadein = 0;
			FadeIn ();
		}

		if (singlestep)
		{
			savetime = timecount;
			DrawWindow (15,0,24,2);
			PPrintInt (tics);
			PPrint (" tics");
			PGet ();
			if ((NBKscan&0x7f) == 1)
			{
				singlestep = 0;
				ClearKeys ();
			}
			EGAWRITEMODE(1);
			CopyEGA (12,24,page ? screenofs+0xa00f : screenofs+0x500f,screenofs+15);
			timecount = savetime;
		}

		CheckKeys ();

		if (play_frame_delay_ms > 0)
		{
			platform_sleep_ms (play_frame_delay_ms);
			platform_update ();
		}
		if (play_frame_limit > 0)
		{
			play_frame_limit--;
			if (play_frame_limit == 0)
			{
				playstate = ex_completed;
				break;
			}
		}

		if (playstate == ex_bossdead)
		{
			playstate = ex_completed;
			for (i=1;i<lastobjindex;i++)
				if (objlist[i].active && objlist[i].obclass != delbertobj)
				{
					playstate = ex_bossdead;
					break;
				}
			if (playstate == ex_completed && level == 8)
			{
				playstate = ex_playing;
				objlist[1].state = &s_delbertfall;
			}
		}
		if (devmenu_has_level_jump ())
		{
			playstate = ex_completed;
			break;
		}
	} while ((playstate == ex_playing || playstate == ex_bossdead) && !resetgame);
}


/*
=================
=
= GameLoop
=
=================
*/

/* Apply a level selected in the engineering menu (F9). */
static int devmenu_apply_jump (void)
{
	int16_t target;

	if (!devmenu_take_level_jump (&target))
		return 0;
	level = target;
	loadedlevel = -1;
	resetgame = 0;
	if (lives <= 0)
		lives = 4;
	return 1;
}

void GameLoop (void)
{
	int16_t frames = 0, s, x, y;
	char num[20];
	register int16_t pic = 0, i;

	if (!noendscreen)
		level = 0;

restart:
	resetgame = 0;
	score = 0;
	nextextra = 0;
	lives = 4;
	level++;
	loadedlevel = -1;

	do
	{
		devmenu_apply_jump ();
		FadeOut ();
		SetLineWidth (64);
		if (devmenu_has_level_jump ())
			continue;
		if (!keydown[1])
			LevelIntro ();
		if (devmenu_apply_jump ())
			continue;
		ClearKeys ();
		lastobjindex = 1;
		timecount = lasttimecount = tics = 0;
		playstate = ex_playing;
		memset (objlist,0,sizeof(objlist));
		LoadLevel ();
		loadedlevel = level;
		StopDrive ();
		if (int8hook)
			WaitTitle ();
		if (devmenu_apply_jump ())
			continue;
		FadeOut ();
		if (devmenu_has_level_jump ())
			continue;
		CenterScreen ();
		fadein = 1;
		shells = 8;
		debugok = 1;
		PlayLoop ();
		debugok = 0;

		if (devmenu_apply_jump ())
			continue;

		if (noendscreen)
			break;
		if (resetgame)
		{
			// match: pic = pic does nothing, but the block is not empty while BC
			// optimises jumps, so this test and its break stay apart (jumps counted
			// 5+3 bytes, not 5), and that is what pads the switch table at the end
			// of this function to an even offset (ALIGN_SEGMENT_EVEN runs before the
			// jumps shrink). The move itself is removed later.
			pic = pic;
			break;
		}

		if (playstate < 0)
		{
			PlaySound (DEATHSND);
			switch (playstate)
			{
			case ex_knifed:
				pic = 0;
				frames = 4;
				break;
			case ex_slimed:
				pic = 5;
				frames = 5;
				break;
			case ex_grabbed:
				pic = 10;
				frames = 5;
				break;
			case ex_spider:
				pic = 15;
				frames = 5;
				break;
			case ex_ghost:
				pic = 25;
				frames = 5;
				break;
			case ex_werewolf:
				pic = 20;
				frames = 5;
				break;
			case ex_hit:
				pic = 30;
				frames = 5;
				break;
			case ex_deadlytile:
				pic = 35;
				frames = 5;
				break;
			}
			x = ((objlist[0].x-(originxglobal&0xff00))>>4)/8-2;
			y = ((objlist[0].y-(originyglobal&0xff00))>>4)-8;
			for (i=1;i<=frames;i++)
			{
				DrawPic (x,y,pic);
				pic++;
				if (keydown[1])
					break;
				WaitVBL (20);
			}
			if (!devmenu_infinite_lives ())
				lives--;
			if (lives == 0)
			{
				ExpWin (17,3);
				py += 8;
				CPPrint ("G A M E   O V E R");
				PlaySound (GAMEOVERSND);
				WaitEndSound ();
				WaitVBL (120);
			}
		}
		else
		{
			level++;
			PlaySound (LEVELDONESND);
			if (level == 9)
				WinGame ();
		}
		devmenu_apply_jump ();
	} while (lives && level < 9);

	if (score > highscore)
	{
		ExpWin (18,11);
		py += 3;
		CPPrint ("New High Score!\n");
		py += 5;
		CPPrint ("Score\n");
		snprintf (str, sizeof(str), "%ld", (long)score);
		CPPrint (str);
		PPrint ("\n\n");
		CPPrint ("Old\n");
		snprintf (str, sizeof(str), "%ld", (long)highscore);
		CPPrint (str);
		PPrint ("\n");
		py += 5;
		CPPrint ("Congratulations!\n");
		CPPrint ("");
		Ack ();
		highscore = score;
	}

	if (levelseg)
	{
		free (levelseg);
		levelseg = NULL;
	}
	(void)s; (void)i;

	if (!resetgame && level > 2 && level < 9)
	{
		DrawWindow (7,20,32,23);
		py += 3;
		strcpy (str,"Continue from level ");
		snprintf (num, sizeof(num), "%d", (int)(level-1));
		strcat (str,num);
		strcat (str," ?");
		CPPrint (str);
		ClearKeys ();
		if (toupper (ch = PGet()) == 'Y')
		{
			level -= 2;
			goto restart;
		}
	}
}
