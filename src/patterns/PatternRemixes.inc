// Remixes. Harmonic Canon and Chladni Resonance derive from Patternflow works
// and are CC-BY-SA-4.0; Satin and Infinite Squares develop this project's native
// renderers. docs/THIRD_PARTY_NOTICES.md credits them. Integrated clocks keep
// their motion frame-rate independent.
namespace {
float remixClock=0;
void resetRemixPattern(){remixClock=0;}

void renderRemixPattern(uint8_t id,uint16_t W,uint16_t H,float dt,const uint8_t p[4],
 const uint16_t pal[256],PatternflowPixelWriter writer,void* context){
 if(!claimCanvas(id,W,H,resetRemixPattern))return;
 memset(canvas,0,W*H*sizeof(uint16_t));
 const int speedParam=id==1?2:0;
 const float speed=mapControl(p[speedParam],.08f,1.8f);
 remixClock+=dt*speed;
 // No clock wrap: discontinuous modulo breaks independent harmonic phases.
 const float t=remixClock,cx=(W-1)*.5f,cy=(H-1)*.5f,ih=1.f/H;
 auto paint=[&](int x,int y,float hue,float light) PIXEL_INLINE {canvas[y*W+x]=paletteColorAt(pal,hue,light);};
 auto rotated=[&](float x,float y,float cs,float sn,float ox,float oy){return CanvasPoint{ox+x*cs-y*sn,oy+x*sn+y*cs};};
 switch(id){
 case 0:{ // Harmonic Canon: differential harmonic canon, satin trails, orbiting pearls.
  const int voices=scaledCount(p[1],6,24,4,min(W,H)/64.f),tails=3+p[3]*23/100;
  const float radius=H*mapControl(p[2],.18f,.47f),span=mapControl(p[3],.015f,.33f);
  CanvasPoint last={cx,cy};
  for(int i=0;i<voices;i++){
   float k=(i+1.f)/voices,r=radius*(.18f+.82f*k),freq=1.f+i*.1618f;
   const uint16_t color=pal[phaseByte(k*220.f+t*2.f)];CanvasPoint prev{};
   for(int j=tails;j>=0;j--){
    float age=j/(float)tails,tt=t-age*span,phase=tt*freq*2.f*PI+i*.55f;
    float bend=tt*.381966f+i*.1f;
    CanvasPoint q={cx+r*(fastCos(phase)*.87f+fastSin(bend)*.12f),
      cy+r*(fastSin(phase*1.618034f)*.78f+fastCos(bend)*.12f)};
    const float alpha=(1-age)*(1-age)*.92f+.025f;
    if(j<tails)canvasLine(prev,q,color,alpha);prev=q;
    if(j==0){if(i)canvasLine(last,q,color,.14f);last=q;
     canvasPoint(q.x,q.y,color,1.5f);canvasPoint(q.x-.35f,q.y-.35f,pal[(uint8_t)(k*220+14)],.8f);}
   }
  }break;
 }
 case 1:{ // Chladni Resonance: separable resonant modes with antialiased nodes.
  // Mode ranges shrink with the panel, so nodal lines stay about four pixels apart.
  const float modes=min(1.f,min(W,H)/64.f);
  const float n=1.f+roundf(unit(p[0])*6.f*modes);
  float m=2.f+roundf(unit(p[1])*8.f*modes);if(m==n)m+=1.f;
  const float nextN=n+1.f,nextM=m+2.f+(n+1.f==m+2.f?1.f:0.f);
  const float morph=.5f+.5f*fastSin(t*.72f),blend=morph*morph*(3.f-2.f*morph);
  const float linewidth=mapControl(p[3],.6f,2.4f)*ih;
  float a[64],b[64],c[64],d[64],e[64],f[64],g[64],h[64];
  for(int x=0;x<W;x++){float u=(x-cx)*2.f*ih;
   a[x]=fastCos(n*PI*u);b[x]=fastCos(m*PI*u);c[x]=fastCos(nextN*PI*u);g[x]=fastCos(nextM*PI*u);}
  for(int y=0;y<H;y++){float v=(y-cy)*2.f*ih;
   d[y]=fastCos(n*PI*v);e[y]=fastCos(m*PI*v);f[y]=fastCos(nextN*PI*v);h[y]=fastCos(nextM*PI*v);}
  const float inverseWidth=1.f/(linewidth*(n+m)*2.f+.04f);
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){
   float first=a[x]*e[y]-b[x]*d[y],second=c[x]*h[y]-g[x]*f[y];
   float field=first+(second-first)*blend;
   float ridge=clamp01(1.f-fabsf(field)*inverseWidth);ridge*=ridge;
   float energy=.7f+.3f*fastSin(polarRadius[y*W+x]*12.f-t*1.8f);
   paint(x,y,.12f+polarRadius[y*W+x]*.8f+blend*.13f,.025f+ridge*(.64f+.3f*energy));
  }break;
 }
 case 3:{ // Satin: a checker woven on warped fabric, antialiased across its cell edges.
  const float cells=mapControl(p[1],min(16.f,max(5.f,min(W,H)/3.2f)),3.f),warp=unit(p[2]),fold=unit(p[3]);
  float row[64],col[64];
  for(int y=0;y<H;y++)row[y]=fastSin((y-cy)*ih*7.f-t*.9f);
  for(int x=0;x<W;x++)col[x]=fastSin((x-cx)*ih*6.f+t*.65f);
  const float edge=min(.4f,cells*ih*.65f),invEdge=1.f/max(.01f,edge);
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){
   float X=(x-cx)*ih,Y=(y-cy)*ih,r=polarRadius[y*W+x];
   float wave=fastSin(r*13.f-t*1.7f);
   float u=(X+row[y]*warp*.17f+wave*warp*.10f)*cells+t*.18f;
   float v=(Y+col[x]*warp*.15f-wave*warp*.08f)*cells-t*.11f;
   int a=floorInt(u),b=floorInt(v);float fu=u-a,fv=v-b;
   float eu=min(fu,1-fu)*invEdge,ev=min(fv,1-fv)*invEdge;
   float cover=clamp01(min(eu,ev));
   float highlight=.65f+fold*.25f*(row[y]*col[x]+wave*.45f);
   float light=((a+b)&1)?(.035f+.065f*fold):(.22f+cover*.73f)*highlight;
   // The fabric drifts around the palette's body and highlight.
   paint(x,y,.32f+Y*.17f+wave*.12f+t*.015f,light);
  }break;
 }
 case 7:{ // Infinite Squares: squares accelerate towards the viewer and corkscrew in layers.
  int count=scaledCount(p[1],5,20,3,min(W,H)/64.f);float twist=unit(p[2]),weight=mapControl(p[3],.8f,2.8f);
  float progress=t*.6f,phase=fract(progress),serial=floorf(progress);
  for(int i=0;i<count;i++){
   float depth=(i+phase)/count;
   float size=H*(.016f+depth*depth*1.04f),angle=twist*(depth*depth*2.8f+fastSin(t*.24f)*.45f);
   float ox=cx+fastSin(t*.39f-depth*1.8f)*H*.075f*twist;
   float oy=cy+fastCos(t*.31f-depth*1.3f)*H*.075f*twist;
   float cs=fastCos(angle),sn=fastSin(angle);
   CanvasPoint q[4]={rotated(-size,-size,cs,sn,ox,oy),rotated(size,-size,cs,sn,ox,oy),
    rotated(size,size,cs,sn,ox,oy),rotated(-size,size,cs,sn,ox,oy)};
   float light=clamp01(depth*5.f)*(.5f+.5f*depth);
   uint16_t color=pal[(uint8_t)((int)((serial-i)*27.f)&255)];
   for(int e=0;e<4;e++)canvasLine(q[e],q[(e+1)&3],color,light,weight);
  }break;
 }
 }
 flushCanvas(writer,context);
}
} // namespace
