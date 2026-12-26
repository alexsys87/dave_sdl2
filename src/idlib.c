/* target: IDLIBC */
/* opts: -ms -O -G -Z -k- -K -B */
/* Hovertank 3-D Source Code
 * Copyright (C) 1993-2014 Flat Rock Software
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program; if not, write to the Free Software Foundation, Inc.,
 * 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
 */

#include "dd2.h"
#include "gamepad.h"
#define EXTENSION "DD2"

/*
=============================================================================

		  Library, C section

=============================================================================
*/

#define BLANKCHAR	27	// this game's font (9 in Hovertank's)

char	ch,str[80];	// scratch space


inputtype playermode[3];

int16_t JoyXlow [3], JoyXhigh [3], JoyYlow [3], JoyYhigh [3], buttonflip;

char key[8],keyB1,keyB2;


////////////////////
//
// prototypes
//
////////////////////

void CalibrateJoy (int16_t joynum);
void Printscan (int16_t sc);
void calibratekeys (void);

//=========================================================================



////////////////
//
// CalibrateJoy
// Brings up a dialog and has the user calibrate
// either joystick1 or joystick2
//
////////////////

void CalibrateJoy (int16_t joynum)
{
  char line[40];
  int n;

  (void)joynum;
  n = gamepad_count();
  ExpWin (32,17);
  CPPrint ("SDL2 GameController\n");
  CPPrint ("-------------------\n");
  if (n > 0)
    snprintf (line, sizeof(line), "Pads connected: %d\n", n);
  else
    strcpy (line, "Pads connected: none\n");
  CPPrint (line);
  PPrint ("\nD-pad/stick: move + aim\n");
  PPrint ("A          : jump / OK\n");
  PPrint ("B X LB RB  : fire / cancel\n");
  PPrint ("LT RT      : fire\n");
  PPrint ("Start      : start / OK\n");
  PPrint ("Back       : cancel (N)\n");
  CPPrint ("\nPress any button\n");
  PGet ();
}
/////////////////////////////
//
// print a representation of the scan code key
//
////////////////////////////
void printscan (int16_t sc)
{
 static char chartable[128] =
 {'?','?','1','2','3','4','5','6','7','8','9','0','-','+','?','?',
  'Q','W','E','R','T','Y','U','I','O','P','[',']','|','?','A','S',
  'D','F','G','H','J','K','L',';','"','?','?','?','Z','X','C','V',
  'B','N','M',',','.','/','?','?','?','?','?','?','?','?','?','?',
  '?','?','?','?','?','?','?','?', 15,'?','-', 21,'5', 17,'+','?',
   19,'?','?','?','?','?','?','?','?','?','?','?','?','?','?','?',
  '?','?','?','?','?','?','?','?','?','?','?','?','?','?','?','?',
  '?','?','?','?','?','?','?','?','?','?','?','?','?','?','?','?'};

 sc = sc & 0x7f;

 if (sc==1)
   PPrint ("ESC");
 else if (sc==0xe)
   PPrint ("BKSP");
 else if (sc==0xf)
   PPrint ("TAB");
 else if (sc==0x1d)
   PPrint ("CTRL");
 else if (sc==0x2A)
   PPrint ("LSHIFT");
 else if (sc==0x39)
   PPrint ("SPACE");
 else if (sc==0x3A)
   PPrint ("CAPSLK");
 else if (sc>=0x3b && sc<=0x44)
 {
   char str[3];
   PPrint ("F");
   snprintf (str, sizeof str, "%d", (int)(sc-0x3a));
   PPrint (str);
 }
 else if (sc==0x57)
   PPrint ("F11");
 else if (sc==0x59)
   PPrint ("F12");
 else if (sc==0x46)
   PPrint ("SCRLLK");
 else if (sc==0x1c)
   PPrint ("ENTER");
 else if (sc==0x36)
   PPrint ("RSHIFT");
 else if (sc==0x37)
   PPrint ("PRTSC");
 else if (sc==0x38)
   PPrint ("ALT");
 else if (sc==0x47)
   PPrint ("HOME");
 else if (sc==0x49)
   PPrint ("PGUP");
 else if (sc==0x4f)
   PPrint ("END");
 else if (sc==0x51)
   PPrint ("PGDN");
 else if (sc==0x52)
   PPrint ("INS");
 else if (sc==0x53)
   PPrint ("DEL");
 else if (sc==0x45)
   PPrint ("NUMLK");
 else if (sc==0x48)
   PPrint ("UP");
 else if (sc==0x50)
   PPrint ("DOWN");
 else if (sc==0x4b)
   PPrint ("LEFT");
 else if (sc==0x4d)
   PPrint ("RIGHT");
 else
 {
   str[0]=chartable[sc];
   str[1]=0;
   PPrint (str);
 }
}

