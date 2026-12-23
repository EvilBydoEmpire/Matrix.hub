// Lamp studies: slow, sparse patterns for a matrix that glows all day. Dark is
// the default and light the event, and every cell stands alone, so shapes are
// cells and lines rather than gradients. warmth runs from −1 on a winter night
// to +1 on a summer afternoon and leans their colours slightly.
namespace {
int lampId=-1,lampW=0,lampH=0;
bool lampStarted=false;
float lampCarry=FIRST_CARRY;
uint32_t lampSeed=1;
// Lamp patterns play on without the hourly restart, so their time never grows
// in a float: a track keeps whole knots apart from the fraction past the last
// one, and angles wrap at a full turn. A month in, they move as smoothly as in
// their first second.
struct LampTrack{
 int32_t knot;float u;
 void advance(float by){u+=by;const int whole=floorInt(u);knot+=whole;u-=whole;}
};
inline void turnLampAngle(float& angle,float by){angle+=by;angle-=FAST_TAU*floorInt(angle*(1.f/FAST_TAU));}
LampTrack lampTracks[7];
float lampTurns[2];
// A slow wander in −1..1: a quadratic B-spline through hashed knots, whose
// adjacent spans share value and slope, so it never holds or kinks.
float lampDrift(const LampTrack& track,uint32_t salt){
 const float u=track.u,left=.5f*(1.f-u)*(1.f-u),right=.5f*u*u;
 const uint32_t key=salt+uint32_t(track.knot);
 return 2.f*(left*hashUnit(key)+(1.f-left-right)*hashUnit(key+1u)+right*hashUnit(key+2u))-1.f;
}
// The ember scale: 1 glows at the palette's highlight, a third at its body, and
// below that a cell dims away.
PIXEL_INLINE inline uint16_t lampEmber(const uint16_t pal[256],float heat,float lean){
 const float over=(heat-.35f)*(1.f/.65f);
 return over<0.f?paletteColorAt(pal,.25f+lean,fastSqrt(heat*(1.f/.35f)))
                :paletteColorAt(pal,.25f+lean+.25f*min(1.f,over));
}
PIXEL_INLINE inline float lampEase(float u){return u*u*(3.f-2.f*u);}

// Lava Lamp: only the wax. A blob rests half under the floor until it is hot
// enough to rise, drags a neck behind it, cools as it climbs, rests under the
// cap and sinks back red. Each landing brings a new release heat and place, so
// some blobs stall halfway and the lamp never repeats.
struct LampBlob{float x,y,vy,tail,heat,size,release,home,rate,phase,presence;};
constexpr int LAMP_BLOBS=6;
LampBlob lampBlobs[LAMP_BLOBS];
void startLavaLamp(int count){
 for(int i=0;i<LAMP_BLOBS;i++){
  auto&b=lampBlobs[i];
  b.home=b.x=.18f+.64f*fract(.5f+i*.618034f);
  b.y=b.tail=fract(.35f+i*.445f);b.vy=0;b.heat=i&1?.4f:.8f;
  b.size=.85f+.3f*randomUnit(lampSeed);b.release=.66f+.26f*randomUnit(lampSeed);
  b.rate=.05f+.06f*randomUnit(lampSeed);b.phase=randomUnit(lampSeed)*2.f*PI;b.presence=i<count;
 }
}
void renderLavaLamp(uint16_t W,uint16_t H,float dt,const uint8_t p[],const uint16_t pal[256],
 float warmth,PatternflowPixelWriter writer,void* context){
 const int count=2+p[1]*4/100;
 if(!lampStarted){startLavaLamp(count);lampStarted=true;}
 const float speed=.2f+1.6f*unit(p[0])*unit(p[0]),radius=mapControl(p[1],.13f,.18f);
 for(int tick=fixedSteps(lampCarry,dt,60);tick>0;tick--){
  const float h=speed*(1.f/60);
  for(int i=0;i<LAMP_BLOBS;i++){
   auto&b=lampBlobs[i];
   // Blobs beyond the count melt away and return without a jump.
   b.presence+=((i<count?1.f:0.f)-b.presence)*min(1.f,h*.4f);
   const float r=radius*b.size,top=r*.35f,bottom=1.f+r*.4f;
   if(b.y>=bottom&&b.heat<b.release){b.heat+=h*.24f*(1.05f-b.heat);b.vy=0;}
   else if(b.y<=top&&b.heat>.32f){b.heat-=h*.2f*b.heat;b.vy=0;}
   else{
    b.heat-=h*.015f*b.heat;
    b.vy+=h*(-(b.heat-.5f)*.9f-2.f*b.vy);
    b.y+=h*b.vy;
    if(b.y<top)b.y=top;
    if(b.y>bottom){b.y=bottom;b.release=.66f+.26f*randomUnit(lampSeed);b.home=.18f+.64f*randomUnit(lampSeed);}
   }
   b.tail+=(b.y-b.tail)*min(1.f,h*.75f);
   turnLampAngle(b.phase,h*b.rate*2.f*PI);
   b.x+=(b.home+.05f*smoothSin(b.phase)-b.x)*min(1.f,h*.15f);
  }
 }
 // A blob's field reaches 1 at its radius and ends at twice it; a smaller one
 // trails behind as the neck.
 const float merge=mapControl(p[2],1.3f,.6f),edge=radius*H*1.1f;
 float cx[LAMP_BLOBS*2],cy[LAMP_BLOBS*2],reach[LAMP_BLOBS*2],heat[LAMP_BLOBS*2];int balls=0;
 for(const auto&b:lampBlobs)if(b.presence>.05f)for(int neck=0;neck<2;neck++){
  const float r=radius*b.size*H*b.presence*(neck?.62f:1.f);
  cx[balls]=b.x*W-.5f;cy[balls]=(neck?b.tail:b.y)*H-.5f;reach[balls]=1.f/(4.f*r*r);
  heat[balls]=clamp01((b.heat-.35f)*2.2f);balls++;
 }
 const float lean=.02f*warmth;
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){
  float field=0,warm=0;
  for(int i=0;i<balls;i++){
   const float dx=x-cx[i],dy=y-cy[i],q=1.f-(dx*dx+dy*dy)*reach[i];
   if(q>0.f){const float w=q*q*(1.f/.5625f);field+=w;warm+=w*heat[i];}
  }
  const float wax=clamp01((field-merge)*edge+.5f);
  if(wax<=0.f)continue;
  // Hot wax burns yellow through; cooled wax keeps only an orange heart.
  const float core=clamp01((field-merge)*.8f),hot=warm*fastReciprocal(field);
  writer(context,x,y,lampEmber(pal,wax*(.3f+.5f*hot+.35f*core),lean));
 }
}

