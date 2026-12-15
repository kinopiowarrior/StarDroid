package org.openbw.androidtest;

import java.util.*;
import java.nio.charset.Charset;
import org.json.*;

/** The original CHK owns briefing text, portrait assignments, and voice timing. */
final class NativeCampaign {
  interface PausedVoiceListener {
    void finished(int textId, int wavId);
  }

  private final PausedVoiceListener pausedVoiceListener;

  static final class Action {
    int type, text, sound, duration, slot, adjustment, unit, modifier;
    int briefingRecord;
    boolean hideCaption;
  }

  final List<Action> actions = new ArrayList<Action>();
  final NativeScenarioText strings;
  final Charset textCharset;
  String objectives = "", message = "", next = "";
  int index = 0, talking = -1;
  private int briefingRecord;
  int[] portraits = {-1, -1, -1, -1};
  double remaining = 0, messageUntil = 0;
  double transmissionPosition, transmissionDuration;
  double textRemaining, messageDuration;
  int messageRevision;
  int spokenLength;
  int missionVoice;
  int missionText;
  // The current voice owns only its own caption rows and portrait. Display Text
  // and Talking Portrait actions can arrive independently while it is playing.
  private int voiceCaptionFirst, voiceCaptionEnd;
  private boolean voiceOwnsPortrait, voiceCrossedPause, voicePlayingAtLastPoll;
  boolean transmission,portraitSpeaking,skipTutorial;
  java.util.function.LongSupplier textClock = () -> System.nanoTime() / 1_000_000L;
  final double[] briefingTalk140 = new double[4];
  boolean runtimeText96;
  String[] runtimeRows203;
  String runtimeSenders203="";
  String runtimeHint96="",runtimeStatus96="";
  static final int MAX_MESSAGE_LINES = 11;
  final ArrayList<String> messages = new ArrayList<String>();
  final ArrayList<Double> messageEnds = new ArrayList<Double>();
  final ArrayDeque<Action> pendingSpeech = new ArrayDeque<Action>();

  NativeCampaign(byte[] chk, int player) {
    this(chk,player,false);
  }

  NativeCampaign(byte[] chk, int player, boolean customMap) {
    this(chk,player,customMap,null);
  }

  NativeCampaign(byte[] chk, int player, boolean customMap, PausedVoiceListener listener) {
    pausedVoiceListener=listener;
    if(player<0||player>=12)throw new IllegalArgumentException("Invalid scenario player");
    NativeMapInfo.Scan scan;
    try{scan=NativeMapInfo.scan(chk);}catch(java.io.IOException invalid){throw new IllegalArgumentException(invalid.getMessage(),invalid);}
    textCharset=GameLanguage.scenarioCharset116(chk,scan,customMap&&NativeMapInfo.usesEudMemory113(chk,scan),customMap?GameLanguage.mapCharset():GameLanguage.campaignCharset149(),customMap);
    strings=new NativeScenarioText(chk,scan,textCharset);
    byte[] b=chk;NativeMapInfo.Section forces=scan.last.get("FORC");
    int force=forces!=null&&player<8&&player<forces.length?b[forces.offset+player]&255:-1;
    int record = 0;
    for(NativeMapInfo.Section briefing:scan.briefings)
      for (int t = briefing.offset; t < briefing.offset+briefing.length; t += 2400) {
        // Owner flags select this player, All Players, or the player's force.
        // An unowned briefing must not leak another player's objectives.
        if ((b[t+15]&255)!=13) continue;  // First condition must be Mission Briefing.
        if (b[t+2372+player]==0&&b[t+2372+17]==0
            &&!(force>=0&&force<4&&b[t+2372+18+force]!=0))continue;
        for (int p = t + 320; p < t + 2368; p += 32) {
          int type = b[p + 26] & 255;
          if ((b[p + 28] & 2) != 0) continue;
          if (type == 0) break;
          Action a = new Action();
          a.briefingRecord = record;
          a.type = type;
          a.text = (int)NativeMapInfo.u32(b, p + 4);
          a.sound = (int)NativeMapInfo.u32(b, p + 8);
          a.duration = (int)NativeMapInfo.u32(b, p + 12);
          a.slot = (int)NativeMapInfo.u32(b, p + 16);
          a.adjustment = (int)NativeMapInfo.u32(b, p + 20);
          a.unit = NativeMapInfo.u16(b, p + 24);
          a.modifier = b[p + 27] & 255;
          actions.add(a);

        }
        record++;
      }
  }