/////////////////////////////
//
// calibratekeys
//
////////////////////////////
void calibratekeys (void)
{
  char ch;
  int16_t hx,hy,i,select,new;

  ExpWin (22,14);
  CPPrint ("Keyboard Configuration");
  py+=10;
  CPPrint ("----------------------");
  PPrint ("\n1 north");
  PPrint ("\n2 east");
  PPrint ("\n3 south");
  PPrint ("\n4 west");
  PPrint ("\n5 button1");
  PPrint ("\n6 button2");
  PPrint ("\n\nModify which action:");
  hx=(px+7)/8;
  hy=py;
  for (i=0;i<4;i++)
  {
    px=pxl+8*12;
    py=pyl+10*(2+i);
    PPrint(":");
    printscan (key[i*2]);
  }
  px=pxl+8*12;
  py=pyl+10*6;
  PPrint(":");
  printscan (keyB1);
  px=pxl+8*12;
  py=pyl+10*7;
  PPrint(":");
  printscan (keyB2);

  do
  {
    px=hx*8;
    py=hy;
    DrawChar (hx,hy,BLANKCHAR);
    ch=PGet() % 256;
    if (ch<'1' || ch>'6')
      continue;
    select = ch - '1';
    DrawPchar (ch);
    PPrint ("\nPress the new key:");
    ClearKeys ();
    new=-1;
    for (;;)
    {
      platform_update();
      platform_sleep_ms(1);
      if (keydown[++new])
        break;
      if (new==0x79)
	new=-1;
      else if (new==0x29)
	new++;				// skip STUPID left shifts!
    }
    Bar(leftedge,py,22,10,0xff);
    if (select<4)
      key[select*2]=new;
    if (select==4)
      keyB1=new;
    if (select==5)
      keyB2=new;
    px=pxl+8*12;
	py=pyl+(select+2)*10;
    Bar(px/8,py,9,10,0xff);
    PPrint (":");
    printscan (new);
    ClearKeys ();
    ch='0';				// so the loop continues
  } while (ch>='0' && ch<='9');
  playermode[1]=keyboard;
}

//=========================================================================

/*
===========================
=
= ControlKBD
=
===========================
*/

ControlStruct ControlKBD (void)
{
 int16_t xmove=0,
     ymove=0;
 ControlStruct action;

 action.dir = nodir;
 action.button1 = 0;
 action.button2 = 0;
 action.start = 0;
 action.select = 0;

 if (keydown [(unsigned char)key[north]])
  ymove=-1;
 if (keydown [(unsigned char)key[east]])
  xmove=1;
 if (keydown [(unsigned char)key[south]])
  ymove=1;
 if (keydown [(unsigned char)key[west]])
  xmove=-1;

 if (keydown [(unsigned char)key[northeast]])
 {
   ymove=-1;
   xmove=1;
 }
 if (keydown [(unsigned char)key[northwest]])
 {
   ymove=-1;
   xmove=-1;
 }
 if (keydown [(unsigned char)key[southeast]])
 {
   ymove=1;
   xmove=1;
 }
 if (keydown [(unsigned char)key[southwest]])
 {
   ymove=1;
   xmove=-1;
 }

  switch (ymove*3+xmove)
 {
   case -4: action.dir = northwest; break;
   case -3: action.dir = north; break;
   case -2: action.dir = northeast; break;
   case -1: action.dir = west; break;
   case  0: action.dir = nodir; break;
   case  1: action.dir = east; break;
   case  2: action.dir = southwest; break;
   case  3: action.dir = south; break;
   case  4: action.dir = southeast; break;
 }

 action.button1 = keydown [(unsigned char)keyB1];
 action.button2 = keydown [(unsigned char)keyB2];

 return (action);
}


/*
===============================
=
= ReadJoystick
= Just return the resistance count of the joystick
=
===============================
*/

void ReadJoystick (int16_t joynum,int16_t *xcount,int16_t *ycount)
{
  GamepadState st;

  (void)joynum;
  gamepad_poll (&st);
  if (xcount)
    *xcount = (int16_t)(st.left ? 0 : (st.right ? 1000 : 500));
  if (ycount)
    *ycount = (int16_t)(st.up ? 0 : (st.down ? 1000 : 500));
}