// Last Light: thin streaks of cloud at a few heights, lit from below by a sun
// already gone. The streaks drift, the low ones slowest, and catch gold only
// while they cross its glow.
void renderLastLight(uint16_t W,uint16_t H,float dt,const uint8_t p[],const uint16_t pal[256],
 float warmth,PatternflowPixelWriter writer,void* context){
 constexpr int STREAKS=6;
 constexpr float HEIGHT[STREAKS]={.08f,.33f,.53f,.67f,.8f,.93f};  // Closer together towards the horizon.
 const float step=dt*mapControl(p[0],.02f,.5f);
 for(int k=0;k<STREAKS;k++)lampTracks[k].advance(step*(1.25f-.8f*HEIGHT[k]));
 lampTracks[STREAKS].advance(step*.3f);
 const float sun=.5f+.34f*lampDrift(lampTracks[STREAKS],0xC52B17D9u),cover=mapControl(p[1],.8f,.35f),spread=mapControl(p[2],.3f,.8f);
 const int thick=max(1,H/20);
 const float invW=1.f/W,lean=.02f*warmth;
 for(int k=0;k<STREAKS;k++){
  // Low streaks lie long and near the glow, high ones break up at its rim.
  const float knots=(4.6f-2.2f*HEIGHT[k])*invW,sharp=.9f/knots,reach=1.f/(spread*(.35f+.65f*HEIGHT[k]));
  const int top=roundInt(HEIGHT[k]*(H-1)-(thick-1)*.5f);
  for(int x=0;x<W;x++){
   const float s=x*knots+lampTracks[k].u;const int knot=floorInt(s);const float u=lampEase(s-knot);
   const uint32_t key=uint32_t(lampTracks[k].knot+knot)+uint32_t(k)*0x10001u;
   const float a=hashUnit(key),cloud=clamp01((a+(hashUnit(key+1u)-a)*u-cover)*sharp);
   if(cloud<=0.f)continue;
   const float away=((x+.5f)*invW-sun)*reach,glow=1.f-away*away;
   if(glow<=0.f)continue;
   const uint16_t color=lampEmber(pal,cloud*glow*(.55f+.55f*HEIGHT[k]),lean);
   for(int t=0;t<thick;t++)writer(context,x,top+t,color);
  }
 }
}

// Smoulder: a glow eats its way through paper. It spreads from cell to cell as
// the paper lets it, so its edge is ragged and it often dies on its own; a few
// cells keep glowing behind it. Later the paper is whole again.
// A cell holds its age in ticks in the low 11 bits, 0 for whole paper, and how
// often it has been renewed above them.
constexpr int SMOULDER_HZ=20,SMOULDER_HOT=SMOULDER_HZ*6;  // Ticks a burning cell can light others.
constexpr uint16_t SMOULDER_AGE=2047;
float smoulderWait=0;
struct SmoulderPaper{float burns,ember,length;};
PIXEL_INLINE inline SmoulderPaper smoulderPaper(int cell,uint16_t state){
 const uint32_t key=uint32_t(cell)*31u+uint32_t(state>>11)*7919u;
 return {hashUnit(key),hashUnit(key+0x5000000u),hashUnit(key+0x9000000u)};
}
void renderSmoulder(uint16_t W,uint16_t H,float dt,const uint8_t p[],const uint16_t pal[256],
 float warmth,PatternflowPixelWriter writer,void* context){
 if(!claimCanvas(602,W,H,[]{smoulderWait=0;}))return;
 // Larger panels burn in larger cells.
 const int block=max(1,min(W,H)/28),columns=(W+block-1)/block,rows=(H+block-1)/block,cells=columns*rows;
 const float tempo=mapControl(p[0],.25f,2.4f),fuel=mapControl(p[1],.6f,.96f),embers=mapControl(p[2],0.f,.3f);
 auto burning=[&](const SmoulderPaper& paper) PIXEL_INLINE {
  return paper.ember<embers?SMOULDER_HZ*(9.f+13.f*paper.length):SMOULDER_HZ*(3.4f+1.6f*paper.length);};
 for(int tick=fixedSteps(lampCarry,dt,SMOULDER_HZ*tempo);tick>0;tick--){
  int fronts=0;
  for(int y=0,i=0;y<rows;y++)for(int x=0;x<columns;x++,i++){
   const uint16_t state=canvas[i],age=state&SMOULDER_AGE;
   if(age){
    const SmoulderPaper paper=smoulderPaper(i,state);
    // Paper heals a good while after it went dark.
    canvas[i]=age>burning(paper)+SMOULDER_HZ*(24.f+24.f*paper.length)?uint16_t((state&~SMOULDER_AGE)+2048):uint16_t(state+1);
    fronts+=age<SMOULDER_HOT;
    continue;
   }
   const SmoulderPaper paper=smoulderPaper(i,state);
   float hot=0;
   for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){
    if((!dx&&!dy)||x+dx<0||x+dx>=columns||y+dy<0||y+dy>=rows)continue;
    const int a=canvas[i+dy*columns+dx]&SMOULDER_AGE;
    if(a>SMOULDER_HZ&&a<SMOULDER_HOT)hot+=dx&&dy?.3f:1.f;
   }
   if(hot<=0.f||randomUnit(lampSeed)>=hot*(.014f+.022f*paper.length))continue;
   // Paper that will not burn only chars: it stays dark and heals with the rest,
   // so every fire leaves new paper behind and none is the last.
   if(paper.burns>fuel)canvas[i]=state+max(SMOULDER_HOT,int(burning(paper))+1);
   else{canvas[i]=state+1;fronts++;}
  }
  // Once a glow has died, another starts somewhere after a dark pause.
  if(fronts)smoulderWait=1.f+2.5f*randomUnit(lampSeed);
  else if((smoulderWait-=1.f/SMOULDER_HZ)<=0.f){
   // It catches wherever the most paper is whole.
   int widest=-1,start=0;
   for(int attempt=0;attempt<8;attempt++){
    const int i=int(randomUnit(lampSeed)*cells),x=i%columns,y=i/columns;int whole=0;
    if((canvas[i]&SMOULDER_AGE)||smoulderPaper(i,canvas[i]).burns>fuel)continue;
    for(int v=max(0,y-3);v<=min(rows-1,y+3);v++)for(int u=max(0,x-3);u<=min(columns-1,x+3);u++)whole+=!(canvas[v*columns+u]&SMOULDER_AGE);
    if(whole>widest){widest=whole;start=i;}
   }
   if(widest>0)canvas[start]++;
  }
 }
 const float lean=.02f*warmth;
 for(int row=0,i=0;row<rows;row++)for(int column=0;column<columns;column++,i++){
  const uint16_t state=canvas[i];const int age=state&SMOULDER_AGE;
  if(!age)continue;
  const SmoulderPaper paper=smoulderPaper(i,state);const float life=burning(paper);
  if(age>=life)continue;
  const float left=1.f-age*fastReciprocal(life),caught=min(1.f,age*(1.2f/SMOULDER_HZ));
  // The edge burns yellow and cools to nothing; an ember drops to red and stays.
  const float glow=paper.ember<embers?.34f*min(1.f,left*3.f)+.66f*clamp01(1.f-age*(1.f/(SMOULDER_HZ*3.f))):left;
  const uint16_t color=lampEmber(pal,caught*glow,lean);
  const int left0=column*block,top0=row*block;
  for(int y=top0;y<min(int(H),top0+block);y++)for(int x=left0;x<min(int(W),left0+block);x++)writer(context,x,y,color);
 }
}

