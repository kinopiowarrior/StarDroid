package org.openbw.androidtest;
import java.io.*;
import java.nio.file.*;
import java.nio.charset.StandardCharsets;
import java.util.*;
import org.json.*;
/** Named retail text keys mapped back to the engine's stable one-based IDs. */
final class ClassicStrings140 {
  private static final String[] NETWORK = (
      "strDELETE_ERR_s strREPLACE_ERR_s strCONFIRM_REPLACE_s strCONFIRM_DELETE_s strSAVE_TOO_MANY_ERR strRESERVED_FILENAME strZERG strTERRAN " +
      "strPROTOSS strRANDOM strCOMPUTER strHOURS strHOUR strMINUTES strMINUTE strCONTINUEWARNING " +
      "strBADFILECHARS errCANTPLACE_sdd strTEAM1 strTEAM2 strTEAM3 strTEAM4 strFORCE1 strFORCE2 " +
      "strFORCE3 strFORCE4 strOBSERVER strOBSERVERS strNATION_TERRAN_0 strNATION_TERRAN_1 strNATION_TERRAN_2 strNATION_TERRAN_3 " +
      "strNATION_TERRAN_4 strNATION_TERRAN_5 strNATION_TERRAN_6 strNATION_TERRAN_7 strNATION_ZERG_0 strNATION_ZERG_1 strNATION_ZERG_2 strNATION_ZERG_3 " +
      "strNATION_ZERG_4 strNATION_ZERG_5 strNATION_ZERG_6 strNATION_ZERG_7 strNATION_PROTOSS_0 strNATION_PROTOSS_1 strNATION_PROTOSS_2 strNATION_PROTOSS_3 " +
      "strNATION_PROTOSS_4 strNATION_PROTOSS_5 strNATION_PROTOSS_6 strNATION_PROTOSS_7 strELIMINATED_s strELIMINATED_d strLEFTGAME strDROPPED " +
      "strPAUSED_sd strRESUMED_s strMSGSENT strEXITBLOCKED strMAXUNITS strCANTCREATE strTARGET strLOCATION " +
      "strCHEATON strCHEATOFF strNEW_OBSERVER_REMOTE strNEW_OBSERVER_LOCAL strFIRSTLATENCY_s strFIRSTLATENCY_s-1 strFIRSTLATENCY_s-2 strDEFAULTNAME " +
      "strILLEGAL_TEAMS strPLAYER_JOINED strPLAYER_LEFT strPLAYER_WAS_DROPPED strIGNORING_PLAYER strUNIGNORING_PLAYER strWHISPER_TO strWHISPER_FROM " +
      "strERROR_GENERAL_NETWORK strERROR_STANDARD_SNP strERROR_INITIALIZE_PROVIDER strERROR_INVALID_DEVICE strERROR_INVALID_PROVIDER strERROR_REGISTER_EVENTS strERROR_INVALID_PLAYER strERROR_INVALID_CHARACTER " +
      "strERROR_JOINING_GAME strERROR_JOINING_BAD_VERSION strERROR_SEND_MESSAGE strERROR_CREATE_SINGLE strERROR_INVALID_OPTIONS strERROR_CREATE_MULTI strERROR_NO_SAVE_FILE strERROR_START_GAME_FAILED " +
      "strERROR_LOAD_MAP strERROR_LOADING_SAVE_FILE strERROR_NO_SAVE_SCM strERROR_FD_STARTUP strERROR_SAVE strERROR_CAMPAIGN_OPTIONS strERROR_SPAWN_CREATE_SINGLE strERROR_SPAWN_CREATE_MULTI " +
      "strERROR_SPAWN_JOIN_MULTI strERROR_CAMPAIGN_LINK strNET_UPGRADE_FAIL strSYNC_ERROR strSAVING strSCREEN_CAPTURE_s strBNET_REPORT_PLAYER strBNET_REPORT_GAME " +
      "strBNET_REPORT_OVERVIEW strBNET_REPORT_UNITS strBNET_REPORT_INFRASTRUCTURE strBNET_REPORT_RESOURCES strOBJ_MELEE strOBJ_GREED_2500 strOBJ_GREED_5000 strOBJ_GREED_7500 " +
      "strOBJ_GREED_10000 strOBJ_SLAUGHTER strOBJ_CTF strOBJ_SUDDENDEATH strCTF_TAKEN_s strCTF_TAKEN_s-1 strCTF_RETURNED_s strCTF_RETURNED_s-1 " +
      "strCTF_CAPTURED_s strCTF_CAPTURED_s-1 strVOICE_NOT_SETUP strVOICE_MULTI_ONLY strVOICE_NODIRECTSOUND strVOICE_VOXERRORFNF strVOICE_SNDALLOCATED strVOICE_VOXINTERNAL " +
      "strVOICE_CAPTUREINIT strVOICE_SNDGENERIC strVOICE_VOICEINIT strMUSIC_ON_NETDRIVE strRACE_ERR_ZERG strRACE_ERR_PROTOSS strRACE_ERR_TERRAN_EXP strRACE_ERR_ZERG_EXP " +
      "strNATION_EXP_TERRAN_0 strNATION_EXP_TERRAN_1 strNATION_EXP_TERRAN_2 strNATION_EXP_TERRAN_3 strNATION_EXP_TERRAN_4 strNATION_EXP_TERRAN_5 strNATION_EXP_TERRAN_6 strNATION_EXP_TERRAN_7 " +
      "strNATION_EXP_ZERG_0 strNATION_EXP_ZERG_1 strNATION_EXP_ZERG_2 strNATION_EXP_ZERG_3 strNATION_EXP_ZERG_4 strNATION_EXP_ZERG_5 strNATION_EXP_ZERG_6 strNATION_EXP_ZERG_7 " +
      "strNATION_EXP_PROTOSS_0 strNATION_EXP_PROTOSS_1 strNATION_EXP_PROTOSS_2 strNATION_EXP_PROTOSS_3 strNATION_EXP_PROTOSS_4 strNATION_EXP_PROTOSS_5 strNATION_EXP_PROTOSS_6 strNATION_EXP_PROTOSS_7").split(" ");
  static void convert(File root) throws IOException {
    File rez=new File(root,"rez");
    Map<String,String> labels=ClassicLayouts140.labels(Files.readAllBytes(new File(rez,"network.json").toPath()));
    List<String> values=new ArrayList<>();
    for(String key:NETWORK){String value=labels.get(key.toLowerCase(Locale.ROOT));if(value==null)throw new IOException("Classic network text is missing: "+key);values.add(value);}
    Files.write(new File(rez,"network.tbl").toPath(),table(values));
    File tips=new File(rez,"tips_txt.json");
    if(tips.isFile()){
      byte[] data=Files.readAllBytes(tips.toPath());
      Map<String,String> text=ClassicLayouts140.labels(data);
      try{
        String json=new String(data,StandardCharsets.UTF_8);if(json.startsWith("\ufeff"))json=json.substring(1);
        JSONArray rows=new JSONArray(json);values.clear();
        for(int i=0;i<rows.length();i++){JSONObject row=rows.getJSONObject(i);String key=row.optString("Key",row.optString("id"));values.add(text.getOrDefault(key.toLowerCase(Locale.ROOT),""));}
        Files.write(new File(rez,"tips.tbl").toPath(),table(values));
      }catch(JSONException e){throw new IOException("Invalid classic tip text.",e);}
    }
  }
  static byte[] table(List<String> values)throws IOException {
    if(values.isEmpty()||values.size()>10000)throw new IOException("Invalid classic text count.");
    int size=2+2*values.size();List<byte[]> encoded=new ArrayList<>();
    for(String value:values){if(value.indexOf('\0')>=0)throw new IOException("Invalid classic text value.");byte[] b=value.getBytes(StandardCharsets.UTF_8);if(b.length>65535-size-1)throw new IOException("Classic text table is too large.");encoded.add(b);size+=b.length+1;}
    byte[] result=new byte[size];put(result,0,values.size());int offset=2+2*values.size();
    for(int i=0;i<encoded.size();i++){byte[] b=encoded.get(i);put(result,2+i*2,offset);System.arraycopy(b,0,result,offset,b.length);offset+=b.length+1;}
    return result;
  }
  private static void put(byte[] b,int at,int value){b[at]=(byte)value;b[at+1]=(byte)(value>>>8);}
  private ClassicStrings140(){}
}