int JoyButton (void)
{
  GamepadState st;

  gamepad_poll (&st);
  return (st.a || st.b || st.start || st.select) ? 1 : 0;
}

ControlStruct ControlJoystick (int16_t joynum)
{
  ControlStruct action;
  GamepadState st;

  (void)joynum;
  gamepad_poll (&st);
  action.dir = gamepad_dir_from_state (&st);
  action.button1 = st.a ? 1 : 0;
  action.button2 = st.b ? 1 : 0;
  action.start = st.start ? 1 : 0;
  action.select = st.select ? 1 : 0;
  return action;
}

/*
=============================
=
= ControlPlayer
=
= Expects a 1 or a 2
=
=============================
*/

ControlStruct ControlPlayer (int16_t player)
{
 ControlStruct action;
 GamepadState st;

 (void)player;
 /* The keyboard is always active (F3 only remaps its keys); the SDL2 gamepad state is
  * OR-merged on top of it, so both can be used at the same time. */
 action = ControlKBD ();
 gamepad_poll (&st);
 gamepad_merge_state (&st, &action);
 return action;
}


#define DRAWCHAR(x,y,n) DrawChar(x,(y)*8,n)

/*
=============================================================================
**
** Miscellaneous library routines
**
=============================================================================
*/


///////////////////////////////
//
// ClearKeys
// Clears out the bios buffer and zeros out the keydown array
//
///////////////////////////////

void ClearKeys (void)
{
  NBKscan=NBKascii=0;
  memset (keydown,0,sizeof(keydown));
}


/*
===============
=
= Ack
=
= Waits for a keypress or putton press
=
===============
*/

void Ack(void)
{
  ControlStruct k;
  GamepadEdge edge;
  GamepadState pressed;

  ClearKeys();
  gamepad_edge_reset(&edge);
  while (1)
  {
    platform_update();
    if (NBKscan>127)
    {
      NBKscan&=0x7f;
      return;
    }
    k = ControlKBD();
    gamepad_poll_pressed(&edge, &pressed);
    if (k.button1 || k.button2 ||
        pressed.a || pressed.b || pressed.start || pressed.select)
      return;
    platform_sleep_ms(1);
  }
}



//==========================================================================
//
// Asset lookup and DOS file replacements
//
//==========================================================================

const uint8_t *asset_get(const char *name, size_t *size)
{
    size_t i;
    for (i = 0; i < g_asset_count; i++) {
        const char *a = g_assets[i].name;
        const char *b = name;
        int eq = 1;
        while (*a && *b) {
            int ca = *a, cb = *b;
            if (ca >= 'a' && ca <= 'z') ca -= 32;
            if (cb >= 'a' && cb <= 'z') cb -= 32;
            if (ca != cb) { eq = 0; break; }
            a++; b++;
        }
        if (eq && *a == 0 && *b == 0) {
            if (size) *size = g_assets[i].size;
            return g_assets[i].data;
        }
    }
    if (size) *size = 0;
    return NULL;
}

uint32_t LoadFile(char *filename, void *buffer)
{
    const uint8_t *data;
    size_t size;
    data = asset_get(filename, &size);
    if (!data) return 0;
    if (buffer) memcpy(buffer, data, size);
    return (uint32_t)size;
}

void SaveFile(char *filename, void *buffer, int32_t size)
{
    FILE *f = fopen(filename, "wb");
    if (!f) return;
    fwrite(buffer, 1, (size_t)size, f);
    fclose(f);
}

void BloadinMM(char *filename, void **spot)
{
    const uint8_t *data;
    size_t size;
    data = asset_get(filename, &size);
    if (!data) {
        char error[80];
        strcpy(error, "BloadinMM: Can't find file ");
        strncat(error, filename, sizeof(error) - strlen(error) - 1);
        Quit(error);
        return;
    }
    *spot = malloc(size + 16);
    if (!*spot) Quit("Out of memory!");
    memcpy(*spot, data, size);
    memset((uint8_t *)*spot + size, 0, 16);
}

void RLEBExpand(const uint8_t *source, uint8_t *dest)
{
    uint32_t length = rd32(source);
    uint8_t *end = dest + length;
    const uint8_t *src = source + 4;
    do {
        uint8_t value = *src++;
        if (value != 0xFE) {
            *dest++ = value;
        } else {
            uint8_t count = *src++;
            value = *src++;
            while (count-- && dest < end) *dest++ = value;
        }
    } while (dest < end);
}