  String text(int id) {
    return strings.text(id);
  }

  private void showText(String value, double duration) {
    message = value;
    messageDuration = duration;
    messageRevision++;
  }

  void replay() {
    index = 0;
    briefingRecord = 0;
    objectives = "";
    skipTutorial = false;
    remaining = 0;
    talking = -1;
    Arrays.fill(portraits, -1);
    Arrays.fill(briefingTalk140, 0);
    showText("", 0);
    textRemaining = 0;
    transmission = portraitSpeaking = false;
    transmissionPosition = transmissionDuration = 0;
    NativeBridge.sound(null, 62, false);
  }

  void enterMission() {
    // Briefing state must be cleared even when startup Tips pauses poll().
    index = actions.size();
    remaining = textRemaining = messageUntil = 0;
    transmission = portraitSpeaking = false;
    transmissionPosition = transmissionDuration = 0;
    talking = -1;
    Arrays.fill(portraits, -1);
    Arrays.fill(briefingTalk140, 0);
    missionVoice = 0;
    missionText = 0;
    pendingSpeech.clear();
    forgetVoicePresentation();
    messages.clear();
    messageEnds.clear();
    runtimeHint96=runtimeStatus96="";
    showText("", 0);
    NativeBridge.sound(null, 62, false);
  }

  void enterReplay() {
    enterMission();
    // A seek/view switch replaces the native objective state. Briefing text and
    // the previous viewpoint's zero/nonzero objective must not survive it.
    objectives="";next="";
  }

  void tick(double dt) {
    for (int slot = 0; slot < briefingTalk140.length; slot++)
      briefingTalk140[slot] = Math.max(0, briefingTalk140[slot] - dt);
    if (textRemaining > 0) {
      textRemaining -= dt;
      if (textRemaining <= 0) showText("", 0);
    }
    remaining -= dt;
    if (transmission) transmissionPosition = Math.min(transmissionDuration, transmissionPosition + dt);
    if (remaining > 0) return;
    transmission = false;
    talking = -1;
    for (int guard = 0; guard < 256 && index < actions.size(); guard++) {
      Action a = actions.get(index);
      // The briefing dispatcher returns to the UI at the end of each MBRF record.
      if (a.briefingRecord > briefingRecord) {
        briefingRecord++;
        return;
      }
      index++;
      int slot = a.slot & 255;
      long authored = Integer.toUnsignedLong(a.duration);
      switch (a.type) {
        case 1:
          remaining = authored;
          return;
        case 2:
          if (a.sound != 0) NativeBridge.campaignSound(a.sound);
          break;
        case 3:
          if (a.text != 0) {
            showText(text(a.text), authored);
            textRemaining = authored == 0 ? Double.MIN_VALUE : authored;
          }
          break;
        case 4:
          objectives = text(a.text);
          break;
        case 5:
          if (slot < 4) { portraits[slot] = a.unit; briefingTalk140[slot] = 0; }
          break;
        case 6:
          if (slot < 4) { portraits[slot] = -1; briefingTalk140[slot] = 0; }
          break;
        case 7:
          if (slot >= 4) break;
          talking = slot;
          // Speaking Portrait starts an animation; only Wait/Transmission
          // suspend the script. Authored maps often put Display Text next.
          briefingTalk140[slot] = authored;
          break;
        case 8:
          talking = slot < 4 ? slot : -1;
          if (talking >= 0) briefingTalk140[talking] = 0;
          spokenLength = a.sound == 0 ? 0 : NativeBridge.campaignSound(a.sound);
          long adjustment = Integer.toUnsignedLong(a.adjustment);
          remaining = authored;
          if (a.modifier == 7) remaining = adjustment;
          else if (a.modifier == 8) remaining = (authored + adjustment) & 0xffffffffL;
          else if (a.modifier == 9) remaining = Math.max(0L, authored - adjustment);
          if (a.text != 0) {
            showText(text(a.text), authored);
            textRemaining = authored == 0 ? Double.MIN_VALUE : authored;
          }
          transmission = true;
          transmissionDuration = remaining;
          transmissionPosition = 0;
          return;
        case 9:
          skipTutorial = true;
          break;
      }
    }
  }