// Undertow: surf at night. One bright edge washes up, stalls, breaks up and
// slides back beneath the next, and leaves foam that fades on the sand.
// Heat lies on the shared canvas, 65535 at its brightest.
void renderUndertow(uint16_t W,uint16_t H,float dt,const uint8_t p[],const uint16_t pal[256],
 float warmth,PatternflowPixelWriter writer,void* context){
 if(!claimCanvas(603,W,H,[]{lampTracks[0]={0,.12f};}))return;
 const float tempo=mapControl(p[0],.25f,2.2f),reach=mapControl(p[1],.35f,.95f),foam=mapControl(p[2],0.f,.4f);
 const int thick=max(1,H/20);
 const float invW=1.f/W,invThick=1.f/thick;
 // Foam and tears come in grains as thick as the edge.
 auto grain=[&](int at) PIXEL_INLINE {return uint32_t((at+.5f)*invThick);};
 for(int tick=fixedSteps(lampCarry,dt,60*tempo);tick>0;tick--){
  lampTracks[0].advance(1.f/(60*13.f));
  const uint32_t wave=uint32_t(lampTracks[0].knot);
  for(int y=0;y<H;y++){
   const uint32_t row=grain(y)*W;
   for(int x=0;x<W;x++){
    uint16_t& cell=canvas[y*W+x];
    if(!cell)continue;
    // Wet sand dries at once, foam only slowly once it has settled.
    const bool settled=cell<26000&&hashUnit((row+grain(x))*131u+wave*7u)<foam;
    const int dried=int(cell)-(settled?45:cell<20000?1800:1200);
    cell=dried>0?dried:0;
   }
  }
  // This wave, and the one before it still running out underneath.
  for(int older=0;older<2;older++){
   const float age=lampTracks[0].u+older;const uint32_t key=(wave-older)*16u;
   if(age>1.55f)continue;
   const bool rising=age<.4f;
   const float run=rising?1.f-(1.f-age*2.5f)*(1.f-age*2.5f):1.f-lampEase((age-.4f)*(1.f/1.15f));
   const float height=reach*(.62f+.38f*hashUnit(key)),bend=.16f*reach;
   const float a=FAST_TAU*hashUnit(key+1u),b=FAST_TAU*hashUnit(key+2u);
   const float wide=FAST_TAU*(.7f+.5f*hashUnit(key+3u))*invW,narrow=FAST_TAU*(1.6f+.8f*hashUnit(key+4u))*invW;
   const float light=rising?1.f:.36f+.5f*run*run,torn=rising?0.f:.75f*clamp01((age-.45f)*2.2f);
   for(int x=0;x<W;x++){
    const float rim=run*(height+bend*(smoothSin(a+x*wide)+.6f*smoothSin(b+x*narrow)))-.03f;
    if(rim<=0.f)continue;
    // The edge tears open as it runs out.
    const float whole=clamp01((hashUnit(key*64u+grain(x))-torn)*6.f+1.f);
    const float line=H-rim*H,share=line-floorInt(line);
    auto wet=[&](int y,float heat) PIXEL_INLINE {
     if(y<0||y>=H)return;
     const int h=int(heat*65535.f);uint16_t& cell=canvas[y*W+x];if(h>cell)cell=h;};
    wet(floorInt(line),light*whole*(1.f-share));
    for(int t=1;t<thick;t++)wet(floorInt(line)+t,light*whole);
    wet(floorInt(line)+thick,light*whole*share);
   }
  }
 }
 const float lean=.02f*warmth;
 for(int y=0;y<H;y++)for(int x=0;x<W;x++)
  if(const uint16_t cell=canvas[y*W+x])writer(context,x,y,lampEmber(pal,cell*(1.f/65535.f),lean));
}