void BloadinRLEMM(char *filename, void **spot)
{
    const uint8_t *raw;
    size_t rawsize;
    uint32_t length;
    raw = asset_get(filename, &rawsize);
    if (!raw) {
        char error[80];
        strcpy(error, "BloadinRLEMM: Can't find file ");
        strncat(error, filename, sizeof(error) - strlen(error) - 1);
        Quit(error);
        return;
    }
    length = rd32(raw);
    *spot = malloc((size_t)length + 16);
    if (!*spot) Quit("Out of memory!");
    RLEBExpand(raw, (uint8_t *)*spot);
    memset((uint8_t *)*spot + length, 0, 16);
}

typedef struct { uint16_t bit0, bit1; } huffnode;

void HuffExpand(const uint8_t *source, uint8_t *dest, int32_t length, void *hufftable)
{
    huffnode *nodes = (huffnode *)hufftable;
    size_t out = 0;
    uint16_t node = 254;
    uint8_t byte = source[0];
    unsigned bit = 1;
    size_t si = 1;
    while (out < (size_t)length) {
        uint16_t code = (byte & bit) ? nodes[node].bit1 : nodes[node].bit0;
        bit <<= 1;
        if (bit == 256) {
            bit = 1;
            byte = source[si++];
        }
        if (code < 256) {
            dest[out++] = (uint8_t)code;
            node = 254;
        } else {
            node = (uint16_t)(code - 256);
        }
    }
}

void HuffExpandFile(const uint8_t *infile, uint8_t *outfile)
{
    huffnode table[255];
    int32_t length;
    int i;
    if (memcmp(infile, "HUFF", 4) != 0) {
        Quit("Tried to expand a file that isn't HUFF!");
        return;
    }
    length = (int32_t)rd32(infile + 4);
    memcpy(table, infile + 8, 1020);
    for (i = 0; i < 255; i++) {
        uint16_t b0 = rd16(infile + 8 + i * 4);
        uint16_t b1 = rd16(infile + 8 + i * 4 + 2);
        table[i].bit0 = b0;
        table[i].bit1 = b1;
    }
    HuffExpand(infile + 1028, outfile, length, table);
}

void BloadinHUFFMM(char *filename, void **spot)
{
    const uint8_t *raw;
    size_t rawsize;
    uint32_t length;
    raw = asset_get(filename, &rawsize);
    if (!raw) {
        char error[80];
        strcpy(error, "BloadinHUFFMM: Can't find file ");
        strncat(error, filename, sizeof(error) - strlen(error) - 1);
        Quit(error);
        return;
    }
    if (rawsize < 1028 || memcmp(raw, "HUFF", 4) != 0) Quit("Bad HUFF file!");
    length = rd32(raw + 4);
    *spot = malloc((size_t)length + 16);
    if (!*spot) Quit("Out of memory!");
    HuffExpandFile(raw, (uint8_t *)*spot);
    memset((uint8_t *)*spot + length, 0, 16);
}

int32_t Verify(char *filename)
{
    const uint8_t *data;
    size_t size;
    data = asset_get(filename, &size);
    if (!data) return 0;
    return (int32_t)size;
}

void StopDrive(void)
{
    int i;
    for (i = 0; i < 100; i++) CallTimer();
}

void RLEWExpand(uint16_t *source, uint16_t *dest)
{
    uint32_t bytes = rd32(source);
    const uint8_t *src = (const uint8_t *)source + 4;
    uint16_t *end = dest + bytes / 2;
    do {
        uint16_t value = rd16(src); src += 2;
        if (value != 0xFEFE) {
            if (dest < end) *dest++ = value;
        } else {
            uint16_t count = rd16(src); src += 2;
            value = rd16(src); src += 2;
            while (count-- && dest < end) *dest++ = value;
        }
    } while (dest < end);
}

//==========================================================================
//
// Graphics globals and EGA loaders
//
//==========================================================================

spritetype image;
spritetype *spritetable = NULL;
uint8_t *spritesegs[870];
uint8_t *tilesegs[1024];
fontstruct *fontseg = NULL;
pictype *pictable = NULL;
uint8_t *picsegs[4];
uint8_t *levelseg = NULL;
uint8_t *progpic = NULL;
uint8_t *sound_data = NULL;
uint8_t *maphead_asset = NULL;
uint8_t *endscreen_asset = NULL;
uint8_t *font_data = NULL;
uint8_t *sounds_data = NULL;
uint8_t *egahead_data = NULL;
uint8_t *egagraph_asset = NULL;
uint16_t px = 0, py = 0, pxl = 0, pxh = 0, pyl = 0, pyh = 0;
uint16_t fontcolor = 15, pdrawmode = 0x18;
int32_t picoffset = 0;
cardtype videocard = VGAcard;
grtype grmode = EGAgr;
int16_t bordercolor = 0;
void *charptr = NULL;
uint16_t tileptr = 0;
void *picptr = NULL;

