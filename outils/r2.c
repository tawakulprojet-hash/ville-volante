#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define W 1440
#define H 2560
#define FPS 30
typedef struct{float x,y,z;}V;
static float zb[W*H]; static unsigned char fb[W*H*3],out[(W)*(H)*3];
static V cam,cr,cu,cf; static float FOC;
static float fogc[3],fogd,amb[3],sun[3]; static V sd;
static int npl; static V pl[8]; static float plc[8][3],plr[8];
static V add(V a,V b){return (V){a.x+b.x,a.y+b.y,a.z+b.z};}
static V sub(V a,V b){return (V){a.x-b.x,a.y-b.y,a.z-b.z};}
static V mul(V a,float s){return (V){a.x*s,a.y*s,a.z*s};}
static float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static V cross(V a,V b){return (V){a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static V nrm(V a){return mul(a,1/sqrtf(dot(a,a)+1e-9f));}
static void look(V p,V t,float fov){cam=p;cf=nrm(sub(t,p));cr=nrm(cross(cf,(V){0,1,0}));cu=cross(cr,cf);FOC=(H*.5f)/tanf(fov*.5f*3.14159f/180);}
/* triangle in camera space, colour per vertex */
typedef struct{V p;float c[3];}P;
static void raster(P a,P b,P c){
 P v[3]={a,b,c};float sx[3],sy[3],iz[3];
 for(int i=0;i<3;i++){iz[i]=1/v[i].p.z;sx[i]=W*.5f+v[i].p.x*iz[i]*FOC;sy[i]=H*.5f-v[i].p.y*iz[i]*FOC;}
 float ar=(sx[1]-sx[0])*(sy[2]-sy[0])-(sy[1]-sy[0])*(sx[2]-sx[0]); if(fabsf(ar)<1e-6f)return;
 int x0=floorf(fminf(sx[0],fminf(sx[1],sx[2]))),x1=ceilf(fmaxf(sx[0],fmaxf(sx[1],sx[2])));
 int y0=floorf(fminf(sy[0],fminf(sy[1],sy[2]))),y1=ceilf(fmaxf(sy[0],fmaxf(sy[1],sy[2])));
 if(x0<0)x0=0;if(y0<0)y0=0;if(x1>W-1)x1=W-1;if(y1>H-1)y1=H-1;
 for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){
  float px=x+.5f,py=y+.5f;
  float w0=((sx[2]-sx[1])*(py-sy[1])-(sy[2]-sy[1])*(px-sx[1]))/ar;
  float w1=((sx[0]-sx[2])*(py-sy[2])-(sy[0]-sy[2])*(px-sx[2]))/ar;
  float w2=1-w0-w1; if(w0<-1e-5f||w1<-1e-5f||w2<-1e-5f)continue;
  float z=w0*iz[0]+w1*iz[1]+w2*iz[2]; int k=y*W+x; if(z<=zb[k])continue; zb[k]=z;
  for(int j=0;j<3;j++){float q=(w0*v[0].c[j]*iz[0]+w1*v[1].c[j]*iz[1]+w2*v[2].c[j]*iz[2])/z;fb[k*3+j]=q>255?255:q<0?0:q;}
 }
}
static void tri(V a,V b,V c,V n,const float*col,float em){
 V w[3]={a,b,c};P in[3],o[6];int m=0;
 for(int i=0;i<3;i++){
  float L[3];
  if(em>0){for(int j=0;j<3;j++)L[j]=em;}
  else{float d=fmaxf(0,dot(n,sd));for(int j=0;j<3;j++)L[j]=amb[j]*(.75f+.25f*n.y)+sun[j]*d;
   for(int l=0;l<npl;l++){V t=sub(pl[l],w[i]);float r=sqrtf(dot(t,t));float f=1-r/plr[l];if(f<=0)continue;float nd=.35f+.65f*fmaxf(0,dot(n,mul(t,1/(r+1e-4f))));for(int j=0;j<3;j++)L[j]+=plc[l][j]*f*f*nd;}}
  V r=sub(w[i],cam);in[i].p=(V){dot(r,cr),dot(r,cu),dot(r,cf)};
  float dist=sqrtf(dot(r,r)),f=1-expf(-dist*fogd*(em>0?.3f:1));
  for(int j=0;j<3;j++)in[i].c[j]=col[j]*L[j]*(1-f)+fogc[j]*f;
 }
 const float N=.15f;
 for(int i=0;i<3;i++){P p=in[i],q=in[(i+1)%3];int a1=p.p.z>N,b1=q.p.z>N;
  if(a1)o[m++]=p;
  if(a1!=b1){float t=(N-p.p.z)/(q.p.z-p.p.z);P r;r.p=add(p.p,mul(sub(q.p,p.p),t));for(int j=0;j<3;j++)r.c[j]=p.c[j]+(q.c[j]-p.c[j])*t;o[m++]=r;}}
 for(int i=1;i+1<m;i++)raster(o[0],o[i],o[i+1]);
}
/* oriented box: centre, size, yaw, roll */
static V gp={0,0,0};static float groll=0;
static V rot(V v,float yaw,float roll){
 float c=cosf(roll),s=sinf(roll);v=(V){v.x*c-v.y*s,v.x*s+v.y*c,v.z};
 c=cosf(yaw);s=sinf(yaw);return (V){v.x*c+v.z*s,v.y,-v.x*s+v.z*c};}
static void boxR(float x,float y,float z,float sx,float sy,float sz,float yaw,float roll,float r,float g,float b,float em){
 float col[3]={r,g,b};V c={x,y,z};
 static const int F[6][4]={{1,3,7,5},{0,4,6,2},{2,6,7,3},{0,1,5,4},{4,5,7,6},{0,2,3,1}};
 static const V N[6]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
 V p[8];for(int i=0;i<8;i++){V v={(i&1?.5f:-.5f)*sx,(i&2?.5f:-.5f)*sy,(i&4?.5f:-.5f)*sz};p[i]=add(c,rot(v,yaw,roll));
  if(groll!=0)p[i]=add(gp,rot(sub(p[i],gp),0,groll));}
 for(int f=0;f<6;f++){V n=rot(N[f],yaw,roll);if(groll!=0)n=rot(n,0,groll);
  if(dot(n,sub(cam,p[F[f][0]]))<=0)continue;
  tri(p[F[f][0]],p[F[f][1]],p[F[f][2]],n,col,em);tri(p[F[f][0]],p[F[f][2]],p[F[f][3]],n,col,em);}
}
#define box(x,y,z,sx,sy,sz,r,g,b) boxR(x,y,z,sx,sy,sz,0,0,r,g,b,0)
#define glow(x,y,z,sx,sy,sz,r,g,b) boxR(x,y,z,sx,sy,sz,0,0,r,g,b,1.15f)
static float rnd(int a){unsigned u=a*2654435761u;u^=u>>15;u*=2246822519u;u^=u>>13;return (u&0xffffff)/16777216.f;}
static void chain(V a,V b,float s,int brk,float open){
 V d=sub(b,a);float len=sqrtf(dot(d,d));int n=len/(s*1.5f);V u=nrm(d);
 float yaw=atan2f(u.x,u.z);(void)yaw;
 for(int i=0;i<n;i++){V p=add(a,mul(d,(i+.5f)/n));
  float roll=atan2f(-u.x,u.y);
  float gap=0;if(brk>=0&&i==brk)gap=open;
  float t=s*.28f,hw=s*.55f,hh=s;
  float ya=(i&1)?1.5708f:0;
  V q[4]={{-hw,0,0},{hw,0,0},{0,hh,0},{0,-hh,0}};
  for(int k=0;k<4;k++){V o=q[k];
   float c=cosf(ya),sn=sinf(ya);o=(V){o.x*c,o.y,-o.x*sn};
   c=cosf(roll);sn=sinf(roll);o=(V){o.x*c-o.y*sn,o.x*sn+o.y*c,o.z};
   V w=add(p,o);if(gap>0)w=add(w,mul(q[k],gap*1.6f));
   float sx=k<2?t:(i&1?t:hw*2+t), sy=k<2?hh*2:t, sz=k<2?t:(i&1?hw*2+t:t);
   if(gap>0&&open>.05f) boxR(w.x,w.y,w.z,sx,sy,sz,0,roll+gap*(k-1.5f),255,140,50,1.2f);
   else boxR(w.x,w.y,w.z,sx,sy,sz,0,roll,88,84,92,0);}
 }
}
static float brow=-.25f;static void person(float x,float y,float z,float yaw,float arm,float head,const float*sh,int hat){
 #define PB(dx,dy,dz,a,b,c,R,G,B,ro) {V o=rot((V){dx,dy,dz},yaw,0);boxR(x+o.x,y+o.y,z+o.z,a,b,c,yaw,ro,R,G,B,0);}
 PB(-.17f,.3f,0,.28f,.6f,.3f,58,52,70,0) PB(.17f,.3f,0,.28f,.6f,.3f,58,52,70,0)
 PB(0,.95f,0,.72f,.72f,.4f,sh[0],sh[1],sh[2],0)
 /* arms raised by 'arm' */
 for(int s=-1;s<=1;s+=2){float a=arm*3.0f;float ax=s*.48f;
  V sh0={ax,1.22f,0};V dir={0,-cosf(a),sinf(a)};
  for(int k=0;k<6;k++){V p=add(sh0,mul(dir,.05f+k*.11f));V o=rot(p,yaw,0);
   boxR(x+o.x,y+o.y,z+o.z,.22f,.17f,.22f,yaw,0,k<4?sh[0]:235,k<4?sh[1]:184,k<4?sh[2]:140,0);}}
 float hy=1.66f+head*.03f,hz=-head*.05f;
 PB(0,hy,hz,.62f,.6f,.56f,235,184,140,0)
 PB(0,hy+.33f,hz-.02f,.68f,.18f,.62f,hat?200:72,hat?50:44,hat?48:32,0)
 PB(0,hy+.05f,hz-.27f,.68f,.5f,.14f,hat?150:72,hat?40:44,hat?40:32,0)
 for(int s=-1;s<=1;s+=2){PB(s*.14f,hy+.04f,hz+.285f,.13f,.15f,.02f,250,250,250,0)
  PB(s*.13f,hy+.035f+head*.025f,hz+.3f,.07f,.09f,.02f,35,30,40,0)
  PB(s*.14f,hy+.165f,hz+.29f,.17f,.04f,.02f,60,38,30,s*brow)}
 PB(0,hy-.16f,hz+.285f,.18f,.045f,.02f,130,60,55,0)
}
static void island(float t,int chains){
 /* rock */
 for(int l=0;l<9;l++){float s=20-l*2.1f;box(0,-1-l*1.6f,0,s,1.7f,s,112-l*7,90-l*6,86-l*5);
  for(int k=0;k<10;k++){float a=rnd(l*31+k)*6.283f,q=1+rnd(l*17+k+5)*2.2f;
   box(cosf(a)*s*.5f,-1-l*1.6f-rnd(k+l)*1.2f,sinf(a)*s*.5f,q,q*1.3f,q,104-l*6,84-l*5,82-l*4);}}
 box(0,.05f,0,20.6f,.5f,20.6f,120,190,96);
 for(int i=0;i<34;i++){float x=-8.5f+rnd(i)*17,z=-8.5f+rnd(i+99)*17;
  if(x>0&&x<7&&z>2&&z<9)continue;
  float h=2+rnd(i+7)*6*(1-fmaxf(fabsf(x),fabsf(z))/14),w=1+rnd(i+3)*.9f;
  box(x,h*.5f,z,w,h,w,240,232,214);
  box(x,h+.15f,z,w*1.15f,.3f,w*1.15f,236,184,64);
  box(x,h+.6f,z,w*.55f,.7f,w*.55f,236,184,64);
  for(float y=.8f;y<h-.3f;y+=.8f){glow(x,y,z+w*.51f,w*.6f,.3f,.02f,255,214,130);glow(x+w*.51f,y,z,.02f,.3f,w*.6f,255,214,130);glow(x-w*.51f,y,z,.02f,.3f,w*.6f,255,214,130);}}
 /* pool + garden */
 box(3.5f,.35f,5.5f,6,.2f,5.4f,238,236,230); glow(3.5f,.47f,5.5f,5.2f,.08f,4.6f,80,196,224);
 for(int i=0;i<22;i++){float x=-9.3f+rnd(i+200)*18.6f,z=(i&1)?9.3f:-9.3f;box(x,.8f,z,.25f,1,.25f,120,82,56);box(x,1.6f,z,1,1,1,70,150,80);box(x,2.2f,z,.6f,.5f,.6f,92,172,90);}
}
static void clouds(float t,float y,int n,float spread,float r,float g,float b){
 for(int i=0;i<n;i++){float x=(rnd(i+500)-.5f)*spread+t*.6f,z=(rnd(i+900)-.5f)*spread,s=3+rnd(i+1300)*7,yy=y+rnd(i+40)*3;
  box(x,yy,z,s*1.8f,s*.35f,s,r,g,b);box(x+s*.3f,yy+s*.25f,z,s,s*.35f,s*.7f,r,g,b);box(x-s*.6f,yy+s*.1f,z+s*.3f,s*.8f,s*.3f,s*.8f,r,g,b);}
}
static void deck(float t){
 box(0,-.25f,-2,16,.5f,18,92,66,50);
 for(int i=-8;i<8;i++)box(i+.5f,.01f,-2,.06f,.02f,18,54,38,30);
 box(0,4,-8,16,9,1,70,54,58); box(-7,4,-2,1,9,14,64,48,52); box(7,4,-2,1,9,14,64,48,52);
 for(int i=-6;i<=6;i+=3){box(i,4,-7.4f,.45f,8,.3f,96,70,52);}
 for(int k=0;k<3;k++){box(-5.8f,.8f+k*1.5f,-3,1.6f,.18f,5,110,78,52);box(-5.8f,1.02f+k*1.5f,-3,1.4f,.25f,4.6f,150,130,110);}
 for(int i=0;i<3;i++){float x=-4+i*4;box(x,5.3f,-4,.05f,1.6f,.05f,30,26,26);glow(x,4.4f,-4,.35f,.45f,.35f,255,184,92);}
}
static void lamps(float t){npl=0;float P_[3][3]={{-4,4.2f,-3},{0,4.2f,-3},{4,4.2f,-3}};
 for(int i=0;i<3;i++){pl[npl]=(V){P_[i][0],P_[i][1],P_[i][2]};float f=.92f+.08f*sinf(t*13+i*2);plc[npl][0]=1.05f*f;plc[npl][1]=.68f*f;plc[npl][2]=.36f*f;plr[npl]=10;npl++;}}
static float ease(float x){x=x<0?0:x>1?1:x;return x*x*(3-2*x);}
static void sky(float*top,float*bot){
 for(int y=0;y<H;y++){float dy=((H*.5f-y)/FOC)*cu.y+cf.y; float k=ease(dy*1.6f+.45f);
  unsigned char c[3];for(int j=0;j<3;j++)c[j]=bot[j]*(1-k)+top[j]*k;
  for(int x=0;x<W;x++)memcpy(fb+(y*W+x)*3,c,3);}
 memset(zb,0,sizeof zb);
}

static const float SH[5][3]={{56,112,96},{150,98,56},{80,88,140},{128,74,110},{104,112,66}};
static const float RC[5][3]={{150,40,90},{40,80,190},{236,236,240},{120,50,160},{200,150,40}};
static void day(float fd){fogc[0]=236;fogc[1]=196;fogc[2]=176;fogd=fd;amb[0]=.56f;amb[1]=.56f;amb[2]=.68f;sun[0]=.68f;sun[1]=.54f;sun[2]=.4f;float a[3]={70,126,200},b[3]={255,200,160};sky(a,b);}
static void dusk(void){fogc[0]=120;fogc[1]=60;fogc[2]=64;fogd=.006f;amb[0]=.46f;amb[1]=.36f;amb[2]=.46f;sun[0]=.75f;sun[1]=.36f;sun[2]=.24f;float a[3]={40,24,60},b[3]={255,120,80};sky(a,b);}
static void night(void){fogc[0]=18;fogc[1]=20;fogc[2]=50;fogd=.004f;amb[0]=.32f;amb[1]=.36f;amb[2]=.62f;sun[0]=.22f;sun[1]=.26f;sun[2]=.46f;float a[3]={6,8,26},b[3]={50,48,100};sky(a,b);}
static void inside(float t){fogc[0]=34;fogc[1]=22;fogc[2]=28;fogd=.012f;amb[0]=.55f;amb[1]=.46f;amb[2]=.55f;sun[0]=sun[1]=sun[2]=.14f;lamps(t);float a[3]={20,14,20};sky(a,a);deck(t);}
static void chains4(int broken){for(int sx=-1;sx<=1;sx+=2)for(int sz=-1;sz<=1;sz+=2){
 if(broken&&sx==1&&sz==1){chain((V){14,-18,13},(V){13,-33,13},.65f,-1,0);continue;}
 chain((V){sx*7.5f,-2,sz*7.5f},(V){sx*13,-33,sz*13},.65f,-1,0);}}
static void stars(float t){for(int i=0;i<260;i++){float a=rnd(i+3000)*6.283f,h=rnd(i+4000)*.95f+.03f,q=cosf(h*1.5708f),s=.5f+rnd(i)*.8f;
 glow(cam.x+cosf(a)*q*300,cam.y+sinf(h*1.5708f)*300,cam.z+sinf(a)*q*300,s,s,s,255,250,230);}}
static void crew(float t,float pull){chain((V){-7,1.1f,-2.2f},(V){7,1.5f,-2.2f},.3f,-1,0);
 float px[4]={-3.6f,-1.6f,1.7f,3.7f};for(int i=0;i<4;i++)person(px[i],0,-2.9f+.12f*sinf(t*3.2f+i*.3f),0,.52f+.04f*pull,0,SH[i+1],i==2);}
static void richfolk(float t,float arm,float z){for(int i=0;i<4;i++){float x=1.2f+i*1.6f,zz=z+(i&1)*.7f;
 person(x,.3f,zz,.1f*(i-2),arm>1?.75f+.2f*sinf(t*11+i):(i==1?.7f+.12f*sinf(t*4):arm),0,RC[i],0);
 box(x,2.42f,zz,.5f,.16f,.5f,245,200,60);box(x,2.6f,zz,.34f,.2f,.34f,245,200,60);}}
static void scene(int sc,float u,float l,float t){
 float e=ease(u),pull=sinf(t*3.2f);groll=0;npl=0;brow=-.25f;sd=nrm((V){.55f,.7f,.45f});
 switch(sc){
 case 0:{float a=1.0f-e*.35f,d=84-e*26;look((V){sinf(a)*d,22-e*6,cosf(a)*d},(V){0,-4,0},50);day(.0042f);
   clouds(t,-34,110,260,252,236,230);clouds(t*.5f,24,14,230,255,242,236);island(t,1);chains4(0);}break;
 case 1:{look((V){30-u*8,52-u*10,34-u*8},(V){0,-30,0},56);day(.0035f);
   box(0,-62,0,400,1,400,88,112,80);for(int i=0;i<150;i++){float x=(rnd(i+61)-.5f)*150,z=(rnd(i+71)-.5f)*150,h=2+rnd(i+81)*12;box(x,-61+h*.5f,z,2.5f,h,2.5f,120,118,128);}
   for(int i=0;i<190;i++){float x=(rnd(i+700)-.5f)*230,z=(rnd(i+800)-.5f)*230,a=ease(u*2.2f-rnd(i+900)*1.1f),s=(6+rnd(i+950)*12)*a;
     if(s>.3f)box(x,-44+rnd(i)*4,z,s*1.6f,s*.3f,s,250,238,232);}
   island(t,1);chains4(0);}break;
 case 2:{look((V){11-u*4,5.5f-u*1.2f,21-u*5},(V){3.5f,1.6f,5},46);day(.004f);clouds(t,-34,60,220,252,236,230);island(t,1);brow=0;richfolk(t,.06f,8.6f);}break;
 case 3:{look((V){-20+u*26,9+u*3,21-u*3},(V){-1+u*4,3,1},52);day(.004f);clouds(t,-34,60,220,252,236,230);island(t,1);brow=0;richfolk(t,.06f,8.6f);}break;
 case 4:{float a=-.5f+u*.8f;look((V){sinf(a)*44,13,cosf(a)*44},(V){0,0,0},52);day(.0042f);clouds(t,-34,110,260,252,236,230);clouds(t*.5f,24,14,230,255,242,236);island(t,1);chains4(0);}break;
 case 5:{look((V){17-e*3,-12,22-e*4},(V){9,-10,9},40-u*5);dusk();clouds(t,-36,90,260,200,120,110);island(t,1);chains4(0);}break;
 case 6:{look((V){19-e*6,3-e*22,31-e*9},(V){0,-1-e*16,0},56);day(.0042f);clouds(t,-34,110,260,252,236,230);island(t,1);chains4(0);}break;
 case 7:{look((V){3.6f-u*2,4.4f-u,9-u*2},(V){-.4f,1.4f,-2},56);inside(t);crew(t,pull);person(.1f,0,.6f,3.39f,.5f+.05f*pull,0,SH[0],0);}break;
 case 8:{look((V){6,-3,70-u*6},(V){0,-10,0},52);dusk();clouds(t,-36,90,260,200,120,110);gp=(V){-10,-2,0};groll=sinf(e*3.14159f)*.2f;island(t,1);groll=0;chains4(0);}break;
 case 9:{look((V){.4f,2.0f,4.6f-e*1.3f},(V){0,1.7f,0},44);inside(t);crew(t,pull);pl[2]=(V){1.6f,3,2.2f};plc[2][0]=.75f;plc[2][1]=.55f;plc[2][2]=.42f;plr[2]=6;person(0,0,.2f,0,.03f,0,SH[0],0);}break;
 case 10:{look((V){5.2f-u*1.2f,2.4f,1.8f},(V){0,1.25f,-1.2f},50);inside(t);chain((V){-7,1.15f,-.45f},(V){7,1.15f,-.45f},.3f,-1,0);
   for(int i=0;i<3;i++)person(-2.4f+i*2.2f,0,-1.25f+.14f*sinf(t*3.2f),0,.5f+.05f*pull,0,SH[i==1?0:i+1],0);}break;
 case 11:{look((V){0,3.3f-u*.4f,2.9f-u*.6f},(V){0,1.55f,0},46);inside(t);pl[2]=(V){0,5,1};plc[2][0]=.5f;plc[2][1]=.6f;plc[2][2]=.95f;plr[2]=7;person(0,0,0,0,.03f,1.6f*e,SH[0],0);}break;
 case 12:{look((V){2.1f-u*.7f,2.5f-u*.2f,4.2f-u*.8f},(V){0,1.0f,0},44);inside(t);pl[2]=(V){1.4f,2.6f,2};plc[2][0]=.6f;plc[2][1]=.45f;plc[2][2]=.34f;plr[2]=6;
   person(0,-.35f,0,0,.42f,-.8f,SH[0],0);box(0,.8f,.74f,.62f,.24f,.5f,150,110,80);glow(0,.93f,.74f,.5f,.03f,.38f,150,120,60);
   for(int i=0;i<4;i++){float k=fmodf(l*.35f+i*.25f,1);box(sinf(i*2.3f+l)*.1f,1.02f+k*.55f,.74f,.05f*(1-k),.09f*(1-k),.05f*(1-k),190,180,170);}}break;
 case 13:{look((V){1.2f-e*1.2f,2.0f,6.2f-e*2.4f},(V){0,1.5f,0},42);inside(t);
   box(0,2.45f,0,3.2f,.55f,.5f,108,100,108);box(0,.55f,0,3.2f,.55f,.5f,108,100,108);box(-1.35f,1.5f,0,.55f,1.5f,.5f,108,100,108);box(1.35f,1.5f,0,.55f,1.5f,.5f,108,100,108);
   box(-2.4f,1.5f,0,1.7f,.3f,.3f,80,76,86);box(2.4f,1.5f,0,1.7f,.3f,.3f,80,76,86);
   for(int i=0;i<44;i++){if(i>u*70)break;int row=i/22;float x=-1.25f+(i%22)*.12f;
     for(int k=0;k<3;k++)glow(x+(rnd(i*7+k)-.5f)*.06f,(row?.55f:2.45f)+(rnd(i*11+k)-.5f)*.22f,.26f,(k&1)?.08f:.022f,(k&1)?.022f:.1f,.02f,255,196,90);}}break;
 case 14:{look((V){26-u*5,-22+u*4,40-u*6},(V){0,-4,0},56);night();stars(t);clouds(t,-36,70,260,90,90,150);gp=(V){0,0,0};
   float lift=sinf(t*2)*.25f;(void)lift;island(t,1);chains4(0);}break;
 case 15:{look((V){0,14,60},(V){0,24+e*20,0},58);night();stars(t);clouds(t,-36,70,260,90,90,150);island(t,1);chains4(0);
   for(int i=0;i<26;i++){float a=i*.2417f+t*.25f,r=9+sinf(t*2+i)*.3f;glow(cosf(a)*r,44+sinf(a)*r*.5f,-40,1.1f,1.1f,1.1f,150,225,255);}
   glow(0,44,-40,4,4,4,215,245,255);}break;
 case 16:{look((V){.5f,1.6f+u*.3f,7.5f-e*1.6f},(V){0,2.2f,0},44);fogc[0]=60;fogc[1]=24;fogc[2]=40;fogd=.008f;amb[0]=.16f;amb[1]=.12f;amb[2]=.2f;sun[0]=.1f;sun[1]=.06f;sun[2]=.06f;
   float a[3]={14,8,26},b[3]={130,40,60};sky(a,b);box(0,-.25f,0,9,.5f,4,60,44,56);
   for(int i=-4;i<=4;i++){float h=3+rnd(i+55)*5;box(i*2.3f,h*.5f-2,-9,1.6f,h,1,120,96,110);for(float y=0;y<h-2.5f;y+=.8f)glow(i*2.3f,y,-8.4f,.9f,.3f,.05f,255,200,110);}
   pl[0]=(V){2.6f,2.2f,.6f};plc[0][0]=1.3f;plc[0][1]=.35f;plc[0][2]=.25f;plr[0]=5;npl=1;brow=.3f;
   person(0,0,0,0,.02f,-.4f,RC[3],0);box(0,2.42f,.02f,.5f,.16f,.5f,245,200,60);box(0,2.62f,.02f,.34f,.22f,.34f,245,200,60);}break;
 case 17:{look((V){.2f,1.95f,3.5f-e*1.1f},(V){0,1.72f,0},42);inside(t);crew(t,pull);pl[2]=(V){-1.6f,2.6f,1.8f};plc[2][0]=.9f;plc[2][1]=.5f;plc[2][2]=.3f;plr[2]=6;brow=.32f;person(0,0,.2f,0,.03f,0,SH[0],0);}break;
 case 18:{look((V){3.3f,2.0f,2.6f-u*.5f},(V){0,1.25f,-.3f},44);inside(t);float go=ease((u-.35f)/.4f);
   chain((V){-7,1.2f-go*.9f,.25f},(V){7,1.2f-go*.9f,.25f},.3f,-1,0);brow=.32f;person(0,0,-.55f,0,.5f-go*.47f,0,SH[0],0);}break;
 case 19:{float open=ease((l-.25f)/.35f),sk=l>.25f?expf(-(l-.25f)*3)*.5f:0;
   look((V){16+sinf(l*90)*sk,-13+cosf(l*77)*sk,23},(V){9.4f,-12.8f,9.4f},36-u*3);dusk();clouds(t,-36,90,260,200,120,110);island(t,1);
   for(int sx=-1;sx<=1;sx+=2)for(int sz=-1;sz<=1;sz+=2)chain((V){sx*7.5f,-2,sz*7.5f},(V){sx*13,-33,sz*13},.65f,(sx==1&&sz==1)?11:-1,open);}break;
 case 20:{float sk=expf(-l*1.2f)*.25f;look((V){8+sinf(l*60)*sk,4.2f+cosf(l*47)*sk,19-u*3},(V){3.6f,1.6f,8},48);dusk();
   gp=(V){3.6f,0,8};groll=.14f*ease(u*3);island(t,1);brow=-.45f;richfolk(t,2,8.4f);}break;
 case 21:{float w=e;look((V){6+w*14,6-w*3,62+w*16},(V){0,-9,0},52);dusk();clouds(t,-36,90,260,200,120,110);
   gp=(V){-10,-2,0};groll=.22f+sinf(t*1.5f)*.012f;island(t,1);groll=0;chains4(1);}break;
 }
}
int main(int argc,char**argv){
 FILE*f=fopen("tl.txt","r");int sc,n,fr0=0;int only=argc>1?atoi(argv[1]):-1;
 while(fscanf(f,"%d %d",&sc,&n)==2){
  for(int i=0;i<n;i++){int fr=fr0+i;if(only>=0&&fr!=only)continue;
   scene(sc,n>1?i/(float)(n-1):0,i/(float)FPS,fr/(float)FPS);fwrite(fb,1,sizeof fb,stdout);}
  fr0+=n;}
}
