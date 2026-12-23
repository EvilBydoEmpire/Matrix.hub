// One RGB565 canvas for the renderers that build a frame before writing it. One
// of them owns it at a time, and it is allocated only while its owner plays.
namespace {
uint16_t* canvas=nullptr;
// Its owner: remixes by their own index, Whitney +100, advanced studies +200,
// Nova +300, Pong Wars 500 and lamps 600 + their index.
int canvasOwner=-1,canvasW=0,canvasH=0;
void releaseCanvas(){free(canvas);canvas=nullptr;canvasOwner=-1;}
// Claims the canvas for owner at W×H and reports whether it is ready. Another
// owner or size starts it over, cleared, and calls restart; a failed allocation
// records no owner, so the next frame tries again.
template<class Restart> bool claimCanvas(int owner,uint16_t W,uint16_t H,Restart restart){
 if(canvas&&canvasOwner==owner&&canvasW==W&&canvasH==H)return true;
 releaseCanvas();
 canvas=(uint16_t*)calloc(W*H,sizeof(uint16_t));
 if(!canvas)return false;
 canvasOwner=owner;canvasW=W;canvasH=H;restart();
 return true;
}
void flushCanvas(PatternflowPixelWriter writer,void* context){
 for(int y=0;y<canvasH;y++)for(int x=0;x<canvasW;x++)writer(context,x,y,canvas[y*canvasW+x]);
}
inline uint8_t phaseByte(float v){return (uint8_t)(int32_t)v;}
struct CanvasPoint{float x,y;};

// Lighten blending of sub-pixel coverage, so overlapping saturated strands keep
// their colours instead of adding up to white.
IRAM_ATTR void canvasInk(int x,int y,uint16_t color,float coverage){
 if(x<0||y<0||x>=canvasW||y>=canvasH||coverage<=0)return;
 const uint16_t scaled=scale565(color,coverage),old=canvas[y*canvasW+x];
 canvas[y*canvasW+x]=(max(old&0xF800,scaled&0xF800))|
   (max(old&0x07E0,scaled&0x07E0))|(max(old&0x001F,scaled&0x001F));
}
// Source-over blending of sub-pixel coverage, so a dark colour shows over a
// light one and overlapping colours stay distinct.
IRAM_ATTR void canvasOver(int x,int y,uint16_t color,float coverage){
 if(x<0||y<0||x>=canvasW||y>=canvasH||coverage<=0)return;
 const int a=min(256,(int)(coverage*256.f)),inverse=256-a;
 const uint16_t old=canvas[y*canvasW+x];
 int r=(((color>>11)*a+(old>>11)*inverse)+128)>>8;
 int g=((((color>>5)&63)*a+((old>>5)&63)*inverse)+128)>>8;
 int b=(((color&31)*a+(old&31)*inverse)+128)>>8;
 canvas[y*canvasW+x]=(r<<11)|(g<<5)|b;
}
IRAM_ATTR void canvasPoint(float x,float y,uint16_t color,float power){
 int ix=floorInt(x),iy=floorInt(y);float fx=x-ix,fy=y-iy;
 canvasInk(ix,iy,color,power*(1-fx)*(1-fy));canvasInk(ix+1,iy,color,power*fx*(1-fy));
 canvasInk(ix,iy+1,color,power*(1-fx)*fy);canvasInk(ix+1,iy+1,color,power*fx*fy);
}
template<void (*Ink)(int,int,uint16_t,float)=canvasInk>
void canvasLine(CanvasPoint a,CanvasPoint b,uint16_t color,float power,float width=1.f){
 // Clip before stepping, including at extreme zoom/tunnel depth.
 float dx=b.x-a.x,dy=b.y-a.y,lo=0,hi=1;
 auto clip=[&](float p,float q){if(fabsf(p)<1e-8f)return q>=0;float u=q/p;
   if(p<0){if(u>hi)return false;lo=max(lo,u);}else{if(u<lo)return false;hi=min(hi,u);}return true;};
 if(!clip(-dx,a.x+2)||!clip(dx,canvasW+1-a.x)||!clip(-dy,a.y+2)||!clip(dy,canvasH+1-a.y))return;
 b={a.x+hi*dx,a.y+hi*dy};a={a.x+lo*dx,a.y+lo*dy};dx=b.x-a.x;dy=b.y-a.y;
 if(max(fabsf(dx),fabsf(dy))<.3f){
  int ix=floorInt(a.x),iy=floorInt(a.y);float fx=a.x-ix,fy=a.y-iy;
  Ink(ix,iy,color,power*(1-fx)*(1-fy));Ink(ix+1,iy,color,power*fx*(1-fy));
  Ink(ix,iy+1,color,power*(1-fx)*fy);Ink(ix+1,iy+1,color,power*fx*fy);return;
 }
 // Analytic, variable-width Wu rasterisation: two to four coverage samples per
 // pixel along the major axis.
 const bool steep=fabsf(dy)>fabsf(dx);
 if(steep){float tmp=a.x;a.x=a.y;a.y=tmp;tmp=b.x;b.x=b.y;b.y=tmp;}
 if(a.x>b.x){CanvasPoint tmp=a;a=b;b=tmp;}
 float slope=(b.y-a.y)/(b.x-a.x),half=width*.5f*fastSqrt(1.f+slope*slope);
 int start=floorInt(a.x),end=(int)ceilf(b.x);
 float row=a.y+(start-a.x)*slope;
 for(int major=start;major<=end;major++,row+=slope){
  float fade=power*clamp01(major-a.x+.5f)*clamp01(b.x-major+.5f);
  int top=floorInt(row-half),bottom=(int)ceilf(row+half);
  for(int minor=top;minor<=bottom;minor++){
   float coverage=fade*clamp01(half+.5f-fabsf(minor-row));
   if(steep)Ink(minor,major,color,coverage);else Ink(major,minor,color,coverage);
  }
 }
}
void canvasQuad(const CanvasPoint p[4],uint16_t color){
 float minimum=p[0].y,maximum=minimum;
 for(int i=1;i<4;i++){minimum=min(minimum,p[i].y);maximum=max(maximum,p[i].y);}
 for(int y=max(0,(int)ceilf(minimum));y<=min(canvasH-1,(int)floorf(maximum));y++){
  float left=1e6f,right=-1e6f;
  for(int i=0;i<4;i++){const auto&a=p[i];const auto&b=p[(i+1)&3];
   if((a.y<=y&&b.y>y)||(b.y<=y&&a.y>y)){float x=a.x+(y-a.y)*(b.x-a.x)/(b.y-a.y);left=min(left,x);right=max(right,x);}}
  if(left>right)continue;
  int start=max(0,(int)ceilf(left)),end=min(canvasW-1,(int)floorf(right));
  for(int x=start;x<=end;x++)canvas[y*canvasW+x]=color;
 }
}
}