void LoadPage(char *filename, unsigned dest)
{
    uint8_t *src = NULL;
    int width, height, plane, y;
    uint32_t from = 8;
    BloadinHUFFMM(filename, (void **)&src);
    if (!src) return;
    width = rd16(src + 4);
    height = rd16(src + 6);
    for (plane = 0; plane < 4; plane++) {
        for (y = 0; y < height; y++) {
            uint16_t d = (uint16_t)(dest + (uint32_t)y * linewidth);
            const uint8_t *s = src + from + (uint32_t)width * y;
            int x;
            for (x = 0; x < width; x++)
                ega_planes[plane][(uint16_t)(d + x)] = s[x];
        }
        from += (uint32_t)width * height;
    }
    free(src);
}

void GenYlookup(void)
{
    int i;
    for (i = 0; i < 256; i++) ylookup[i] = (uint16_t)(i * linewidth);
}

void SetScreenMode(grtype mode)
{
    grmode = mode;
}

void DrawSprite(int16_t xcoord, int16_t ycoord, int16_t spritenum)
{
    int16_t shapenum = (int16_t)(spritenum * 4 + (xcoord & 7) / 4);
    uint16_t dest;
    image = spritetable[shapenum];
    xcoord = (int16_t)((xcoord + 64) / 8 - 8);
    dest = (uint16_t)(ycoord * linewidth + xcoord + screenofs);
    DrawSpriteT((unsigned)image.width, (unsigned)image.height,
                spritesegs[shapenum], dest, image.planesize);
}

void EGASplitScreen(int16_t linenum) { (void)linenum; }
void EGAVirtualScreen(int16_t width) { (void)width; }

void SetDefaultColors(void)
{
    ega_set_default_colors();
}

void SetNormalPalette(void)
{
    ega_set_palette_step(3);
}

void FadeIn(void)
{
    int i;
    for (i = 0; i < 4; i++) {
        ega_set_palette_step(i);
        WaitVBL(6);
    }
}

void FadeOut(void)
{
    int i;
    for (i = 3; i >= 0; i--) {
        ega_set_palette_step(i);
        WaitVBL(6);
    }
}

/*
============================================================================

			MID LEVEL GRAPHIC ROUTINES

============================================================================
*/


int16_t win_xl,win_yl,win_xh,win_yh;

int16_t sx,sy,leftedge;

int16_t screencenterx = 20,screencentery = 11;


//////////////////////////
//
// DrawWindow
// draws a bordered window and homes the cursor
//
//////////////////////////

void DrawWindow (int16_t xl, int16_t yl, int16_t xh, int16_t yh)
{
 int16_t x,y;
 win_xl=xl;
 pxl = xl*8+8;
 win_yl=yl;
 win_xh=xh;
 pxh = xh*8;
 win_yh=yh;		// so the window can be erased

 DRAWCHAR (xl,yl,1);
 for (x=xl+1;x<xh;x++)
   DRAWCHAR (x,yl,2);
 DRAWCHAR (xh,yl,3);
 for (y=yl+1;y<yh;y++)
 {
   DRAWCHAR (xl,y,4);
   for (x=xl+1;x<xh;x++)
     DRAWCHAR (x,y,BLANKCHAR);
   DRAWCHAR (xh,y,5);
 }
 DRAWCHAR (xl,yh,6);
 for (x=xl+1;x<xh;x++)
   DRAWCHAR (x,yh,7);
 DRAWCHAR (xh,yh,8);

 sx = leftedge = xl+1;
 sy = yl+1;
 px=sx*8;
 py=pyl=sy*8;
}



/////////////////////////////
//
// CenterWindow
// Centers a DrawWindow of the given size
//
/////////////////////////////

void CenterWindow (int16_t width, int16_t height)
{
  int16_t xl = screencenterx-width/2;
  int16_t yl = screencentery-height/2;

  DrawWindow (xl,yl,xl+width+1,yl+height+1);
}


