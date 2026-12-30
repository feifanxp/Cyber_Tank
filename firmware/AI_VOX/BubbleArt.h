#pragma once
#include "BubbleGame.h"
#include "BubbleTiles.h"
#include "fonts/TankGlyphs.h"

namespace BubbleBay {
// Draw into either the aquarium's TFT strip or the desktop preview framebuffer.
template<class Surface> struct Paint {
  Surface &dst;
  void rect(int x,int y,int w,int h,uint16_t rgb) { dst.fillRect(x*2,y*2,w*2,h*2,rgb); }
  void box(int x,int y,int w,int h,char c) { rect(x,y,w,h,color(c)); }
  void tile(int x,int y,const char *s,int scale=1,bool dim=false,bool flip=false) {
    int i=0,j=0;
    for(;*s;s++) {
      if(*s==' ') { i=0; ++j; continue; }
      if(*s!='.') box(x+i*scale,y+(flip?10-j:j)*scale,scale,scale,dim?'a':*s);
      ++i;
    }
  }
  void letter(int x,int y,const uint16_t *rows,char c) {
    for(int j=0;j<12;j++) for(int i=0;i<12;i++) if(rows[j]&(2048>>i)) box(x+i,y+j,1,1,c);
  }
  void text(int x,int y,const char *s,char c) {
    for(;*s;s++,x+=6) letter(x,y,tankGlyphs[*s-32]+1,c);
  }
  void label(int x,int y,int id,char c) {
    int n=0; while(n<5 && labels[id][n]) ++n;
    for(int i=0;i<n;i++) letter(x-6*n+i*12,y,glyph[labels[id][i]-1],c);
  }
  void star(int x,int y,char c) {
    box(x-2,y,5,1,c); box(x,y-2,1,5,c); box(x,y,1,1,'w');
  }
  void sea(int t) {
    static constexpr uint16_t blues[]={0x1332,0x12b0,0x1a2f,0x19cd,0x116b,0x112a,0x10e8};
    box(0,0,120,120,'k');
    for(int i=0;i<7;i++) rect(0,16+i*12,120,12,blues[i]);
    for(int x=0;x<120;x+=3) rect(x,16,3,2+(x+t/300)%3,0x24b5);
    box(0,16,120,1,'t');
    for(int i=0;i<30;i++) {
      int x=i*43%118,y=94-(i*17+t/130)%71;
      rect(x,y,1,1,0x3414);
      if(i%4==0) { rect(x+1,y-1,2,1,0x3414); rect(x+3,y,1,2,0x3414); rect(x+1,y+2,2,1,0x3414); }
    }
    for(int x=0;x<120;x+=5) {
      int y=93-x%9; box(x,y,5,98-y,'k'); box(x,y,5,2,'a');
      if(x%7<2) for(int j=0;j<6;j++) box(x+(j+t/500)%3,94-j*2,2,3,'g');
    }
    for(int y=45;y<=91;y+=23) for(int x=40;x<120;x+=9) rect(x,y,4,1,0x3393);
  }
  void monster(int x,int y,int kind,bool flip=false) {
    tile(x,y,kind==0?slimeTile:kind==1?jellyTile:crabTile,1,false,flip);
  }
  void paint(const Game &g,uint32_t now) {
    int t=g.clock;
    sea(t);
    for(int i=0;i<3;i++) tile(5+i*10,5,heartTile,1,i>=g.hearts);
    for(int i=0;i<4;i++) box(89+7*i,7,5,3,i<=g.seconds/30?'y':'a');
    int left=120-g.seconds;
    char timer[]={'0',char('0'+left/60),':',char('0'+left%60/10),char('0'+left%10),0};
    text(45,2,timer,left<=10 && left?'y':'w');
    box(0,98,120,22,'k');
    if(g.done) {
      int elapsed=now-g.finished;
      if(elapsed<600) {
        for(auto &e:g.enemies) if(e.life) monster(e.x()-6+elapsed/6,e.y()-6,e.kind);
        tile(2+elapsed/20,34,fishTile,2);
        return;
      }
      elapsed-=600;
      for(int i=0;i<18;i++) star(5+i*47%110,24+(i*19+elapsed/110)%68,"ytp"[i%3]);
      if(g.hearts) tile(36,28-(elapsed<500?elapsed/50:10)+10,cupTile,3);
      tile(4,48+elapsed/300%3,fishTile,2); tile(88,48+elapsed/300%3,fishTile,2);
      box(14,69,92,17,'k'); box(14,69,92,1,'y'); box(14,85,92,1,'o');
      label(60,72,g.hearts?6:8,'y'); label(40,103,7,'t'); text(72,103,"02:00",'w'); return;
    }
    for(int y=65;y<98;y+=8) {
      box(0,y,28,8,'k'); box(0,y+1,26,6,'a'); box(2,y+2,20,1,'b'); box(21,y+3,2,2,'c');
    }
    tile(2,34+(t/350)%2,fishTile,2);
    const bool jammed=g.power==Jam;
    const int recoil=!jammed && g.flash>60?2:0;
    // Keep the pivot anchored; only the barrel tip shakes under pressure.
    static constexpr int8_t shake[]={-1,1,0,-1,1,-1,0,1};
    const int jitter=jammed && !g.paused && !g.stale?shake[(now/65)%8]:0;
    tile(5,51,turTile,2);
    int muzzle=59+g.aim*7+jitter;
    for(int i=0;i<8;i++) {
      int x=28+2*i-recoil,y=59+g.aim*i+(i>=3?jitter:0);
      box(x,y-4,2,9,'k');
      box(x,y-2,2,5,jammed?'r':(i>=6?'y':'b'));
      box(x,y-2,2,1,jammed?'p':'c');
      if(jammed) box(x,y+2,2,1,'o');
    }
    tile(24,55,"..kkkkk.. .kbbbbbk. kbcccccbk kbcyyycbk kbcyoycbk kbcyyycbk kbcccccbk .kaaaaak. ..kkkkk.. ");
    if(!g.hearts) tile(11,76+t/300%3,fishTile);
    if(!g.hearts || g.shield>0) for(int y=32;y<97;y+=4) box(33,y,2,3,g.hearts?'r':'t');
    if(jammed) {
      tile(44,muzzle-3,"rw...wr .rw.wr. ..rwr.. ...w... ..rwr.. .rw.wr. rw...wr ");
      for(int i=0;i<3;i++) box(40+i%2*3,muzzle-7-i*4-t/100%4,3,2,'c');
    } else if(g.power==Light) box(46,muzzle+t/100%5,2,2,'c');
    else if(g.flash>0) { star(46-recoil,muzzle,'y'); star(48-recoil,muzzle-4,'w'); }
    for(auto &e:g.enemies) if(e.life || e.falling) {
      int x=e.x()-6,y=e.y()-6+(t/200+e.lane)%2;
      if(e.life) {
        monster(x,y,e.kind); box(x,y-5,12,3,'k'); box(x+1,y-4,10*e.life/hp[e.kind],1,e.life*2<hp[e.kind]?'r':'t');
      } else if(e.falling>150) monster(x,y+5-e.falling/80,e.kind,true);
      else for(int i=0;i<3;i++) box(x+4*i,y+i*2+e.falling/40,2,2,'c');
    }
    for(auto &s:g.shots) if(s.live) {
      auto &e=g.enemies[s.target]; int start=59+(e.lane-1)*7;
      int x=45+(e.x()-45)*s.age/250,y=start+(e.y()-start)*s.age/250;
      box(x-3,y,5,2,'t'); box(x,y-1,3,3,'w');
    }
    char c=g.stale||g.paused?'c':"ytor"[g.power];
    box(0,98,120,2,c); box(4,103,34,14,c);
    if(g.stale) text(15,104,"--",'k');
    else {
      char buf[6]={}; int i=5,n=g.pressure;
      do {buf[--i]=char('0'+n%10); n/=10;} while(n);
      text(21-3*(5-i),104,buf+i,'k');
    }
    if(!g.stale && !g.paused) tile(41,105,g.power==Good?"....t ...tt t.tt. ttt.. .t... ":g.power==Light?"..yy. .yyyy yy.yy ..y.. ..y.. ":"..r.. ..r.. rr.rr .rrr. ..r.. ",2);
    label(84,104,g.stale?4:g.paused?5:int(g.power),c);
  }
};
}
