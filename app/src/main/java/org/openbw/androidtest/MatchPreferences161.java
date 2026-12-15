package org.openbw.androidtest;

import org.json.JSONArray;
import org.json.JSONObject;

/** User lobby choices only. Never a saved match, map rule, or remote snapshot. */
final class MatchPreferences161 {
  static final String KEY="custom-match-preferences161";
  private int speed=6,difficulty=2;
  private final int[] colors=new int[8];

  private MatchPreferences161(){for(int i=0;i<colors.length;i++)colors[i]=i;}

  static MatchPreferences161 read(String encoded){
    MatchPreferences161 value=new MatchPreferences161();
    if(encoded==null||encoded.length()>2048)return value;
    try {
      JSONObject json=new JSONObject(encoded);
      if(integer(json.opt("version"),1,1,-1)!=1)return value;
      value.speed=integer(json.opt("speed"),0,6,value.speed);
      value.difficulty=integer(json.opt("difficulty"),0,MatchSetup.DIFFICULTIES112.length-1,value.difficulty);
      JSONArray saved=json.optJSONArray("colors");
      if(saved!=null&&saved.length()==8){
        int[] parsed=new int[8];boolean[] used=new boolean[MatchSetup.COLOR_COUNT];
        for(int i=0;i<8;i++){
          int color=integer(saved.opt(i),0,MatchSetup.COLOR_COUNT-1,-1);
          if(color<0||used[color])return value;
          used[color]=true;parsed[i]=color;
        }
        System.arraycopy(parsed,0,value.colors,0,8);
      }
    }catch(Exception ignored){}
    return value;
  }

  private static int integer(Object raw,int min,int max,int fallback){
    if(!(raw instanceof Number))return fallback;
    double value=((Number)raw).doubleValue();
    return Double.isFinite(value)&&value==Math.floor(value)&&value>=min&&value<=max?(int)value:fallback;
  }

  void apply(MatchSetup setup){
    setup.speed=speed;
    if(!setup.useMapSettings){setup.difficulty=difficulty;System.arraycopy(colors,0,setup.colors,0,8);}
  }

  void capture(MatchSetup setup){
    rememberSpeed(setup.speed);
    if(setup.useMapSettings)return;
    if(MatchSetup.validDifficulty112(setup.difficulty))difficulty=setup.difficulty;
    boolean[] used=new boolean[MatchSetup.COLOR_COUNT];
    for(int color:setup.colors){if(color<0||color>=used.length||used[color])return;used[color]=true;}
    System.arraycopy(setup.colors,0,colors,0,8);
  }

  void rememberSpeed(int value){if(value>=0&&value<MatchSetup.SPEEDS.length)speed=value;}

  String serialize(){
    try {
      JSONObject json=new JSONObject();json.put("version",1);json.put("speed",speed);json.put("difficulty",difficulty);
      json.put("colors",new JSONArray(colors));return json.toString();
    }catch(Exception impossible){throw new IllegalStateException(impossible);}
  }
}