/////////////////////
//
// CharBar
//
/////////////////////
void CharBar (int16_t xl, int16_t yl, int16_t xh, int16_t yh, int16_t ch)
{
  int16_t x,y;

  for (y=yl;y<=yh;y++)
    for (x=xl;x<=xh;x++)
      DRAWCHAR (x,y,ch);
}



///////////////////////////////
//
// ExpWin {h / v}
// Grows the window outward
//
///////////////////////////////
void ExpWin (int16_t width, int16_t height)
{
  if (width > 2)
  {
    if (height >2)
      ExpWin (width-2,height-2);
    else
      ExpWinH (width-2,height);
  }
  else
    if (height >2)
      ExpWinV (width,height-2);

  WaitVBL (1);
  CenterWindow (width,height);
}

void ExpWinH (int16_t width, int16_t height)
{
  if (width > 2)
    ExpWinH (width-2,height);

  WaitVBL (1);
  CenterWindow (width,height);
}

void ExpWinV (int16_t width, int16_t height)
{
  if (height >2)
    ExpWinV (width,height-2);

  WaitVBL (1);
  CenterWindow (width,height);
}


//////////////////////////////////////////////////
//
// Draw Frame 0/1 (for flashing)
//
//////////////////////////////////////////////////
void DrawFrame(int16_t x1,int16_t y1,int16_t x2,int16_t y2,int16_t type)
{
 int16_t loop;

 type=type*22+1;

 for (loop=x1+1;loop<x2;loop++)
   {
    DRAWCHAR(loop,y1,type+1);
    DRAWCHAR(loop,y2,type+6);
   }
 for (loop=y1+1;loop<y2;loop++)
   {
    DRAWCHAR(x1,loop,type+3);
    DRAWCHAR(x2,loop,type+4);
   }

 DRAWCHAR(x1,y1,type);
 DRAWCHAR(x2,y1,type+2);
 DRAWCHAR(x2,y2,type+7);
 DRAWCHAR(x1,y2,type+5);
}


/////////////////////////
//
// Get
// Flash a cursor at sx,sy and waits for a user NoBiosKey
//
/////////////////////////

int16_t Get (void)
{
 int16_t cycle,key;

 ClearKeys();
 do
 {
   cycle = 9;
   while (!(key = NoBiosKey(1)) && cycle<13)
   {
     DRAWCHAR (sx,sy,cycle++);
     WaitVBL (5);
   }
 } while (key == 0);
 DRAWCHAR (sx,sy,' ');
 return NoBiosKey(0);		// take it out of the buffer
}


/*
===========================================================================

		 CHARACTER BASED PRINTING ROUTINES

===========================================================================
*/


/////////////////////////
//
// Print
// Prints a string at sx,sy.  No clipping!!!
//
/////////////////////////

void Print (const char *str)
{
  uint8_t ch;

  while ((ch=*str++) != 0)
    if (ch == '\n')
    {
      sy++;
      sx=leftedge;
    }
    else if (ch == '\r')
      sx=leftedge;
    else
      DRAWCHAR (sx++,sy,ch);
}


///////////////////////////////////////////////////////////
//
// printxy
//
///////////////////////////////////////////////////////////
void Printxy(int16_t x,int16_t y,char *string)
{
 int16_t osx,osy;

 osx=sx;
 osy=sy;
 sx=x;
 sy=y;
 Print(string);
 sx=osx;
 sy=osy;
}


///////////////////////////
//
// PrintInt / PrintLong
// Converts the value to a string and Prints it
//
///////////////////////////

void PrintInt (int16_t val)
{
  snprintf (str, sizeof str, "%d", (int)val);
  Print (str);
}

void PrintLong (int32_t val)
{
  snprintf (str, sizeof str, "%ld", (long)val);
  Print (str);
}


////////////////////////////////////////////////////////////////////
//
// Print hex byte
//
////////////////////////////////////////////////////////////////////
void PrintHexB(uint8_t value)
{
 int16_t loop;
 char hexstr[17]="0123456789ABCDEF",str[2]="";

 for (loop=0;loop<2;loop++)
   {
    str[0]=hexstr[(value>>(1-loop)*4)&15];
    Print(str);
   }
}




////////////////////////////////////////////////////////////////////
//
// Print hex
//
////////////////////////////////////////////////////////////////////
void PrintHex(uint16_t value)
{
 Print("$");
 PrintHexB(value>>8);
 PrintHexB(value&0xff);
}