// Pinhole Suns: every gap in a swaying canopy projects an image of one sun in
// eclipse onto the dark ground, so all images are the same crescent, and turn
// together as the moon creeps round. Light lies on the shared canvas, 8192 for
// a whole sun.
constexpr int SUN_GAPS=4;
// Shares of the panel. Between them, even the largest images stay whole and keep
// a dark cell apart.
constexpr float SUN_RADIUS=.185f,SUN_SWAY=.05f,SUN_EDGE=.2335f,SUN_SCATTER=.026f;
float sunGapLife[SUN_GAPS]{};      // 0..1 through one opening and closing of a gap.
uint16_t sunGapBorn[SUN_GAPS]{};   // How often each gap has closed and reopened elsewhere.
int8_t sunGapQuarter[SUN_GAPS]{};  // The quarter of the panel it opened in, −1 while closed.
CanvasPoint sunGapHome[SUN_GAPS]{};
// Reopens a gap in a quarter of its own.
void openSunGap(int gap){
 const uint32_t key=0x20000000u+uint32_t(sunGapBorn[gap]*SUN_GAPS+gap)*4u;
 auto taken=[&](int quarter){for(int i=0;i<SUN_GAPS;i++)if(i!=gap&&sunGapQuarter[i]==quarter)return true;return false;};
 int quarter=hashUnit(key)*4;while(taken(quarter))quarter=(quarter+1)&3;
 sunGapQuarter[gap]=quarter;
 const float x=SUN_EDGE+SUN_SCATTER*hashUnit(key+1u),y=SUN_EDGE+SUN_SCATTER*hashUnit(key+2u);
 sunGapHome[gap]={quarter&1?1.f-x:x,quarter&2?1.f-y:y};
}
void resetPinholeSuns(){
 for(int i=0;i<SUN_GAPS;i++){sunGapBorn[i]=0;sunGapQuarter[i]=-1;}
 lampTurns[0]=lampTurns[1]=0;
 for(auto&t:lampTracks)t={0,.4f};
}
void renderPinholeSuns(uint16_t W,uint16_t H,float dt,const uint8_t p[],const uint16_t pal[256],
 float warmth,PatternflowPixelWriter writer,void* context){
 if(!claimCanvas(604,W,H,[]{resetPinholeSuns();lampStarted=false;}))return;
 memset(canvas,0,W*H*sizeof(uint16_t));
 const float size=min(W,H),breeze=dt*mapControl(p[0],.15f,2.2f);
 turnLampAngle(lampTurns[0],breeze*.13f);
 lampTracks[0].advance(breeze*.06f);lampTracks[1].advance(breeze*.16f);lampTracks[2].advance(breeze*.13f);
 const float radius=mapControl(p[1],.11f,SUN_RADIUS)*size,give=SUN_SWAY*size;
 const int gaps=1+p[2]*(SUN_GAPS-1)/100;
 if(!lampStarted){
  // Golden-ratio spacing: at any moment some gaps are open and some are turning.
  for(int i=0;i<gaps;i++){sunGapLife[i]=fract(.3f+.618034f*i);openSunGap(i);}
  lampStarted=true;
 }
 // The moon never leaves the sun: it hangs off centre and creeps round it, and
 // a small one passing near the middle leaves a ring.
 const float moon=mapControl(p[3],.5f,1.05f),off=.44f+.2f*lampDrift(lampTracks[0],0x3000000u);
 const float moonX=smoothCos(lampTurns[0])*off,moonY=smoothSin(lampTurns[0])*off;
 // The canopy sways as one, and every image shows the same sun.
 const float inverse=1.f/radius,crisp=radius*.62f;
 const float swayX=give*lampDrift(lampTracks[1],7u),swayY=give*lampDrift(lampTracks[2],0x700u);
 for(int i=0;i<SUN_GAPS;i++){
  // Leaves close each gap and open another elsewhere, every gap at its own pace.
  // One too many closes early and stays closed until it is wanted again.
  const bool closed=sunGapQuarter[i]<0;
  if(closed&&i>=gaps)continue;
  if(!closed){
   if(i>=gaps&&sunGapLife[i]<5.f/6)sunGapLife[i]=1.f-min(1.f/6,sunGapLife[i]);
   sunGapLife[i]+=breeze*(1.f/40.f)*(.7f+.6f*hashUnit(0x10000000u+i));
  }
  if(closed||sunGapLife[i]>=1.f){
   sunGapLife[i]=0;sunGapBorn[i]++;sunGapQuarter[i]=-1;
   if(i>=gaps)continue;
   openSunGap(i);
  }
  const float life=sunGapLife[i],opening=lampEase(clamp01(life*6.f)*clamp01((1.f-life)*6.f));
  if(opening<=0.f)continue;
  const float cx=W*sunGapHome[i].x-.5f+swayX,cy=H*sunGapHome[i].y-.5f+swayY;
  const float gain=opening*8192.f;
  const int x0=max(0,floorInt(cx-radius-1)),x1=min(int(W)-1,floorInt(cx+radius)+2);
  const int y0=max(0,floorInt(cy-radius-1)),y1=min(int(H)-1,floorInt(cy+radius)+2);
  for(int y=y0;y<=y1;y++){
   const float v=(y-cy)*inverse,mv=v-moonY;
   for(int x=x0;x<=x1;x++){
    const float u=(x-cx)*inverse,mu=u-moonX;
    // Both rims cross from light to dark within about a cell.
    const float sunlit=clamp01((1.f-u*u-v*v)*crisp+.5f),bitten=clamp01((moon*moon-mu*mu-mv*mv)*crisp+.5f);
    uint16_t& cell=canvas[y*W+x];
    cell=max(int(cell),int(sunlit*(1.f-bitten)*gain));
   }
  }
 }
 const float lean=.02f*warmth;
 for(int y=0;y<H;y++)for(int x=0;x<W;x++)
  if(const uint16_t cell=canvas[y*W+x])writer(context,x,y,lampEmber(pal,cell*(.8f/8192.f),lean));
}

