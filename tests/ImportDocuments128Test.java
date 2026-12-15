package org.openbw.androidtest;

import android.content.*;
import android.database.Cursor;
import android.net.Uri;
import java.io.*;
import java.nio.file.*;
import java.util.*;

/** Production SAF adapter with deterministic provider/grant/lifecycle doubles. */
public final class ImportDocuments128Test {
  interface Action {void run()throws Exception;}
  static int cases,checks,failures;
  static void need(boolean value,String message){checks++;if(!value)throw new AssertionError(message);}
  static void test(String name,Action action)throws Exception{cases++;try{action.run();System.out.println("PASS "+name);}catch(Exception|AssertionError e){failures++;System.out.println("FAIL "+name+": "+e);e.printStackTrace(System.out);}}
  static void rejects(Action action)throws Exception{boolean failed=false;try{action.run();}catch(IOException e){failed=true;}need(failed,"Expected IOException");}
  static Uri uri(String name){return Uri.parse("content://test/"+name);}
  static final class Provider extends ContentResolver {
    final Map<Uri,String> names=new HashMap<>();final Map<Uri,byte[]> data=new HashMap<>();
    final List<UriPermission> grants=new ArrayList<>();final List<Uri> acquired=new ArrayList<>(),released=new ArrayList<>();
    final Set<Uri> noPersist=new HashSet<>(),noRelease=new HashSet<>();
    int queries,closes,opens;boolean listFails,queryFails,queryNull,queryEmpty,openDenied;
    public Cursor query(Uri uri,String[] projection,String selection,String[] args,String order){queries++;if(queryFails)throw new SecurityException("Provider unavailable");if(queryNull)return null;return new Cursor(){public boolean moveToFirst(){return !queryEmpty;}public String getString(int index){return names.get(uri);}public int getColumnIndex(String name){return 0;}public void close(){closes++;}};}
    public InputStream openInputStream(Uri uri)throws IOException{opens++;if(openDenied)throw new SecurityException("Provider revoked");byte[] bytes=data.get(uri);return bytes==null?null:new ByteArrayInputStream(bytes);}
    public List<UriPermission> getPersistedUriPermissions(){if(listFails)throw new SecurityException("Cannot inspect grants");return new ArrayList<>(grants);}
    public void takePersistableUriPermission(Uri uri,int flags){need(flags==Intent.FLAG_GRANT_READ_URI_PERMISSION,"Write grant requested");if(noPersist.contains(uri))throw new SecurityException("Temporary only");acquired.add(uri);grants.add(new UriPermission(uri,true));}
    public void releasePersistableUriPermission(Uri uri,int flags){need(flags==Intent.FLAG_GRANT_READ_URI_PERMISSION,"Write grant released");released.add(uri);if(noRelease.contains(uri))throw new SecurityException("Grant already revoked");grants.removeIf(p->p.getUri().equals(uri)&&p.isReadPermission());}
  }
  public static void main(String[] args)throws Exception{
    test("cancelled and empty selections",()->{need(ImportDocuments.selected(null).isEmpty(),"Null picker result changed state");need(ImportDocuments.selected(new Intent()).isEmpty(),"Empty picker result changed state");});
    test("single URI selection",()->{Uri one=uri("one");List<Uri> selected=ImportDocuments.selected(new Intent().setData(one));need(selected.size()==1&&selected.get(0).equals(one),"Single document lost");});
    test("multi-select preserves order and removes duplicate or empty items",()->{Uri one=uri("one"),two=uri("two");List<Uri> selected=ImportDocuments.selected(new Intent().setData(uri("unused")).setClipData(new ClipData(two,null,one,two)));need(selected.equals(Arrays.asList(two,one)),"ClipData order or unique URI contract changed");});
    test("empty ClipData falls back to data URI",()->{Uri one=uri("one");need(ImportDocuments.selected(new Intent().setData(one).setClipData(new ClipData((Uri)null))).equals(Arrays.asList(one)),"Fallback URI lost");});
    test("provider names resolve lazily once and close cursor",()->{Provider p=new Provider();Uri one=uri("one");p.names.put(one,"maps.part01.rar");List<ArchiveImports.Source> sources=ImportDocuments.sources(p,Arrays.asList(one));need(p.queries==0&&p.opens==0,"Provider read occurred while creating UI selection");need(sources.get(0).name().equals("maps.part01.rar"),"Display name lost");need(sources.get(0).name().equals("maps.part01.rar")&&p.queries==1&&p.closes==1,"Display query not cached or cursor leaked");});
    test("unavailable or empty display names have stable fallback",()->{for(int kind=0;kind<5;kind++){Provider p=new Provider();Uri one=uri("one");if(kind==0)p.queryFails=true;if(kind==1)p.queryNull=true;if(kind==2)p.queryEmpty=true;if(kind==3)p.names.put(one,"");ArchiveImports.Source s=ImportDocuments.sources(p,Arrays.asList(one)).get(0);need(s.name()!=null&&!s.name().isEmpty(),"Null display name escaped adapter");String name=s.name();need(name.equals(s.name())&&p.queries==1,"Fallback query repeated");}});
    test("stream bytes use original selected URI",()->{Provider p=new Provider();Uri one=uri("one");p.data.put(one,new byte[]{5,7});ArchiveImports.Source s=ImportDocuments.sources(p,Arrays.asList(one)).get(0);try(InputStream in=s.open()){need(in.read()==5&&in.read()==7&&in.read()==-1,"Wrong provider stream");}need(p.opens==1,"Source opened more than once");});
    test("lost temporary permission gives IOException",()->{Provider p=new Provider();p.openDenied=true;rejects(()->ImportDocuments.sources(p,Arrays.asList(uri("one"))).get(0).open());});
    test("existing read grants survive import",()->{Provider p=new Provider();Uri one=uri("one");p.grants.add(new UriPermission(one,true));try(ImportDocuments.Grants g=ImportDocuments.acquire(p,Arrays.asList(one,one))){need(p.acquired.isEmpty(),"Existing grant reacquired");}need(p.released.isEmpty()&&p.grants.size()==1,"Existing read grant revoked");});
    test("new grants acquired and released once",()->{Provider p=new Provider();Uri one=uri("one"),two=uri("two");ImportDocuments.Grants g=ImportDocuments.acquire(p,Arrays.asList(one,two,one));need(p.acquired.equals(Arrays.asList(one,two)),"Duplicate acquisition or wrong selected set");g.close();g.close();need(p.released.equals(Arrays.asList(one,two)),"New grants were not released exactly once");});
    test("temporary-only providers do not block other grants",()->{Provider p=new Provider();Uri one=uri("one"),two=uri("two");p.noPersist.add(one);try(ImportDocuments.Grants g=ImportDocuments.acquire(p,Arrays.asList(one,two))){need(p.acquired.equals(Arrays.asList(two)),"Temporary-only provider blocked all imports");}need(p.released.equals(Arrays.asList(two)),"Unowned temporary grant revoked");});
    test("one revoke failure does not leak later grants",()->{Provider p=new Provider();Uri one=uri("one"),two=uri("two");p.noRelease.add(one);try(ImportDocuments.Grants g=ImportDocuments.acquire(p,Arrays.asList(one,two))){}need(p.released.equals(Arrays.asList(one,two)),"Release stopped on first provider failure");});
    test("unknown existing grant ownership is never revoked",()->{Provider p=new Provider();Uri one=uri("one");p.grants.add(new UriPermission(one,true));p.listFails=true;try(ImportDocuments.Grants g=ImportDocuments.acquire(p,Arrays.asList(one))){}need(p.acquired.isEmpty()&&p.released.isEmpty(),"Import took ownership of an unknown preexisting read grant");});
    test("write-only preexisting permission gains independent read ownership",()->{Provider p=new Provider();Uri one=uri("one");p.grants.add(new UriPermission(one,false));try(ImportDocuments.Grants g=ImportDocuments.acquire(p,Arrays.asList(one))){need(p.acquired.equals(Arrays.asList(one)),"Write-only permission counted as existing read");}need(p.grants.size()==1&&!p.grants.get(0).isReadPermission(),"Preexisting write permission revoked");});
    test("selected multipart source names group after lazy resolution",()->{Provider p=new Provider();Uri a=uri("a"),b=uri("b");p.names.put(a,"maps.part02 (1).rar");p.names.put(b,"maps.part01.rar");List<ArchiveImports.Source> sources=ImportDocuments.sources(p,ImportDocuments.selected(new Intent().setClipData(new ClipData(a,b))));need(p.queries==0,"SAF name query happened during selection");List<ArchiveImports.Group> groups=ArchiveImports.groups(sources);need(groups.size()==1&&groups.get(0).volumeNames.equals(Arrays.asList("maps.part01.rar","maps.part02.rar")),"Provider renamed multipart source did not group");need(p.opens==0&&p.closes==2,"Grouping read data or leaked provider cursors");});
    System.out.println("RESULT {\"passed\":"+(failures==0)+",\"checks\":"+checks+",\"cases\":"+cases+",\"failures\":"+failures+"}");
    if(failures>0)throw new AssertionError(failures+" cases failed");
  }
}
