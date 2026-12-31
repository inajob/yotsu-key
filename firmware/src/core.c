// yotsu-key core: shared between CH32V003 firmware and wasm simulator
static unsigned char fb[128*4];
static unsigned int count[4];
static int tick,squash,last_key,blink,flash,shake,combo,last_press_tick,cutin,ear;
static unsigned int rng=12345;
#define NP 48
static int px[NP],py[NP],pvx[NP],pvy[NP],plife[NP],pkind[NP];
static int ripple_r[4],ripple_x[4];
static const char *face[11]={
"..#..........#..",".#............#.",".#............#.",".#............#.",
".#.....##.....#.","..#..........#..","..#..........#..","...#........#...",
"....########....","................","................"};
static const char *ears[4][5]={
{"..##........##..",".#..#......#..#.",".#...#....#...#.","..#...####...#..","...#........#..."},
{"...##......##...","..#..#....#..#..","..#..#....#..#..","..#..#....#..#..","..#...####...#.."},
{"..####....####..",".#....#..#....#.",".#....####....#.","..#..........#..","...#........#..."},
{".##..........##.",".#.#........#.#.",".#..#......#..#.","..#..######..#..","...#........#..."}};
static const char *cat_row(int r,int ear){
  return r<5?ears[ear][r]:face[r-5];
}
static int shx,shy;
static void px_set(int x,int y){ x+=shx;y+=shy; if(x>=0&&x<128&&y>=0&&y<32) fb[(y>>3)*128+x]|=1<<(y&7); }
static void px_clear(int x,int y){ x+=shx;y+=shy; if(x>=0&&x<128&&y>=0&&y<32) fb[(y>>3)*128+x]&=~(1<<(y&7)); }
static unsigned int rnd(void){ rng=rng*1103515245+12345; return (rng>>16)&0x7fff; }
unsigned char* fb_ptr(void){ return fb; }
unsigned int get_count(int k){ return count[k&3]; }
static void spawn(int x,int y,int vx,int vy,int life,int kind){
  static int head; int j=head; head=(head+1)%NP;
  px[j]=x;py[j]=y;pvx[j]=vx;pvy[j]=vy;plife[j]=life;pkind[j]=kind;
}
void press(int k){
  k&=3; count[k]++; squash=6; last_key=k;
  combo=(tick-last_press_tick<18)?combo+1:1; last_press_tick=tick;
  if(combo>=8) shake=6;
  if(combo%100==0) ear=k;
  unsigned int total=count[0]+count[1]+count[2]+count[3];
  if(total%25==0) cutin=20;
  if(total%10==0){ flash=3; for(int i=0;i<24;i++) spawn(rnd()%128,-(int)(rnd()%8),0,1+(rnd()%2),40,4); }
  if(total%5==0||combo>=8){ripple_r[k]=1; ripple_x[k]=16;}
  for(int i=0;i<8;i++) spawn(16,8,(int)(rnd()%7)-3+(k%2?2:-2),-(int)(rnd()%3)-2,22,k);
}

// 5x7 digit font, column-major
static const unsigned char digit_font[10][3]={{0x1F,0x11,0x1F},{0x12,0x1F,0x10},{0x19,0x15,0x12},{0x11,0x15,0x0A},{0x07,0x04,0x1F},{0x17,0x15,0x09},{0x1E,0x15,0x19},{0x01,0x1D,0x03},{0x1F,0x15,0x1F},{0x13,0x15,0x0F}};
static void draw_digit(int x,int y,int d,int scale){
  for(int c=0;c<3;c++)for(int r=0;r<5;r++) if(digit_font[d][c]>>r&1)
    for(int dx=0;dx<scale;dx++)for(int dy=0;dy<scale;dy++)px_set(x+c*scale+dx,y+r*scale+dy);
}
static void draw_number(int x,int y,unsigned int n,int scale){
  char buf[8]; int i=0; if(n==0)buf[i++]='0';
  char rev[8]; int j=0; while(n){rev[j++]='0'+n%10;n/=10;}
  while(j)buf[i++]=rev[--j];
  for(int k=0;k<i;k++) draw_digit(x+k*4*scale,y,buf[k]-'0',scale);
}