  boolean briefingSpeaking140(int slot) {
    return slot >= 0 && slot < 4 && (briefingTalk140[slot] > 0
        || transmission && talking == slot && remaining > 0);
  }

  JSONObject save() throws JSONException {
    JSONObject j=new JSONObject();j.put("objectives",objectives);j.put("message",message);j.put("next",next);
    j.put("talking",talking);j.put("messageUntil",messageUntil);j.put("portraits",new JSONArray(portraits));
    j.put("portraitSpeaking",portraitSpeaking);
    j.put("messages",new JSONArray(messages));
    JSONArray ends = new JSONArray();
    long now = textClock.getAsLong();
    for (double deadline : messageEnds) ends.put(Math.max(0, deadline-now));
    j.put("messageEnds",ends);j.put("textRemainingMs",true);
    j.put("voiceCaptionFirst",voiceCaptionFirst);j.put("voiceCaptionEnd",voiceCaptionEnd);
    j.put("voiceOwnsPortrait",voiceOwnsPortrait);j.put("voiceCrossedPause",voiceCrossedPause);
    j.put("voice",missionVoice);j.put("voiceText",missionText);j.put("voicePosition",NativeBridge.value(19,62));
    JSONArray pending = new JSONArray();
    for (Action a : pendingSpeech) pending.put(new JSONArray(new int[]{a.text,a.sound,a.duration,a.unit,a.hideCaption?1:0}));
    j.put("pendingSpeech",pending);return j;
  }
  void restore(JSONObject j) throws JSONException {
    enterMission();objectives=j.getString("objectives");message=j.getString("message");next=j.getString("next");
    talking=j.getInt("talking");messageUntil=j.getDouble("messageUntil");
    if(talking < -1 || talking > 3 || !Double.isFinite(messageUntil))throw new JSONException("Invalid saved portrait");
    portraitSpeaking=j.optBoolean("portraitSpeaking",false);
    JSONArray portraitsJson=j.getJSONArray("portraits"),lines=j.getJSONArray("messages"),ends=j.getJSONArray("messageEnds");
    if(portraitsJson.length()!=4||lines.length()>MAX_MESSAGE_LINES||lines.length()!=ends.length())throw new JSONException("Invalid saved dialogue");
    for(int i=0;i<4;i++)portraits[i]=portraitsJson.getInt(i);
    long now = textClock.getAsLong();
    int frame = NativeBridge.value(8,0);
    for(int i=0;i<lines.length();i++) {
      double end=ends.getDouble(i);
      if(!Double.isFinite(end))throw new JSONException("Invalid saved text timer");
      double milliseconds=j.optBoolean("textRemainingMs")?end:(end-frame)*42.;
      appendMessage(lines.getString(i),now+Math.max(0,milliseconds));
    }
    message=String.join("\n",messages);
    missionVoice=j.optInt("voice");missionText=j.optInt("voiceText");int position=j.optInt("voicePosition",-1);
    boolean hasRecording=missionVoice!=0 && position>=0 && NativeBridge.campaignSound(missionVoice)>0;
    if(hasRecording)NativeBridge.seekSound(62,position);
    voicePlayingAtLastPoll=hasRecording;
    if(j.has("voiceCaptionFirst")) {
      int first=j.getInt("voiceCaptionFirst"), end=j.getInt("voiceCaptionEnd");
      if(first<0 || end<first || end>messages.size())throw new JSONException("Invalid saved voice captions");
      voiceCaptionFirst=first;voiceCaptionEnd=end;
      voiceOwnsPortrait=j.optBoolean("voiceOwnsPortrait") && talking>=0;
      voiceCrossedPause=j.optBoolean("voiceCrossedPause");
    } else if(hasRecording) {
      // Older saves carry the voice's text ID, but no row ownership. Recover
      // only an unambiguous match so identical independent text survives.
      List<String> voiceLines=Arrays.asList(messageLines(text(missionText)).split("\n",-1));
      int start=Collections.indexOfSubList(messages,voiceLines);
      if(missionText!=0 && start>=0 && start==Collections.lastIndexOfSubList(messages,voiceLines)) {
        voiceCaptionFirst=start;voiceCaptionEnd=start+voiceLines.size();
      }
      voiceOwnsPortrait=talking>=0 && !portraitSpeaking;
    }
    JSONArray pending=j.optJSONArray("pendingSpeech");
    if(pending!=null) {
      if(pending.length()>128)throw new JSONException("Too many queued transmissions");
      for(int i=0;i<pending.length();i++) {
        JSONArray row=pending.getJSONArray(i);if(row.length()!=4 && row.length()!=5)throw new JSONException("Invalid queued transmission");
        Action a=new Action();a.text=row.getInt(0);a.sound=row.getInt(1);a.duration=row.getInt(2);a.unit=row.getInt(3);a.hideCaption=row.optInt(4)==1;
        pendingSpeech.add(a);
      }
    }
  }

