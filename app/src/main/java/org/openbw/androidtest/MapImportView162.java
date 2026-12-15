package org.openbw.androidtest;

import java.io.File;
import java.util.*;

/** A completed explicit import must reveal its maps, including BW-only packs. */
final class MapImportView162 {
  static final class Plan {
    final boolean expansion,switched;
    final List<File> visible;
    final File selected;
    final int importedVisible;
    Plan(boolean expansion,boolean switched,List<File> visible,File selected,int importedVisible) {
      this.expansion=expansion;this.switched=switched;this.visible=visible;
      this.selected=selected;this.importedVisible=importedVisible;
    }
  }
  static Plan plan(MapImportState.Snapshot state,List<NativeMapCatalog113.Entry> catalog,boolean expansion,int sort) {
    LinkedHashSet<File> imported=new LinkedHashSet<>(state.installed);
    if(imported.isEmpty()&&state.first!=null)imported.add(state.first);
    boolean bw=expansion;
    // Brood War can list both formats. Do not weaken the StarCraft admission
    // rule: switch the browser explicitly only after a successful import.
    for(NativeMapCatalog113.Entry entry:catalog)
      if(entry.file!=null&&imported.contains(entry.file)&&entry.expansionRequirement116!=MapExpansion116.CLASSIC)bw=true;
    List<File> visible=NativeMapCatalog113.filter(catalog,0,sort,bw);
    Set<File> visibleSet=new HashSet<>(visible);
    File selected=null;int count=0;
    for(File map:imported)if(visibleSet.contains(map)){if(selected==null)selected=map;count++;}
    return new Plan(bw,bw!=expansion,visible,selected,count);
  }
}
