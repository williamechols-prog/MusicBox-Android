#include "../app/src/main/cpp/engine.h"
#include <stdio.h>
#include <math.h>
#include <vector>
int main(){ cb_init(0); cb_set_volume(0,128);
 for(int st=0; st<cb_style_count(); st++){ double acc=0; int peak=0;
  for(int k=0;k<6;k++){ cb_start(0,st,9000+k*131+st,false); std::vector<int16_t> b(2048);
   double s=0; long n=0; for(int i=0;i<60*44100/1024;i++){ cb_render(0,b.data(),1024); for(int j=0;j<2048;j++){ s+=(double)b[j]*b[j]; n++; int a=abs(b[j]); if(a>peak)peak=a; } }
   acc+=sqrt(s/n); }
  printf("%2d %-12s rms %.0f peak %d\n", st, cb_style_name(st), acc/6, peak); } }