// Night Windows: a tower block after dark. Lamps come on where people are,
// follow them from room to room and go off when they leave or sleep, so the
// house fills in the evening and all but empties by four. Now and then someone
// climbs the stairs, landing light by landing light.
constexpr int HOUSE_FLOORS=12,FLAT_ROOMS=4;  // At most.
constexpr int8_t ROOM_DARK=-1;
struct LampFlat{float left,faded;int8_t room,before;};  // Seconds to the next move, how far the last one has faded, rooms lit.
LampFlat lampFlats[HOUSE_FLOORS*2];
struct LampStairs{float wait,at;int8_t floor,way;}lampStairs;
// The share of flats with someone up at an hour of the day.
float lampAwake(float hour){
 auto around=[&](float peak,float width){float d=fabsf(hour-peak);d=min(d,24.f-d)/width;return d<1.f?lampEase(1.f-d):0.f;};
 return .07f+.73f*around(20.5f,5.5f)+.55f*around(7.f,2.5f)+.12f*around(13.f,6.f);
}
void renderNightWindows(uint16_t W,uint16_t H,float dt,const uint8_t p[],const uint16_t pal[256],
 float warmth,float day,PatternflowPixelWriter writer,void* context){
 // Windows are two units wide with a unit of wall around them. The stairs run
 // up one column, with a flat on either side of every floor.
 const int unit16=max(1,min(W,H)/16),columns=W/unit16,floors=min(HOUSE_FLOORS,H/unit16/2);
 const int leftRooms=min(FLAT_ROOMS,columns*2/15),stairs=leftRooms*3,rightRooms=min(FLAT_ROOMS,(columns-stairs-1)/3);
 const float pace=mapControl(p[0],.2f,3.2f),residents=mapControl(p[1],.3f,1.4f),fade=mapControl(p[2],2.f,.25f);
 auto choose=[&](int flat){
  // Some rise early and some sit up late.
  float hour=day*24.f+3.f*(hashUnit(uint32_t(flat)+0x4400u)-.5f);hour-=24.f*floorInt(hour*(1.f/24.f));
  // One never sleeps, so the house never looks switched off.
  const bool up=flat==5||randomUnit(lampSeed)<lampAwake(hour)*residents;const float room=randomUnit(lampSeed);
  return up?int8_t(room*(flat&1?rightRooms:leftRooms)):ROOM_DARK;
 };
 if(!lampStarted){
  for(int i=0;i<HOUSE_FLOORS*2;i++)lampFlats[i]={70.f*randomUnit(lampSeed),9.f,choose(i),ROOM_DARK};
  lampStairs={4.f,0.f,-1,1};lampStarted=true;
 }
 for(int tick=fixedSteps(lampCarry,dt,30);tick>0;tick--){
  const float h=pace*(1.f/30);
  for(int i=0;i<floors*2;i++){
   auto&f=lampFlats[i];
   f.faded=min(9.f,f.faded+fade*(1.f/30));
   if((f.left-=h)>0.f)continue;
   f.left+=15.f+75.f*randomUnit(lampSeed);
   const int8_t next=choose(i);
   if(next!=f.room)f={f.left,0.f,next,f.room};
  }
  // Someone comes home or goes out, and the landings light up around them.
  if(lampStairs.floor<0){
   if((lampStairs.wait-=h)<=0.f)
    lampStairs={20.f+45.f*randomUnit(lampSeed),0.f,int8_t(1+randomUnit(lampSeed)*(floors-1)),int8_t(randomUnit(lampSeed)<.6f?1:-1)};
  }else if((lampStairs.at+=min(1.2f,.35f+.35f*pace)*(1.f/30))>lampStairs.floor+3.f)lampStairs.floor=-1;
 }
 const float lean=.02f*warmth;
 auto light=[&](int column,int floor,int wide,float heat){
  if(heat<=.01f)return;
  const uint16_t color=lampEmber(pal,heat,lean);
  const int top=H-(floor*2+1)*unit16-(H-floors*2*unit16+unit16)/2;
  for(int y=0;y<unit16;y++)for(int x=0;x<wide*unit16;x++)
   if(top+y>=0&&column*unit16+x<W)writer(context,column*unit16+x,top+y,color);
 };
 for(int i=0;i<floors*2;i++){
  const auto&f=lampFlats[i];const int first=i&1?stairs+2:0;
  // Each home has its own lamp, from candle red to amber.
  const float lamp=.34f+.66f*hashUnit(uint32_t(i)*3u+0x7700u),t=f.faded;
  if(f.room!=ROOM_DARK)light(first+f.room*3,i/2,2,lamp*lampEase(clamp01(t)));
  // The old lamp stays on a moment longer than its owner.
  if(f.before!=ROOM_DARK)light(first+f.before*3,i/2,2,lamp*lampEase(clamp01(2.4f-t)));
 }
 if(lampStairs.floor>=0)for(int k=0;k<=lampStairs.floor;k++){
  const float since=lampStairs.at-(lampStairs.way>0?k:lampStairs.floor-k);
  light(stairs,k,1,.4f*lampEase(clamp01(since))*lampEase(clamp01(3.f-since)));
 }
}