  private static String messageLines(String value) {
    // In-game form feed is a line break. Carriage returns are zero-width;
    // preserve blank lines because UMS maps use them to clear/refresh text.
    return value.replace("\r", "").replace('\f', '\n');
  }

  private void removeMessage(int index) {
    messages.remove(index);messageEnds.remove(index);
    if(index<voiceCaptionFirst)voiceCaptionFirst--;
    if(index<voiceCaptionEnd)voiceCaptionEnd--;
  }

  void appendMessage(String value, double end) {
    appendMessage(value,end,false);
  }

  private void appendMessage(String value, double end, boolean belongsToVoice) {
    String[] lines=messageLines(value).split("\n",-1);
    int from=Math.max(0,lines.length-MAX_MESSAGE_LINES);
    for(int i=from;i<lines.length;i++) {
      messages.add(lines[i]);messageEnds.add(end);
      if(messages.size()>MAX_MESSAGE_LINES)removeMessage(0);
    }
    if(belongsToVoice) {
      voiceCaptionEnd=messages.size();
      voiceCaptionFirst=voiceCaptionEnd-(lines.length-from);
    }
  }

  boolean rescueCue151(int sound) {
    if (sound == 0) return false;
    // Campaigns can explicitly use a different race's rescue cue. Preserve
    // that authored recording and recognize the path independently of locale.
    String path = NativeArt.normal(text(sound));
    String name = path.substring(path.lastIndexOf('/') + 1);
    return name.equals("trescue.wav") || name.equals("zrescue.wav") || name.equals("prescue.wav");
  }

  void observeMissionPause() {
    // Channel 62 advances in the audio mixer even when simulation frames stop.
    // Include a final audio block that drained after the last running frame
    // but before the game thread processed the pause input.
    if((voiceOwnsPortrait || voiceCaptionFirst<voiceCaptionEnd)
        && (voicePlayingAtLastPoll || NativeBridge.playing(62)))
      voiceCrossedPause=true;
  }

  private void forgetVoicePresentation() {
    voiceCaptionFirst=voiceCaptionEnd=0;
    voiceOwnsPortrait=voiceCrossedPause=voicePlayingAtLastPoll=false;
  }

  private void finishPausedVoice() {
    if(pausedVoiceListener!=null)pausedVoiceListener.finished(missionText,missionVoice);
    for(int i=voiceCaptionEnd-1;i>=voiceCaptionFirst;i--)removeMessage(i);
    if(voiceOwnsPortrait)talking=-1;
    forgetVoicePresentation();
  }

