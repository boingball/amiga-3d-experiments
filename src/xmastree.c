/* Animated Christmas widget. Only its own Intuition window is painted. */
#include <devices/timer.h>
#include <dos/dos.h>
#include <exec/memory.h>
#include <graphics/gfxbase.h>
#include <intuition/intuition.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include <stdio.h>
#include <string.h>

struct GfxBase *GfxBase;
struct IntuitionBase *IntuitionBase;

enum { NIGHT, GREEN, SHADE, TRUNK, GOLD, RED, ICE, WHITE, PENS };
static const ULONG colours[PENS][3]={
 {0x09090909,0x17171717,0x28282828},{0x20202020,0x93939393,0x63636363},
 {0x14141414,0x53535353,0x48484848},{0x83838383,0x53535353,0x33333333},
 {0xffffffff,0xcfcfcfcf,0x61616161},{0xe2e2e2e2,0x58585858,0x59595959},
 {0x74747474,0xc9c9c9c9,0xf0f0f0f0},{0xefefefef,0xf8f8f8f8,0xffffffff}
};
static struct Window *window;
static struct MsgPort *timer_port;
static struct timerequest *timer;
static struct BitMap *frame;
static struct RastPort scratch;
static LONG pen[PENS];
static int width,height,timer_open,timer_pending;