// Wick: one candle in a dark room. The flame stands on its wick, leans with the
// draught, sinks and stretches again over several seconds, and lights only the
// rim of the wax beneath it.
float wickSize=0,wickDraught=0;  // They ease towards their controls.
void renderWick(uint16_t W,uint16_t H,float dt,const uint8_t p[],const uint16_t pal[256],
 float warmth,PatternflowPixelWriter writer,void* context){
 const float target=unit(p[1]),draught=unit(p[2]);
 if(!lampStarted){lampTracks[0]={0,.45f};lampTracks[1]={0,.2f};lampTracks[2]={0,.7f};wickSize=target;wickDraught=draught;lampStarted=true;}
 const float step=mapControl(p[0],.08f,.9f)*(1.f/60);
 for(int tick=fixedSteps(lampCarry,dt,60);tick>0;tick--){
  lampTracks[0].advance(step);lampTracks[1].advance(step*1.7f);lampTracks[2].advance(step*2.9f);
  wickSize+=(target-wickSize)*(1.f/120);wickDraught+=(draught-wickDraught)*(1.f/120);
 }
 // Units are sixteenths of the panel. The flame ends at the wick, a dark gap
 // above the wax, which stands on the panel's lower edge.
 const float size=min(W,H)*(1.f/16),inverse=1.f/size,middle=(W-1)*.5f+.5f*size,lean=.02f*warmth;
 const float breath=.5f+.5f*lampDrift(lampTracks[1],9829u);
 const float tall=(5.f+5.f*wickSize)*(.8f+.32f*breath),wide=(1.5f+1.4f*wickSize)*(1.06f-.12f*breath);
 const float bend=(5.f*lampDrift(lampTracks[0],1069u)+1.6f*lampDrift(lampTracks[2],77u))*(.2f+1.6f*wickDraught),foot=H*inverse-5.f;
 for(int y=0;y<H;y++){
  const float up=(foot-(y+.5f)*inverse+.5f)*(1.f/tall);  // 0 at the wick, 1 at the tip.
  if(up<=0.f||up>=1.f)continue;
  // A teardrop, widest low down, drawn to a point that the draught carries off.
  const float half=wide*(up<.28f?.45f+.55f*lampEase(up*(1.f/.28f)):1.f-lampEase((up-.28f)*(1.f/.72f))*.95f);
  const float axis=middle+bend*up*up*size;
  for(int x=0;x<W;x++){
   const float across=fabsf(x-axis)*inverse,cover=clamp01(half-across+.5f);
   if(cover<=0.f)continue;
   // Brightest at its heart, dim round the wick, red along the edge.
   const float core=clamp01((half-across)*(1.f/wide)*1.3f),rise=clamp01(.3f+up*3.f);
   writer(context,x,y,lampEmber(pal,cover*rise*(.3f+.8f*core)*(.84f+.16f*breath),lean));
  }
 }
 // The wick smoulders in the gap; the wax drinks a little of the light at its
 // rim and is lost in the dark below.
 for(int y=max(0,int(H-5.5f*size));y<H;y++){
  const float below=(y+.5f)*inverse-(H*inverse-4.f);
  for(int x=0;x<W;x++){
   const float across=fabsf(x-middle)*inverse;
   const float glow=below<0.f?(below>-1.f&&across<.6f?.34f:0.f):across<2.6f?(.62f+.18f*breath)*(1.f-.2f*across)-.28f*below:0.f;
   if(glow>.03f)writer(context,x,y,lampEmber(pal,glow,lean));
  }
 }
}

// Cinders: six embers on a black hearth. A draught crosses it now and then and
// shows only in what it moves: each ember in its path kindles, rolls a few cells
// downwind and cools where it lands. Then everything rests.
constexpr int CINDER_COUNT=6;
struct Cinder{int8_t at[2],travel,depth;}cinders[CINDER_COUNT];  // On a 16×16 hearth.
int cinderAxis=0;
float cinderPeriod=1;
void renderCinders(uint16_t W,uint16_t H,float dt,const uint8_t p[],const uint16_t pal[256],
 float warmth,PatternflowPixelWriter writer,void* context){
 const int side=(min(W,H)+15)/16;
 const float stride=max(3.f,2.1f*side),lag=.55f;  // Seconds per cell, and until the draught reaches the next.
 auto blow=[&]{
  const int a=randomUnit(lampSeed)<.5f?0:1;int way=randomUnit(lampSeed)<.5f?1:-1,sum=0;
  for(const auto&c:cinders)sum+=c.at[a];
  // It comes from the crowded side, so the embers never pile up at an edge.
  if(sum>8.5f*CINDER_COUNT)way=-1;
  if(sum<6.5f*CINDER_COUNT)way=1;
  cinderAxis=a;cinderPeriod=0;
  for(auto&c:cinders){
   c.depth=way>0?c.at[a]:15-c.at[a];int room=min(3,14-c.depth);
   // Two dark cells stay between an ember and the next one's place.
   for(const auto&other:cinders){
    const int ahead=way*(other.at[a]-c.at[a]);
    if(ahead>0&&abs(other.at[1-a]-c.at[1-a])<3)room=min(room,ahead-3);
   }
   const int steps=room>0?1+int(randomUnit(lampSeed)*room):0;
   c.travel=way*steps;cinderPeriod=max(cinderPeriod,lag*c.depth+stride*steps);
  }
  cinderPeriod+=6.f+3.f*randomUnit(lampSeed);
 };
 if(!lampStarted){
  constexpr int8_t START[CINDER_COUNT][2]={{2,5},{4,13},{6,2},{7,9},{10,12},{12,4}};
  for(int i=0;i<CINDER_COUNT;i++)cinders[i]={{START[i][0],START[i][1]},0,0};
  blow();lampStarted=true;
 }
 LampTrack& gust=lampTracks[0];
 const float step=(.35f+.6f*unit(p[0])+1.4f*unit(p[0])*unit(p[0]))*(1.f/60);
 for(int tick=fixedSteps(lampCarry,dt,60);tick>0;tick--){
  const int32_t before=gust.knot;
  gust.advance(step/cinderPeriod);
  if(gust.knot!=before){for(auto&c:cinders)c.at[cinderAxis]+=c.travel;blow();}
 }
 const int a=cinderAxis;
 const float along=((a?H:W)-side)*(1.f/15),across=((a?W:H)-side)*(1.f/15),rest=mapControl(p[1],.5f,1.f);
 for(const auto&c:cinders){
  // It kindles before it moves and cools after landing.
  const float t=gust.u*cinderPeriod-lag*c.depth,duration=stride*abs(c.travel);
  const float heat=lampEase(clamp01(.5f*t))*(1.f-lampEase(clamp01((t-2.f)/(duration+2.f))));
  const float roll=duration>0.f?lampEase(clamp01((t-1.f)/duration)):0.f;
  const int from=roundInt(c.at[a]*along),row=roundInt(c.at[1-a]*across);
  const float place=from+(roundInt((c.at[a]+c.travel)*along)-from)*roll;
  const int first=floorInt(place);const float past=place-first;
  for(int i=0;i<=side;i++){
   const float cover=i==0?1.f-past:i==side?past:1.f;
   if(cover<=0.f)continue;
   // Colours are sRGB, so the root keeps an ember as bright between two cells.
   const uint16_t color=paletteColorAt(pal,.275f+.2f*heat+.02f*warmth,(rest+(1.f-rest)*heat)*fastSqrt(cover));
   for(int j=0;j<side;j++)writer(context,a?row+j:first+i,a?first+i:row+j,color);
  }
 }
}