  private void present(Action a, int frame, long now) {
    portraitSpeaking=false;
    int length=0;
    if(a.sound!=0) {
      // A queued voice can start just as the audio thread finishes the last
      // sample. Retire the previous owner before recording the new one.
      if(voiceCrossedPause)finishPausedVoice();
      forgetVoicePresentation();
      missionVoice=a.sound;missionText=a.text;length=NativeBridge.campaignSound(a.sound);
    }
    voiceOwnsPortrait=length>0;
    portraits[0]=a.unit;talking=0;
    int duration=Math.max(length,Math.max(0,a.duration));
    String value=text(a.text);
    if(!a.hideCaption&&!runtimeText96&&!value.isEmpty()) {
      appendMessage(value,now+Math.max(duration,strings.displayDuration(a.text)),length>0);
    }
    messageUntil=frame+Math.max(duration,3000)/42.;
  }

  // Captured paths contain raw map-codepage bytes. Keep them intact across JNI.
  private static native void playCapturedEffect197(int id, byte[] path);

  static byte[] capturedSoundPath197(String field) {
    return eventBytes223(field,'s',259);
  }

  private static byte[] eventBytes223(String field,char marker,int limit) {
    if (field.isEmpty() || field.charAt(0)!=marker || field.length()>2*limit+1 || field.length()%2==0) return null;
    byte[] path = new byte[field.length() / 2];
    for (int i = 0; i < path.length; i++) {
      int high = Character.digit(field.charAt(1 + 2 * i), 16);
      int low = Character.digit(field.charAt(2 + 2 * i), 16);
      if (high < 0 || low < 0) return null;
      path[i] = (byte)((high << 4) | low);
    }
    return path;
  }

  void poll() {
    if(voiceCrossedPause && !NativeBridge.playing(62))finishPausedVoice();
    int frame = NativeBridge.value(8, 0);
    long now = textClock.getAsLong();
    runtimeText96=NativeBridge.value(41,0)==1;
    if(runtimeText96){messages.clear();messageEnds.clear();voiceCaptionFirst=voiceCaptionEnd=0;}
    // Old saves stored queued dialogue. Deliver already-issued actions before new events.
    while(!pendingSpeech.isEmpty())present(pendingSpeech.removeFirst(),frame,now);
    for (String row : NativeBridge.text(5).split("\n")) {
      String[] a = row.split("\t");
      if (a.length < 5) continue;
      int type,id,wav,duration,unit;
      try {
        // Native events export string operands with %u. Keep their raw bits;
        // classic WORD narrowing belongs to the eventual string consumer.
        type=Integer.parseInt(a[0]);id=Integer.parseUnsignedInt(a[1]);wav=Integer.parseUnsignedInt(a[2]);
        duration=(int)Math.max(0,Math.min(Integer.MAX_VALUE,Long.parseLong(a[3])));unit=Integer.parseInt(a[4]);
      }catch(NumberFormatException invalid){continue;}
      if (type == 216) {
        // Ordered native Escape skip: discard current and queued cinematic
        // speech/text before any later events from the resumed trigger.
        pendingSpeech.clear();messages.clear();messageEnds.clear();forgetVoicePresentation();
        missionVoice=missionText=0;talking=-1;portraitSpeaking=false;
        transmission=false;remaining=textRemaining=messageUntil=0;
        transmissionPosition=transmissionDuration=0;
        Arrays.fill(portraits,-1);showText("",0);
        NativeBridge.sound(null,62,false);
        continue;
      }
      if (type == 41) {
        boolean retail=a.length>5 && a[5].equals("r223");
        if (!retail || id!=0) {
          byte[] captured=retail && a.length>6 ? eventBytes223(a[6],'n',31) : null;
          String name=captured!=null ? NativeScenarioText.decode(captured,0,captured.length,textCharset)
              : retail ? strings.nextScenarioName(id) : text(id);
          next=NativeArt.normal(name);
        }
      }
      if (type==223 && a.length>5) {
        byte[] bytes=eventBytes223(a[5],'t',217);
        if(bytes!=null && !runtimeText96)appendMessage(NativeScenarioText.decode(bytes,0,bytes.length,textCharset),now+7000);
      }
      if (type == 12) objectives = text(id);
      if (type == 8) {
        if (a.length == 5) NativeBridge.campaignEffect(wav);
        else {
          byte[] path = capturedSoundPath197(a[5]);
          if (path != null) playCapturedEffect197(wav, path);
        }
      }
      if (type == 7) {
        Action speech=new Action();speech.text=id;speech.sound=wav;speech.duration=duration;speech.unit=unit;
        speech.hideCaption=a.length>5 && a[5].equals("h");
        present(speech,frame,now);
      }
      if (type == 9&&!runtimeText96 && !(a.length>5 && a[5].equals("h"))) {
        String value = text(id);
        if (!value.isEmpty()) {
          appendMessage(value,now+strings.displayDuration(id));
        }
      }
      if(type==29) {
        voiceOwnsPortrait=false;
        portraits[0]=unit;talking=unit>=0&&unit<228?0:-1;portraitSpeaking=talking>=0;
        messageUntil=frame+Math.max(0,duration)/42.;
      }
    }

    for (int i = messages.size() - 1; i >= 0; i--) if (now >= messageEnds.get(i)) {
      if (i>=voiceCaptionFirst && i<voiceCaptionEnd && NativeBridge.playing(62)) continue;
      removeMessage(i);
    }
    if(runtimeText96){
      String[] rows=runtimeRows96(NativeBridge.text(16),textCharset);
      runtimeRows203=rows;runtimeSenders203=NativeBridge.text(22);
      message=runtimeOrdinary96(rows);runtimeHint96=rows[11];runtimeStatus96=rows[12];
    }else{runtimeRows203=null;runtimeSenders203="";message=String.join("\n",messages);runtimeHint96=runtimeStatus96="";}
    if (frame >= messageUntil && (portraitSpeaking||!NativeBridge.playing(62))) {
      talking = -1;portraitSpeaking=false;
    }
    voicePlayingAtLastPoll=NativeBridge.playing(62);
    String[] status = NativeBridge.text(6).split("\t");
    if (status.length > 0) {
      try{int i=Integer.parseInt(status[0]);if(i!=0)objectives=text(i);}catch(NumberFormatException ignored){}
    }
  }

