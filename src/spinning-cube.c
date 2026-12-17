/* Integer projection on a private Intuition screen. The viewport owns
 * display timing, so the demo never replaces the system Copper program. */
#include <exec/memory.h>
#include <graphics/copper.h>
#include <graphics/gfxbase.h>
#include <graphics/gfxmacros.h>
#include <graphics/modeid.h>
#include <hardware/custom.h>
#include <intuition/intuition.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include <stdio.h>
#include <string.h>

struct GfxBase *GfxBase;
struct IntuitionBase *IntuitionBase;
extern struct Custom custom;
enum { WIDTH=320,HEIGHT=200 };
static const UWORD palette[8]={0x012,0x269,0x4ac,0x3a9,0xc58,0xe97,0xcdb,0xfff};
static const unsigned char faces[6][4]={
 {0,1,3,2},{4,5,7,6},{0,2,6,4},{1,3,7,5},{0,1,5,4},{2,3,7,6}
};
static const signed short sine[64]={
 0,25,50,74,98,121,142,162,181,198,213,226,237,245,251,255,256,255,251,245,237,226,213,198,181,162,142,121,98,74,50,25,0,-25,-50,-74,-98,-121,-142,-162,-181,-198,-213,-226,-237,-245,-251,-255,-256,-255,-251,-245,-237,-226,-213,-198,-181,-162,-142,-121,-98,-74,-50,-25
};
struct Point { int x,y,z; };
static struct Screen *screen;
static struct Window *window;
static struct BitMap *bitmap;
static struct UCopList *sky;
static struct RastPort back;

static void fill_face(const struct Point point[8],int face){
 const unsigned char *indices=faces[face];
 SetAPen(&back,face+1);
 int top=HEIGHT,bottom=0;
 for(int i=0;i<4;i++){
  int y=point[indices[i]].y;if(y<top)top=y;if(y>bottom)bottom=y;
 }
 if(top<0)top=0;
 if(bottom>HEIGHT)bottom=HEIGHT;
 for(int y=top;y<bottom;y++){
  int left=WIDTH,right=-1;
  for(int i=0;i<4;i++){
   const struct Point *a=&point[indices[i]],*b=&point[indices[(i+1)&3]];
   if((a->y<=y&&b->y>y)||(b->y<=y&&a->y>y)){
    int x=a->x+(y-a->y)*(b->x-a->x)/(b->y-a->y);
    if(x<left)left=x;
    if(x>right)right=x;
   }
  }
  if(left<0)left=0;
  if(right>=WIDTH)right=WIDTH-1;
  if(left<=right)RectFill(&back,left,y,right,y);
 }
}
static void render(unsigned tick){
 struct Point p[8];
 int depth[6]={0},order[6]={0,1,2,3,4,5};
 int s=sine[tick&63],c=sine[(tick+16)&63];
 int v=sine[(tick/2)&63],w=sine[(tick/2+16)&63];
 for(int i=0;i<8;i++){
  int x=i&1?256:-256,y=i&2?256:-256,z=i&4?256:-256;
  int xx=(x*c-z*s)/256,zz=(x*s+z*c)/256;
  int yy=(y*w-zz*v)/256;
  p[i].z=(y*v+zz*w)/256;
  p[i].x=WIDTH/2+xx*215/(p[i].z+1100);
  p[i].y=HEIGHT/2-yy*215/(p[i].z+1100);
 }
 for(int face=0;face<6;face++){
  for(int i=0;i<4;i++)depth[face]+=p[faces[face][i]].z;
  for(int i=face;i>0&&depth[order[i-1]]<depth[order[i]];i--){
   int t=order[i];order[i]=order[i-1];order[i-1]=t;
  }
 }
 SetRast(&back,0);
 for(int i=0;i<6;i++)fill_face(p,order[i]);
 BltBitMapRastPort(bitmap,0,0,window->RPort,0,0,WIDTH,HEIGHT,0xc0);WaitBlit();
}
static void copper(void){
 sky=AllocMem(sizeof(*sky),MEMF_PUBLIC|MEMF_CLEAR);
 if(!sky)return;
 CINIT(sky,33);
 if(!sky->FirstCopList){FreeMem(sky,sizeof(*sky));sky=NULL;return;}
 for(int i=0;i<16;i++){
  CWAIT(sky,i*HEIGHT/16,0);
  CMOVE(sky,custom.color[0],0x012+i/3+(i/5)*16);
 }
 CEND(sky);screen->ViewPort.UCopIns=sky;RethinkDisplay();
}
static void cleanup(void){
 if(sky){
  screen->ViewPort.UCopIns=NULL;RethinkDisplay();WaitTOF();WaitTOF();
  FreeCopList(sky->FirstCopList);FreeMem(sky,sizeof(*sky));
 }
 if(window)CloseWindow(window);
 if(bitmap){WaitBlit();FreeBitMap(bitmap);}
 if(screen)CloseScreen(screen);
 if(IntuitionBase)CloseLibrary((struct Library *)IntuitionBase);
 if(GfxBase)CloseLibrary((struct Library *)GfxBase);
}
int main(int argc,char **argv){
 unsigned tick=0;
 int run=1,smoke=argc>1&&!strcmp(argv[1],"SMOKE");
 GfxBase=(struct GfxBase *)OpenLibrary("graphics.library",39);
 IntuitionBase=(struct IntuitionBase *)OpenLibrary("intuition.library",39);
 if(!GfxBase||!IntuitionBase)goto failed;
 screen=OpenScreenTags(NULL,SA_DisplayID,LORES_KEY,SA_Width,WIDTH,SA_Height,HEIGHT,
    SA_Depth,3,SA_Quiet,TRUE,SA_ShowTitle,FALSE,SA_Type,CUSTOMSCREEN,TAG_DONE);
 if(!screen)goto failed;
 LoadRGB4(&screen->ViewPort,(UWORD *)palette,8);
 window=OpenWindowTags(NULL,WA_CustomScreen,(ULONG)screen,WA_Width,WIDTH,WA_Height,HEIGHT,
   WA_Borderless,TRUE,WA_Activate,TRUE,WA_IDCMP,IDCMP_RAWKEY,TAG_DONE);
 if(!window)goto failed;
 bitmap=AllocBitMap(WIDTH,HEIGHT,3,BMF_CLEAR,screen->RastPort.BitMap);
 if(!bitmap)goto failed;
 InitRastPort(&back);back.BitMap=bitmap;copper();
 while(run){
  struct IntuiMessage *msg;
  while((msg=(struct IntuiMessage *)GetMsg(window->UserPort))){
   if(msg->Class==IDCMP_RAWKEY&&msg->Code==0x45)run=0;
   ReplyMsg((struct Message *)msg);
  }
  if(!run)break;
  WaitTOF();render(tick++);
  if(smoke&&tick==24)break;
 }
 if(smoke)printf("Spinning Cube frames=%u\n",tick);
 cleanup();return 0;
failed:
 cleanup();puts("Spinning Cube could not open its native screen.");return 20;
}