// Tendril: one thin line grows out of the dark behind a glowing tip, wanders in
// loose curves and winds into a curl. It cools to red where it lies, then dies
// back from its root while the next sets out far from what is left of it.
// Heat lies on the shared canvas, 65535 at its brightest.
constexpr int TENDRIL_ROOM=72;  // Points a line can hold.
// In sixteenths of the panel: the longest line and its final curl; how far
// behind the tip a cell kindles, stays yellow and then cools to red; how long a
// grown line rests, how ragged its dying end is and how long a cell takes to die.
constexpr float TENDRIL_REACH=46,TENDRIL_COIL=12,TENDRIL_KINDLE=3,TENDRIL_GLOW=4,TENDRIL_COOLING=8;
constexpr float TENDRIL_REST=5,TENDRIL_FRAY=4,TENDRIL_DIE=3;
constexpr float TENDRIL_DECAY=1.4f;  // It dies back this much faster than it grew.
struct Tendril{
 float x,y,angle;    // Where the line is laid out, three points ahead of its tip, in pixels.
 float hand,tight;   // The way it favours turning, and how sharply it turns now.
 LampTrack bend;     // Its wandering curvature, a knot every seven sixteenths.
 uint32_t salt;
 float walked;       // Pixels since the last point.
 float shown,after;  // Points grown into view, and sixteenths it could have grown since it stopped.
 uint8_t count;      // Points laid out; none in a free slot.
 bool growing,succeeded;
 uint16_t path[TENDRIL_ROOM];  // Points in quarter pixels, x below y.
}tendrils[2];
void renderTendril(uint16_t W,uint16_t H,float dt,const uint8_t p[],const uint16_t pal[256],
 float warmth,PatternflowPixelWriter writer,void* context){
 if(!claimCanvas(608,W,H,[]{lampStarted=false;}))return;
 // Up to 31 pixels the line is a chain of single cells, a point each; a larger
 // panel draws a round brush through one point a sixteenth.
 const float size=min(W,H)*(1.f/16);const bool brush=size>=2.f;
 const float gap=brush?size:1.f,perUnit=size/gap,invPerUnit=gap/size;
 const float pace=.3f+3.7f*unit(p[0])*unit(p[0]);
 const float target=min(mapControl(p[1],14.f,TENDRIL_REACH)*perUnit,TENDRIL_ROOM-4.f);
 const float curl=mapControl(p[2],.14f,.5f),coil=mapControl(p[2],.15f,.5f);
 const float margin=3.f*size,invMargin=1.f/margin,farX=W-1-margin,farY=H-1-margin;
 const float ds=.5f/size,invCoil=1.f/(TENDRIL_COIL*perUnit);
 // A line starts inside the margin, at the candidate farthest from what is left
 // of the line before it, and sets out across the middle of the panel.
 auto sow=[&](Tendril& t,const Tendril* old){
  float widest=-1;
  for(int attempt=0;attempt<6;attempt++){
   const float x=margin+(farX-margin)*randomUnit(lampSeed);
   const float y=margin+(farY-margin)*randomUnit(lampSeed);
   float room=1e9f;
   if(old)for(int i=old->count/2;i<old->count;i++){
    const float dx=x-(old->path[i]&255)*.25f,dy=y-(old->path[i]>>8)*.25f;
    room=min(room,dx*dx+dy*dy);
   }
   if(room>widest){widest=room;t.x=x;t.y=y;}
  }
  const float aimX=(W-1)*(.35f+.3f*randomUnit(lampSeed));
  const float aimY=(H-1)*(.35f+.3f*randomUnit(lampSeed));
  t.angle=fastAtan2(aimY-t.y,aimX-t.x);
  const float side=randomUnit(lampSeed)<.5f?-1.f:1.f;
  t.hand=side*(.15f+.25f*randomUnit(lampSeed));
  t.bend.knot=int32_t(nextRandom(lampSeed)>>8);t.bend.u=randomUnit(lampSeed);
  t.salt=nextRandom(lampSeed);
  t.tight=t.walked=t.shown=t.after=0;t.count=0;t.growing=true;t.succeeded=false;
 };
 // Lays out the next point, half a pixel at a time.
 auto extend=[&](Tendril& t){
  for(int step=0;step<32;step++){
   t.bend.advance(ds*(1.f/7));
   const float wander=1.5f*lampDrift(t.bend,t.salt)+t.hand;
   // Its last stretch winds up the way it favours.
   const float late=clamp01(1.f-(target-t.count)*invCoil);
   float bend=curl*1.6f*wander/(1.f+fabsf(wander))+(t.hand<0.f?-coil:coil)*late;
   bend=constrain(bend,-.5f,.5f);
   // Near an edge it turns back inside by the shorter way, or on as it was
   // turning where it meets the edge head-on.
   const float pushX=t.x<margin?(margin-t.x)*invMargin:t.x>farX?(farX-t.x)*invMargin:0.f;
   const float pushY=t.y<margin?(margin-t.y)*invMargin:t.y>farY?(farY-t.y)*invMargin:0.f;
   const float hx=smoothCos(t.angle),hy=smoothSin(t.angle);
   const float across=hx*pushY-hy*pushX,into=-(hx*pushX+hy*pushY);
   const float way=fabsf(across)>.2f*(fabsf(pushX)+fabsf(pushY))?across:bend;
   bend=constrain(bend+.7f*(across+(into>0.f?(way<0.f?-into:into):0.f)),-.75f,.75f);
   t.tight=fabsf(bend);
   turnLampAngle(t.angle,bend*ds);
   t.x=constrain(t.x+.5f*hx,0.f,W-1.f);t.y=constrain(t.y+.5f*hy,0.f,H-1.f);
   uint16_t point;
   if(brush){
    if((t.walked+=.5f)<gap)continue;
    t.walked-=gap;point=uint16_t(roundInt(t.x*4.f)|roundInt(t.y*4.f)<<8);
   }else{
    point=uint16_t(roundInt(t.x)*4|roundInt(t.y)*4<<8);
    if(t.count&&point==t.path[t.count-1])continue;
    // A cell that only cuts a corner gives way, so the line stays one cell thin.
    if(t.count>1){
     const uint16_t before=t.path[t.count-2];
     if(abs((point&255)-(before&255))<=4&&abs((point>>8)-(before>>8))<=4){t.path[t.count-1]=point;continue;}
    }
   }
   t.path[t.count++]=point;return;
  }
  // Held against an edge, it repeats its last point rather than stall.
  t.path[t.count]=t.path[t.count-1];t.count++;
 };
 if(!lampStarted){
  for(auto&t:tendrils)t={};
  // The pattern opens on a line already part grown.
  sow(tendrils[0],nullptr);tendrils[0].shown=.45f*target;lampStarted=true;
 }
 const float invSetOut=1.f/(3.f*perUnit),invSettle=1.f/(5.f*perUnit);
 for(int tick=fixedSteps(lampCarry,dt,60);tick>0;tick--){
  const float h=pace*(1.f/60);
  for(int k=0;k<2;k++){
   Tendril& t=tendrils[k];
   if(t.growing){
    while(t.count<target&&t.count<t.shown+3.f)extend(t);
    // It sets out gently, slows through tight turns and settles into its end.
    const float ahead=max(target,float(t.count))-t.shown;
    t.shown=min(float(t.count),t.shown+h*perUnit*(.4f+.6f*clamp01(t.shown*invSetOut))
      *(.3f+.7f*clamp01(ahead*invSettle))*(1.f-.3f*min(1.f,2.f*t.tight)));
    if(t.count>=target&&t.shown>=t.count){t.growing=false;t.after=0;}
   }else if(t.count){
    t.after+=h;
    const float front=(t.after-TENDRIL_REST)*TENDRIL_DECAY,length=t.count*invPerUnit;
    if(front>=length+TENDRIL_FRAY+TENDRIL_DIE)t.count=0;
    // The next line sets out once this one is nearly half gone.
    else if(!t.succeeded&&front>=.45f*length&&!tendrils[1-k].growing&&!tendrils[1-k].count){
     t.succeeded=true;sow(tendrils[1-k],&t);
    }
   }
  }
 }
 memset(canvas,0,W*H*sizeof(uint16_t));
 auto mark=[&](int x,int y,float heat) PIXEL_INLINE {
  if(x<0||y<0||x>=W||y>=H)return;
  const int h=int(heat*65535.f);uint16_t& at=canvas[y*W+x];if(h>at)at=h;
 };
 const float reach=.45f*size+.5f;const int stamps=int(size)+1;const float invStamps=1.f/stamps;
 for(const auto&t:tendrils){
  const float front=(t.after-TENDRIL_REST)*TENDRIL_DECAY;
  // The heat of the line at a point along it.
  auto glow=[&](float at) PIXEL_INLINE {
   const float place=at*invPerUnit,age=t.shown*invPerUnit-place+t.after;
   if(age<=0.f)return 0.f;
   float heat=min(1.f,age*(1.f/TENDRIL_KINDLE))
     *(.35f+.65f*clamp01((TENDRIL_GLOW+TENDRIL_COOLING-age)*(1.f/TENDRIL_COOLING)));
   // It dies back from the root, each sixteenth of it in its own time.
   if(front>0.f)heat*=1.f-clamp01((front-place-TENDRIL_FRAY*hashUnit(t.salt+uint32_t(place)))*(1.f/TENDRIL_DIE));
   return heat;
  };
  if(!brush){
   for(int i=0;i<t.count&&i<t.shown;i++)mark((t.path[i]&255)>>2,t.path[i]>>10,glow(i));
   continue;
  }
  for(int i=1;i<t.count&&i-1<t.shown;i++){
   const float ax=(t.path[i-1]&255)*.25f,ay=(t.path[i-1]>>8)*.25f;
   const float bx=(t.path[i]&255)*.25f,by=(t.path[i]>>8)*.25f;
   for(int s=0;s<stamps;s++){
    const float u=s*invStamps,heat=glow(i-1+u);
    if(heat<=0.f)continue;
    const float x=ax+(bx-ax)*u,y=ay+(by-ay)*u;
    for(int py=floorInt(y-reach)+1;py<=floorInt(y+reach);py++)for(int px=floorInt(x-reach)+1;px<=floorInt(x+reach);px++){
     const float dx=px-x,dy=py-y;
     mark(px,py,heat*clamp01(reach-fastSqrt(dx*dx+dy*dy)));
    }
   }
  }
 }
 const float lean=.02f*warmth;
 for(int y=0;y<H;y++)for(int x=0;x<W;x++)
  if(const uint16_t heat=canvas[y*W+x])writer(context,x,y,lampEmber(pal,heat*(1.f/65535.f),lean));
}