  static String runtimeMessage96(String wire) {
    return runtimeOrdinary96(runtimeRows96(wire));
  }
  static String runtimeMessage96(String wire,Charset charset) {
    return runtimeOrdinary96(runtimeRows96(wire,charset));
  }
  private static String runtimeOrdinary96(String[] rows) {
    boolean visible=false;for(int i=0;i<11;++i)visible|=!rows[i].isEmpty();
    return visible?String.join("\n",Arrays.copyOf(rows,11)):"";
  }
  private static String[] emptyRuntimeRows96(){String[] rows=new String[13];Arrays.fill(rows,"");return rows;}
  private static String[] runtimeRows96(String wire) {
    return runtimeRows96(wire,GameLanguage.charset());
  }
  private static String[] runtimeRows96(String wire,Charset charset) {
    // Eleven fixed rows in native ring order, including blank/expired rows.
    // Two special rows follow: upper-right text and command/status feedback.
    // Do not route these through the immutable CHK cache or append duplicates.
    if(wire==null||wire.length()>5+13*(1+218*2))return emptyRuntimeRows96();
    String[] rows=wire.split("\n",-1);if(rows.length!=14||!rows[0].equals("EUD96"))return emptyRuntimeRows96();
    String[] decoded=new String[13];
    for(int row=0;row<13;++row){
      String hex=rows[row+1];if((hex.length()&1)!=0||hex.length()>436)return emptyRuntimeRows96();
      byte[] bytes=new byte[hex.length()/2];
      for(int i=0;i<bytes.length;++i){int high=Character.digit(hex.charAt(i*2),16),low=Character.digit(hex.charAt(i*2+1),16);
        if(high<0||low<0||(high|low)==0)return emptyRuntimeRows96();bytes[i]=(byte)((high<<4)|low);}
      decoded[row]=messageLines(NativeScenarioText.decode(bytes,0,bytes.length,charset));
    }
    return decoded;
  }
}