////////////////////////////////////////////////////////////////////
//
// Print bin
//
////////////////////////////////////////////////////////////////////
void PrintBin(uint16_t value)
{
 int16_t loop;

 Print("%");
 for (loop=0;loop<16;loop++)
    if ((value>>(15-loop))&1) Print("1"); else Print("0");
}




////////////////////////////////////////////////////////////////////
//
// center Print
//
////////////////////////////////////////////////////////////////////
void PrintC(char *string)
{
 sx=1+screencenterx-(strlen(string)/2);
 Print(string);
}




////////////////////////////////////////////////////////////////////
//
// Input uint16_t
//
////////////////////////////////////////////////////////////////////
uint16_t InputInt(void)
{
 char string[18]="",digit,hexstr[17]="0123456789ABCDEF";
 uint16_t value,loop,loop1;

 Input(string,17);
 if (string[0]=='$')
   {
    int16_t digits;

    digits=strlen(string)-2;
    if (digits<0) return 0;

    for (value=0,loop1=0;loop1<=digits;loop1++)
      {
       digit=toupper(string[loop1+1]);
       for (loop=0;loop<16;loop++)
	  if (digit==hexstr[loop])
	    {
	     value|=(loop<<(digits-loop1)*4);
	     break;
	    }
      }
   }
 else if (string[0]=='%')
   {
    int16_t digits;

    digits=strlen(string)-2;
    if (digits<0) return 0;

    for (value=0,loop1=0;loop1<=digits;loop1++)
      {
       if (string[loop1+1]<'0' || string[loop1+1]>'1') return 0;
       value|=(string[loop1+1]-'0')<<(digits-loop1);
      }
   }
 else value=atoi(string);
 return value;
}




////////////////////////////////////////////////////////////////////
//
// line Input routine (PROPORTIONAL)
//
////////////////////////////////////////////////////////////////////
int16_t Input(char *string,int16_t max)
{
 char key;
 int16_t count=0,loop;
 int16_t pxt[90];

 pxt[0]=px;

 do {
     key=toupper(PGet()&0xff);
     if ((key==127 || key==8)&&count>0)
       {
	count--;
	px=pxt[count];
	DrawPchar(string[count]);
	px=pxt[count];
       }

     if (key>=' ' && key<='z' && count<max)
       {
	*(string+count++)=key;
	DrawPchar(key);
	pxt[count]=px;
       }

    } while (key!=27 && key!=13);

 for (loop=count;loop<max;loop++) *(string+loop)=0;

 if (key==13) return 1;
 return 0;
}

/*
===========================================================================

		 PROPORTIONAL PRINTING ROUTINES

===========================================================================
*/

uint16_t pxl,pxh,pyl,pyh;

/////////////////////////
//
// PPrint
// Prints a string at px,py.  No clipping!!!
//
/////////////////////////

void PPrint (const char *str)
{
  uint8_t ch;

  while ((ch=*str++) != 0)
    if (ch == '\n')
    {
      py+=10;
      px=pxl;
    }
    else if (ch == '')
      fontcolor=(*str++)-'A';	// set color A-P
    else
      DrawPchar (ch);
}



/////////////////////////
//
// PGet
// Flash a cursor at px,py and waits for a user NoBiosKey
//
/////////////////////////

static int16_t pad_ascii_poll (GamepadEdge *edge)
{
  GamepadState pressed;

  gamepad_poll_pressed (edge, &pressed);
  if (pressed.a || pressed.start)
    return 'y';
  if (pressed.b || pressed.select)
    return 'n';
  return 0;
}

int16_t PGet (void)
{
 int16_t oldx,key;
 GamepadEdge edge;

 oldx=px;

 ClearKeys();
 gamepad_edge_reset(&edge);
 while (!(NoBiosKey(1)&0xff))
 {
   key = pad_ascii_poll (&edge);
   if (key)
     return key;
   DrawPchar ('_');
   WaitVBL (5);
   px=oldx;
   DrawPchar ('_');
   px=oldx;
   if (NoBiosKey(1)&0xff)		// slight response improver
     break;
   key = pad_ascii_poll (&edge);
   if (key)
     return key;
   WaitVBL (5);
 }
 px=oldx;
 return NoBiosKey(0);		// take it out of the buffer
}


/////////////////////////
//
// PSize
// Return the pixels required to proportionaly print a string
//
/////////////////////////

int16_t PSize (const char *str)
{
  int16_t length=0;
  uint8_t ch;

  while ((ch=*str++) != 0)
  {
    if (ch=='')	// skip color changes
    {
      str++;
      continue;
    }
    length += ((fontstruct *)fontseg)->width[ch];
  }

  return length;
}


