package org.openbw.androidtest;

/** Ordered mouse edges. Hardware masks use Android's left/right/middle bits 1/2/4. */
final class EudPointer105 {
  interface Sink {void event(int event,float x,float y);}
  int touchMode,physicalButtons;
  boolean touchDown;
  private float x,y;
  private boolean positioned;
  private static int down(int bit){return bit==1?1:bit==2?3:5;}
  void physical(int buttons,float nx,float ny,boolean motion,Sink sink){
    buttons&=7;
    if(touchDown){sink.event(7,x,y);touchDown=false;}
    if(motion&&(!positioned||nx!=x||ny!=y))sink.event(0,nx,ny);
    int changed=physicalButtons^buttons;
    for(int bit=1;bit<=4;bit<<=1)if((changed&bit)!=0&&(buttons&bit)==0)sink.event(down(bit)+1,nx,ny);
    for(int bit=1;bit<=4;bit<<=1)if((changed&bit)!=0&&(buttons&bit)!=0)sink.event(down(bit),nx,ny);
    physicalButtons=buttons;x=nx;y=ny;positioned=true;
  }
  void touchStart(float nx,float ny,Sink sink){
    if(touchMode!=1&&touchMode!=2&&touchMode!=4)return;
    if(physicalButtons!=0||touchDown)release(sink);
    x=nx;y=ny;positioned=true;touchDown=true;
    sink.event(0,x,y);sink.event(down(touchMode),x,y);
  }
  void touchMove(float nx,float ny,Sink sink){
    if(!touchDown)return;
    if(nx!=x||ny!=y)sink.event(0,nx,ny);
    x=nx;y=ny;
  }
  void touchEnd(float nx,float ny,Sink sink){
    if(!touchDown)return;
    sink.event(down(touchMode)+1,nx,ny);x=nx;y=ny;touchDown=false;
  }
  void release(Sink sink){sink.event(7,x,y);physicalButtons=0;touchDown=false;positioned=false;}
  void reset(){touchMode=physicalButtons=0;touchDown=positioned=false;x=y=0;}
  String label(){return touchMode==1?"Left":touchMode==2?"Right":touchMode==4?"Middle":"Off";}
}