// 5x7 uppercase font A-Z, column-major
static const unsigned char alpha_font[26][3]={{0x1E,0x05,0x1E},{0x1F,0x15,0x0A},{0x0E,0x11,0x11},{0x1F,0x11,0x0E},{0x1F,0x15,0x11},{0x1F,0x05,0x01},{0x0E,0x11,0x1D},{0x1F,0x04,0x1F},{0x11,0x1F,0x11},{0x08,0x10,0x0F},{0x1F,0x04,0x1B},{0x1F,0x10,0x10},{0x1F,0x02,0x1F},{0x1F,0x06,0x1F},{0x1F,0x11,0x1F},{0x1F,0x05,0x02},{0x0F,0x19,0x17},{0x1F,0x05,0x1A},{0x12,0x15,0x09},{0x01,0x1F,0x01},{0x1F,0x10,0x1F},{0x0F,0x10,0x0F},{0x1F,0x0C,0x1F},{0x1B,0x04,0x1B},{0x03,0x1C,0x03},{0x19,0x15,0x13}};
static void draw_char(int x,int y,char ch,int scale){
  const unsigned char *g;
  if(ch>='0'&&ch<='9')g=digit_font[ch-'0'];
  else if(ch>='A'&&ch<='Z')g=alpha_font[ch-'A'];
  else return;
  for(int c=0;c<3;c++)for(int r=0;r<5;r++) if(g[c]>>r&1)
    for(int dx=0;dx<scale;dx++)for(int dy=0;dy<scale;dy++)px_set(x+c*scale+dx,y+r*scale+dy);
}
static void draw_text(int x,int y,const char *t,int scale){
  for(int i=0;t[i];i++) draw_char(x+i*4*scale,y,t[i],scale);
}
static void draw_text_outline(int x,int y,const char *t,int scale){
  // bag text: clear a 1px halo around glyphs, then draw glyphs
  for(int oy=-1;oy<=1;oy++)for(int ox=-1;ox<=1;ox++){
    if(!ox&&!oy)continue;
    for(int i=0;t[i];i++){
      const unsigned char *g;
      if(t[i]>='0'&&t[i]<='9')g=digit_font[t[i]-'0'];
      else if(t[i]>='A'&&t[i]<='Z')g=alpha_font[t[i]-'A'];
      else continue;
      for(int c=0;c<3;c++)for(int r=0;r<5;r++) if(g[c]>>r&1)
        for(int dx=0;dx<scale;dx++)for(int dy=0;dy<scale;dy++)
          px_clear(x+i*6*scale+c*scale+dx+ox,y+r*scale+dy+oy);
    }
  }
  draw_text(x,y,t,scale);
}
static void draw_particle(int x,int y,int kind){
  if(kind==0){ px_set(x,y);px_set(x-1,y);px_set(x+1,y);px_set(x,y-1);px_set(x,y+1); } // star
  else if(kind==1){ px_set(x-1,y-1);px_set(x+1,y-1);px_set(x-1,y);px_set(x,y);px_set(x+1,y);px_set(x,y+1); } // heart
  else if(kind==2){ px_set(x,y-2);px_set(x,y-1);px_set(x,y);px_set(x+1,y-2);px_set(x-1,y+1);px_set(x,y+1); } // note
  else if(kind==3){ px_set(x-1,y-1);px_set(x,y-1);px_set(x+1,y-1);px_set(x-1,y);px_set(x+1,y);px_set(x-1,y+1);px_set(x,y+1);px_set(x+1,y+1); } // bubble ring
  else { px_set(x,y);px_set(x+1,y); } // confetti
}
void step(void){
  tick++; if(squash>0)squash--; if(flash>0)flash--;
  shx=shy=0;
  if(shake>0){ shake--; shx=(tick%2)?1:-1; shy=(tick%3==0)?1:0; }
  for(int i=0;i<512;i++)fb[i]=0;
  if(cutin>0){ cutin--; int ph=20-cutin;
    int slide=ph<5?ph*26:(ph>15?(20-ph)*26:128);
    // diagonal bands only at top/bottom edges
    for(int y=0;y<32;y++){ if(y>5&&y<26)continue;
      for(int x=0;x<slide&&x<128;x++) if((x+y*2)%24<10) fb[(y>>3)*128+x]|=1<<(y&7); }
    // speed lines behind, sparse
    for(int i=0;i<8;i++){ int y=8+(i*3+ph)%16; int x0=(ph*11+i*23)%110;
      for(int dx=0;dx<14;dx++) px_set(x0+dx,y); }
    // clear centre box, then big cat centred
    int ox=84+(128-slide)/3;
    for(int y=0;y<32;y++)for(int x=ox-3;x<ox+35;x++) if(x>=0&&x<128) fb[(y>>3)*128+x]&=~(1<<(y&7));
    for(int r=0;r<16;r++) for(int c=0;c<16;c++) if(cat_row(r,ear)[c]=='#'){
      px_set(ox+c*2,r*2);px_set(ox+c*2+1,r*2);px_set(ox+c*2,r*2+1);px_set(ox+c*2+1,r*2+1); }
    { int et=(count[0]+count[1]+count[2]+count[3])/25%5;
      if(et==0){ // happy
        px_set(ox+8,14);px_set(ox+9,14);px_set(ox+10,12);px_set(ox+11,12);
        px_set(ox+20,12);px_set(ox+21,12);px_set(ox+22,14);px_set(ox+23,14);
      } else if(et==1){ // heart
        for(int i=0;i<2;i++){int ex=ox+8+i*12;
          px_set(ex,11);px_set(ex+3,11);px_set(ex,12);px_set(ex+1,12);px_set(ex+2,12);px_set(ex+3,12);px_set(ex+1,14);px_set(ex+2,14);}
      } else if(et==2){ // star
        for(int i=0;i<2;i++){int ex=ox+9+i*12;
          px_set(ex,10);px_set(ex,12);px_set(ex,14);px_set(ex-2,12);px_set(ex+2,12);}
      } else if(et==3){ // surprise big
        for(int i=0;i<2;i++){int ex=ox+8+i*12;
          for(int x=0;x<4;x++)for(int y=0;y<4;y++)px_set(ex+x,11+y);}
      } else { // wink
        px_set(ox+8,13);px_set(ox+9,13);px_set(ox+10,13);px_set(ox+11,13);
        for(int x=0;x<4;x++){px_set(ox+20+x,11);px_set(ox+20+x,13);}
      }
    }
    // cut-in text sliding from left
    int tx=-70+slide*3/4; if(tx>4)tx=4;
    draw_text_outline(tx,4,"LEVEL",2);
    draw_text_outline(tx+12,17,"UP",2);
    // banner lines top/bottom of centre
    for(int x=0;x<slide&&x<128;x++){ px_set(x,0);px_set(x,31); }
    return;
  }
  int sq=squash>3?2:(squash>0?1:0);
  blink=(tick%90)<4;
  for(int r=0;r<16;r++){ int rr=r+sq; if(rr>15)continue;
    for(int c=0;c<16;c++) if(cat_row(r,ear)[c]=='#'){ px_set(c*2,rr*2);px_set(c*2+1,rr*2);px_set(c*2,rr*2+1);px_set(c*2+1,rr*2+1);} }
  // expression overlay: eyes at cols4-5/10-11 rows6-7 (x2 scale)
  {
    int ey=12+sq*2;
    if(combo>=8){ // star eyes while comboing hard
      for(int i=0;i<2;i++){int ex=9+i*12;
        px_set(ex,ey-2);px_set(ex,ey);px_set(ex,ey+2);px_set(ex-2,ey);px_set(ex+2,ey);}
    } else if(tick-last_press_tick>240){ // sleepy
      for(int x=8;x<12;x++)px_set(x,ey+2);
      for(int x=20;x<24;x++)px_set(x,ey+2);
      draw_text(28,2,"Z",1);
    } else if(squash>0){ // happy ^^
      px_set(8,ey+2);px_set(9,ey+2);px_set(10,ey);px_set(11,ey);
      px_set(20,ey);px_set(21,ey);px_set(22,ey+2);px_set(23,ey+2);
    } else if(blink){
      for(int x=8;x<12;x++)px_set(x,ey+2);
      for(int x=20;x<24;x++)px_set(x,ey+2);
    } else {
      for(int x=8;x<12;x++){px_set(x,ey);px_set(x,ey+2);}
      for(int x=20;x<24;x++){px_set(x,ey);px_set(x,ey+2);}
    }
  }
  // ripples
  for(int k=0;k<4;k++) if(ripple_r[k]>0&&ripple_r[k]<26){
    int r=ripple_r[k]++;
    for(int a=0;a<24;a++){ // approx circle via table-free trig substitute
      int cx=ripple_x[k],cy=16;
      // use integer circle points
      static const signed char dx[24]={8,8,7,6,4,2,0,-2,-4,-6,-7,-8,-8,-8,-7,-6,-4,-2,0,2,4,6,7,8};
      static const signed char dy[24]={0,2,4,6,7,8,8,8,7,6,4,2,0,-2,-4,-6,-7,-8,-8,-8,-7,-6,-4,-2};
      px_set(cx+dx[a]*r/8,cy+dy[a]*r/16);
    }
    if(ripple_r[k]>=26)ripple_r[k]=0;
  }
  // idle snow
  for(int i=0;i<NP;i++){ if(plife[i]>0){ plife[i]--; px[i]+=pvx[i]; py[i]+=pvy[i];
    if(pkind[i]<4) pvy[i]++;
    draw_particle(px[i],py[i],pkind[i]); } }
  // SF minimal dense HUD
  unsigned int total=count[0]+count[1]+count[2]+count[3];
  // frame: thin top/bottom lines + corner brackets
  for(int x=36;x<128;x++){ px_set(x,0); px_set(x,31); }
  for(int i=0;i<5;i++){ px_set(36,1+i);px_set(127,1+i);px_set(36,26+i);px_set(127,26+i); }
  // label + big total
  draw_text_outline(40,3,"TOTAL",1);
  draw_number(70,2,total,2);
  // battery glyph top-right area under number? small cell icon
  for(int x=118;x<126;x++){px_set(x,3);px_set(x,7);} 
  for(int y=3;y<8;y++){px_set(118,y);px_set(125,y);} px_set(126,5);
  for(int x=120;x<124;x++)for(int y=4;y<7;y++)px_set(x,y);
  // thin segmented meter toward next 100
  int seg=(total%100)*24/100;
  for(int i=0;i<24;i++){ int x=40+i*3;
    if(i<seg){ px_set(x,12);px_set(x+1,12);px_set(x,13);px_set(x+1,13); }
    else { px_set(x,13);px_set(x+1,13); }
    if(i%6==0)px_set(x,14);
  }
  draw_text_outline(40,16,"NEXT",1); draw_number(66,16,100-(total%100),1);
  // combo readout
  if(combo>1){ draw_text_outline(92,16,"COMBO",1); draw_number(120,16,combo,1); }
  // per-key rows: label, thin bar, count
  for(int k=0;k<4;k++){ int y=24+k*2; // 24,26,28,30 -> use 23+k*2
    y=23+k*2;
    px_set(40,y); if(k==last_key)px_set(41,y);
    int v=count[k]%40;
    for(int i=0;i<v;i++)px_set(44+i,y);
    px_set(85,y);
    for(unsigned int i=0;i<count[k]%12;i++)px_set(88+i*3,y);
  }
  // scan tick moving along meter
  int scan=40+(tick)%72; px_set(scan,11);
  if(flash>0) for(int i=0;i<512;i++) fb[i]=~fb[i];
}
void draw_write_screen(void){
  for(int i=0;i<512;i++) fb[i]=0;
  shx=0; shy=0;
  draw_text(16,4,"WRITE",3);
  draw_text(28,22,"MODE",2);
}