static void rect(struct RastPort *rp,int x,int y,int w,int h,int colour){
 if(w<=0||h<=0)return;
 SetAPen(rp,pen[colour]>=0?pen[colour]:(colour==NIGHT?0:1));RectFill(rp,x,y,x+w-1,y+h-1);
}
static int resize_frame(int w,int h){
 if(frame&&w==width&&h==height)return 1;
 if(frame){WaitBlit();FreeBitMap(frame);frame=NULL;}
 width=w;height=h;
 frame=AllocBitMap(w,h,GetBitMapAttr(window->WScreen->RastPort.BitMap,BMA_DEPTH),
                   BMF_CLEAR,window->WScreen->RastPort.BitMap);
 scratch.BitMap=frame;
 return frame!=NULL;
}
static void paint(unsigned tick){
 int w=window->Width-window->BorderLeft-window->BorderRight;
 int h=window->Height-window->BorderTop-window->BorderBottom;
 int centre=w/2,tree=h-40,spread=w*3/8;
 if(tree<20||w<32)return;
 if(spread>tree/2)spread=tree/2;
 int buffered=resize_frame(w,h);
 struct RastPort *rp=buffered?&scratch:window->RPort;
 int ox=buffered?0:window->BorderLeft,oy=buffered?0:window->BorderTop;
 rect(rp,ox,oy,w,h,NIGHT);
 /* Slow snow drift. Positions are fixed by index and animation time. */
 for(unsigned i=0;i<28;i++){
  int x=3+(i*67+tick/(2+i%3))%(w-6),y=2+(i*43+tick*(1+i%2))%(h-18);
  rect(rp,ox+x,oy+y,1+(i%7==0),1,i%3?ICE:WHITE);
 }
 rect(rp,ox,oy+h-12,w,12,ICE);rect(rp,ox,oy+h-9,w,9,WHITE);
 rect(rp,ox+centre-5,oy+h-30,11,20,TRUNK);
 for(int tier=0;tier<4;tier++){
  int top=15+tier*tree/6,rows=tree*(3+tier)/9,half=spread*(3+tier)/6;
  for(int y=0;y<rows&&top+y<h-16;y++){
   int side=y*half/rows;
   rect(rp,ox+centre-side,oy+top+y,2*side+1,1,y>=rows-3?SHADE:GREEN);
  }
 }
 for(unsigned i=0;i<18;i++){
  int tier=i%4,rows=tree*(3+tier)/9,half=spread*(3+tier)/6;
  int row=rows*(4+(i*7)%5)/10,room=row*half/rows;
  int x=centre+(int)((i*29)%(2*room+1))-room,y=15+tier*tree/6+row;
  if(y<h-18&&room>2)rect(rp,ox+x,oy+y,3,2,((tick+i*3)%8)<4?GOLD+(i%3):SHADE);
 }
 rect(rp,ox+centre-1,oy+5,3,13,GOLD);
 rect(rp,ox+centre-5,oy+10,11,3,GOLD);
 rect(rp,ox+centre,oy+11,1,1,WHITE);
 if(buffered){
  BltBitMapRastPort(frame,0,0,window->RPort,window->BorderLeft,window->BorderTop,w,h,0xc0);
  WaitBlit();
 }
}
static void request_tick(void){
 timer->tr_node.io_Command=TR_ADDREQUEST;
 timer->tr_time.tv_secs=0;timer->tr_time.tv_micro=160000;
 SendIO((struct IORequest *)timer);timer_pending=1;
}
static void cleanup(void){
 if(timer_pending){
  if(!CheckIO((struct IORequest *)timer))AbortIO((struct IORequest *)timer);
  WaitIO((struct IORequest *)timer);
 }
 if(timer_open)CloseDevice((struct IORequest *)timer);
 if(timer)DeleteIORequest((struct IORequest *)timer);
 if(timer_port)DeleteMsgPort(timer_port);
 if(frame){WaitBlit();FreeBitMap(frame);}
 if(window){
  struct ColorMap *map=window->WScreen->ViewPort.ColorMap;
  for(int i=PENS-1;i>=0;i--)if(pen[i]>=0)ReleasePen(map,pen[i]);
  CloseWindow(window);
 }
 if(GfxBase)CloseLibrary((struct Library *)GfxBase);
 if(IntuitionBase)CloseLibrary((struct Library *)IntuitionBase);
}
int main(int argc,char **argv){
 int smoke=argc>1&&!strcmp(argv[1],"SMOKE"),running=1,paused=0;
 unsigned tick=0;
 for(int i=0;i<PENS;i++)pen[i]=-1;
 GfxBase=(struct GfxBase *)OpenLibrary("graphics.library",39);
 IntuitionBase=(struct IntuitionBase *)OpenLibrary("intuition.library",39);
 if(!GfxBase||!IntuitionBase)goto failed;
 window=OpenWindowTags(NULL,WA_Width,192,WA_Height,210,WA_MinWidth,115,WA_MinHeight,115,
   WA_MaxWidth,320,WA_MaxHeight,360,WA_Title,(ULONG)"Christmas Tree",
   WA_DragBar,TRUE,WA_DepthGadget,TRUE,WA_CloseGadget,TRUE,WA_SizeGadget,TRUE,
   WA_SimpleRefresh,TRUE,WA_Activate,TRUE,
   WA_IDCMP,IDCMP_CLOSEWINDOW|IDCMP_NEWSIZE|IDCMP_REFRESHWINDOW|IDCMP_RAWKEY,TAG_DONE);
 if(!window)goto failed;
 for(int i=0;i<PENS;i++){
  pen[i]=ObtainBestPen(window->WScreen->ViewPort.ColorMap,colours[i][0],colours[i][1],colours[i][2],
                      OBP_Precision,PRECISION_IMAGE,TAG_DONE);
 }
 InitRastPort(&scratch);
 timer_port=CreateMsgPort();
 if(timer_port)timer=(struct timerequest *)CreateIORequest(timer_port,sizeof(*timer));
 if(!timer||OpenDevice(TIMERNAME,UNIT_VBLANK,(struct IORequest *)timer,0))goto failed;
 timer_open=1;paint(0);request_tick();
 ULONG window_mask=1UL<<window->UserPort->mp_SigBit,timer_mask=1UL<<timer_port->mp_SigBit;
 while(running){
  ULONG signals=Wait(window_mask|timer_mask|SIGBREAKF_CTRL_C);
  if(signals&SIGBREAKF_CTRL_C)break;
  struct IntuiMessage *msg;
  while((msg=(struct IntuiMessage *)GetMsg(window->UserPort))){
   ULONG class=msg->Class;UWORD code=msg->Code;
   ReplyMsg((struct Message *)msg);
   if(class==IDCMP_CLOSEWINDOW||(class==IDCMP_RAWKEY&&code==0x45)){running=0;break;}
   if(class==IDCMP_RAWKEY&&code==0x40)paused=!paused;
   if(class==IDCMP_REFRESHWINDOW){BeginRefresh(window);paint(tick);EndRefresh(window,TRUE);}
   if(class==IDCMP_NEWSIZE)paint(tick);
  }
  if(running&&(signals&timer_mask)&&CheckIO((struct IORequest *)timer)){
   WaitIO((struct IORequest *)timer);timer_pending=0;
   if(!paused)paint(++tick);
   if(smoke&&tick>=8)break;
   request_tick();
  }
 }
 if(smoke)printf("Christmas Tree frames=%u\n",tick);
 cleanup();return 0;
failed:
 cleanup();puts("Christmas Tree needs an AmigaOS 3.x public screen and timer.device.");return 20;
}
