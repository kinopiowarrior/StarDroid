package org.openbw.androidtest;

/** Local recipient choice. Only ordered native input changes map-visible chat. */
final class EudChat105 {
  private int selected=-2; // All, allies, then individual occupied players.
  void cycle(int roster) {
    if(selected==-2){selected=-1;return;}
    for(int player=selected+1;player<8;player++)if((roster&(1<<player))!=0){selected=player;return;}
    selected=-2;
  }
  void validate(int roster) {
    if(selected>=0&&(roster&(1<<selected))==0)selected=-2;
  }
  int mode(){return selected==-2?2:selected==-1?3:4;}
  int mask(int roster) {
    if(selected<0)return 255;
    int owner=(roster>>>8)&255;
    return (1<<selected)|(owner<8?1<<owner:0);
  }
  String label(){return selected==-2?"All":selected==-1?"Allies":"Player "+(selected+1);}
}
