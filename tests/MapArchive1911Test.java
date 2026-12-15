package org.openbw.androidtest;
import java.io.*;
import java.nio.file.*;
import java.util.*;

/** Exercises the production inspection and lossless map envelope, not a parser stub. */
public final class MapArchive1911Test {
  public static void main(String[] args)throws Exception {
    File root=new File(args[0]);boolean baseline=args.length>1&&args[1].equals("baseline");int cases=0,checks=0;
    for(String line:Files.readAllLines(new File(root,"cases.tsv").toPath())) {
      String[] row=line.split("\t");String name=row[0];boolean valid=Boolean.parseBoolean(row[baseline?4:1]);
      boolean whole=Boolean.parseBoolean(row[2]);int limit=Integer.parseInt(row[3]);File input=new File(root,"fixtures/"+name+".scx");
      NativeMapArchive.Plan plan;
      try{plan=NativeMapArchive.inspect(input,limit);}
      catch(IOException rejected){if(valid)throw new AssertionError(name+": "+rejected,rejected);cases++;checks++;continue;}
      if(!valid)throw new AssertionError(name+": invalid archive accepted");
      if(plan.bytes>limit||plan.length!=input.length())throw new AssertionError(name+": incorrect bounds");checks+=2;
      if(!baseline&&whole&&(plan.ranges.size()!=1||plan.ranges.get(0).offset!=0||plan.ranges.get(0).length!=input.length()))
        throw new AssertionError(name+": protected archive was reduced to sparse ranges");checks++;
      ByteArrayOutputStream encoded=new ByteArrayOutputStream();NativeMapArchive.write(input,plan,encoded);
      if(encoded.size()!=plan.bytes)throw new AssertionError(name+": envelope size mismatch");checks++;
      File restored=new File(root,(baseline?"baseline-restored/":"restored/")+name+".scx");restored.getParentFile().mkdirs();
      NativeMapArchive.restore(new ByteArrayInputStream(encoded.toByteArray()),plan.bytes,limit,restored);
      boolean equal=Arrays.equals(Files.readAllBytes(input.toPath()),Files.readAllBytes(restored.toPath()));
      if(baseline&&whole) {
        if(equal)throw new AssertionError(name+": baseline sparse loss did not reproduce");
      } else if(!equal)throw new AssertionError(name+": raw bytes changed in envelope roundtrip");checks++;
      cases++;
    }
    System.out.println("{\"passed\":true,\"cases\":"+cases+",\"checks\":"+checks+",\"baseline\":"+baseline+"}");
  }
}