void resetLampPattern(){
 lampId=-1;lampW=lampH=0;lampStarted=false;lampCarry=FIRST_CARRY;lampSeed=0x2C1B3C6D;
 for(auto&t:lampTracks)t={0,0};
 for(auto&a:lampTurns)a=0;
}
void renderLampPattern(uint8_t id,uint16_t W,uint16_t H,float dt,const uint8_t p[],
 const uint16_t pal[256],float warmth,float day,PatternflowPixelWriter writer,void* context){
 if(lampId!=id||lampW!=W||lampH!=H){resetLampPattern();lampId=id;lampW=W;lampH=H;}
 switch(id){
  case 0:renderLavaLamp(W,H,dt,p,pal,warmth,writer,context);break;
  case 1:renderLastLight(W,H,dt,p,pal,warmth,writer,context);break;
  case 2:renderSmoulder(W,H,dt,p,pal,warmth,writer,context);break;
  case 3:renderUndertow(W,H,dt,p,pal,warmth,writer,context);break;
  case 4:renderPinholeSuns(W,H,dt,p,pal,warmth,writer,context);break;
  case 5:renderNightWindows(W,H,dt,p,pal,warmth,day,writer,context);break;
  case 6:renderWick(W,H,dt,p,pal,warmth,writer,context);break;
  case 7:renderCinders(W,H,dt,p,pal,warmth,writer,context);break;
  case 8:renderTendril(W,H,dt,p,pal,warmth,writer,context);break;
 }
}
}