/////////////////////////
//
// CPPrint
// Centers the string between pxl/pxh
//
/////////////////////////

void CPPrint (const char *str)
{
  int16_t width;

  width = PSize(str);
  px=pxl+(int16_t)(pxh-pxl-width)/2;
  PPrint (str);
}


/////////////////////////
//
// PWarap
// Prints a string at px,py, word wrapping to pxl/pxh
//
/////////////////////////

void PWrap (const char *str)
{
  uint8_t ch;

  while ((ch=*str++) != 0)
    if (ch == '\n')
    {
      py+=10;
      px=leftedge;
    }
    else if (ch == '\r')
      px=leftedge;
    else
      DrawPchar (ch);
}


void PPrintInt (int16_t val)
{
  snprintf (str, sizeof str, "%d", (int)val);
  PPrint (str);
}

void PPrintUnsigned (uint16_t val)
{
  snprintf (str, sizeof str, "%ld", (long)val);
  PPrint (str);
}

void PPrintLong (int32_t val)
{
  snprintf (str, sizeof str, "%ld", (long)val);
  PPrint (str);
}



////////////////////////////////////////////////////////////////////
//
// line Input routine with default string
//
////////////////////////////////////////////////////////////////////
int16_t PInput(char *string,int16_t max)
{
 char key;
 int16_t count,loop,oldx;

 count = strlen(string);
 PPrint (str);

 do {
     key=toupper(PGet()&0xff);
     if ((key==127 || key==8)&&count>0)
       {
	px-= ((fontstruct *)fontseg)->width[(unsigned char)ch];
	oldx=px;
	count--;
	DrawPchar(string[count]);
	px=oldx;
       }

     if (key>=' ' && key<='z' && count<max)
       {
	*(string+count++)=key;
	DrawPchar(key);
       }

    } while (key!=27 && key!=13);

 for (loop=count;loop<max;loop++)
   *(string+loop)=0;

 if (key==13)
   return 1;
 return 0;
}



////////////////////////////////////////////////////////////////////
//
// Print hex byte
//
////////////////////////////////////////////////////////////////////
void PPrintHexB(uint8_t value)
{
 int16_t loop;
 char hexstr[17]="0123456789ABCDEF",str[2]="";

 for (loop=0;loop<2;loop++)
   {
    str[0]=hexstr[(value>>(1-loop)*4)&15];
    PPrint(str);
   }
}



////////////////////////////////////////////////////////////////////
//
// Print hex
//
////////////////////////////////////////////////////////////////////
void PPrintHex(uint16_t value)
{
 PPrint("$");
 PPrintHexB(value>>8);
 PPrintHexB(value&0xff);
}


/*
===========================================================================

			     GAME ROUTINES

===========================================================================
*/

int32_t score,highscore;
int16_t level;

LevelDef *levelheader;
uint16_t *mapplane[4];		// points into map
int16_t	mapbwide,mapwwide,mapwidthextra,mapheight;


////////////////////////
//
// loadctrls
// Tries to load the control panel settings
// creates a default if not present
//
////////////////////////

void LoadCtrls (void)
{
  FILE *f = fopen("CTLPANEL.DD2", "rb");
  if (!f)
  {
    key[0] = 0x48;
    key[1] = 0x49;
    key[2] = 0x4d;
    key[3] = 0x51;
    key[4] = 0x50;
    key[5] = 0x4f;
    key[6] = 0x4b;
    key[7] = 0x47;
    keyB1 = 0x1d;
    keyB2 = 0x38;
  }
  else
  {
    if (fread(key, 1, sizeof(key), f) != sizeof(key) ||
        fread(&keyB1, 1, 1, f) != 1 || fread(&keyB2, 1, 1, f) != 1 ||
        fread(&highscore, 1, 4, f) != 4)
    {
      key[0]=0x48; key[1]=0x49; key[2]=0x4d; key[3]=0x51;
      key[4]=0x50; key[5]=0x4f; key[6]=0x4b; key[7]=0x47;
      keyB1=0x1d; keyB2=0x38;
    }
    fclose(f);
  }
}

void SaveCtrls (void)
{
  FILE *f = fopen("CTLPANEL.DD2", "wb");
  if (!f) return;
  fwrite(key, 1, sizeof(key), f);
  fwrite(&keyB1, 1, 1, f);
  fwrite(&keyB2, 1, 1, f);
  fwrite(&highscore, 1, 4, f);
  fclose(f);
}

