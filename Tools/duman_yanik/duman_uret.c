// Hacimsel duman topu: 64 kare, yoğunluk hacmi + üstten ışık + kamera yönünde toplama
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#define N 160
static float D[N][N][N],L[N][N][N];
static inline float h(int x,int y,int z){unsigned n=x*374761393u+y*668265263u+z*2147483647u*3u+z*1274126177u;n=(n^(n>>13))*1274126177u;return ((n^(n>>16))&0xffffff)/16777215.f;}
static inline float vn(float x,float y,float z){int a=floorf(x),b=floorf(y),c=floorf(z);float s=x-a,t=y-b,r=z-c;s=s*s*(3-2*s);t=t*t*(3-2*t);r=r*r*(3-2*r);
#define M(p,q,k) ((p)+((q)-(p))*(k))
 return M(M(M(h(a,b,c),h(a+1,b,c),s),M(h(a,b+1,c),h(a+1,b+1,c),s),t),M(M(h(a,b,c+1),h(a+1,b,c+1),s),M(h(a,b+1,c+1),h(a+1,b+1,c+1),s),t),r);}
static inline float bil(float x,float y,float z,int o){float r=0,a=.5,q=0;for(int i=0;i<o;i++){float n=vn(x,y,z);n=fabsf(2*n-1);r+=a*n;q+=a;a*=.46f;float X=x*2.07f+5.2f,Y=y*2.07f+1.3f;z=z*2.07f+8.1f;x=X*.8f+Y*.6f;y=-X*.6f+Y*.8f;}return r/q;}
static float ss(float a,float b,float x){x=(x-a)/(b-a);x=x<0?0:x>1?1:x;return x*x*(3-2*x);}
int main(){FILE*o=fopen("puff.raw","wb");static float img[N][N][2];
 for(int f=0;f<64;f++){float t=f/63.f,R=.44f+.20f*sqrtf(t);
 #pragma omp parallel for
  for(int z=0;z<N;z++)for(int y=0;y<N;y++)for(int x=0;x<N;x++){float X=2.f*x/N-1,Y=2.f*y/N-1,Z=2.f*z/N-1;float r=sqrtf(X*X+Y*Y+Z*Z);if(r>.97f){D[z][y][x]=0;continue;}
   float k=1.f/(.72f+.55f*t); // gürültü topla birlikte genişler
   float wx=vn(X*2*k+3,Y*2*k,Z*2*k+t*1.1f)-.5f,wy=vn(X*2*k,Y*2*k+7,Z*2*k-t*1.1f)-.5f;
   float n=bil(X*1.55f*k+wx*.9f+11,Y*1.55f*k+wy*.9f+t*.55f+4,Z*1.55f*k+t*.35f+2,6);
   float e=R-.05f+.95f*(n-.36f)-r;                      // yüzey
   float dn=ss(0,.13f+.20f*t,e);
   dn*=1-ss(.0f,1.f,(1-n)*(.15f+1.25f*t)-.1f)*.9f;   // zamanla içi boşalır
   dn*=1-ss(.72f,.96f,r);
   D[z][y][x]=dn;}
  for(int z=0;z<N;z++)for(int x=0;x<N;x++){float a=0;for(int y=0;y<N;y++){a=a*.985f+D[z][y][x];int zz=z>1?z-1:0;L[z][y][x]=a;}}
  #pragma omp parallel for
  for(int y=0;y<N;y++)for(int x=0;x<N;x++){float T=1,C=0;for(int z=0;z<N;z++){float q=D[z][y][x]*.085f*(1-.35f*t);if(q<=0)continue;float al=1-expf(-q);float li=.30f+.55f*expf(-L[z][y][x]*.05f)+.25f*expf(-L[z][y][x]*.012f);C+=T*al*li;T*=1-al;}
   float a=1-T;img[y][x][0]=a>1e-4?C/a:0.6f;img[y][x][1]=a;}
  fwrite(img,sizeof img,1,o);}
 fclose(o);}
