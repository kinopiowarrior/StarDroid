package org.openbw.androidtest;
import java.util.*;
class Score{
 static void rank(int[] types,int[] results,int[] scores){
   List<int[]> rows=new ArrayList<>();
   for(int i=0;i<types.length;i++){
     int[] r=new int[19]; r[16]=i;r[17]=results[i]==1?3:results[i];r[18]=types[i];r[12]=scores[i];
     rows.add(r);
   }
   List<String> labels=new ArrayList<>();List<Integer> levels=new ArrayList<>();
   for (int i=0;i<rows.size();i++){labels.add(""+i);levels.add(i);}
   ResultTally224.rank226(rows,labels,levels,1);
   for (int i=0;i<rows.size();i++)if(levels.get(i)!=rows.get(i)[16]||!labels.get(i).equals(""+rows.get(i)[16]))throw new AssertionError();
   System.out.print("Android "+Arrays.toString(types)+" "+Arrays.toString(results)+" "+Arrays.toString(scores)+" ");
   System.out.println(Arrays.toString(rows.stream().mapToInt(r->r[16]).toArray()));
 }
 public static void main(String[] args){
   rank(new int[]{2,2},new int[]{0,0},new int[]{50,100});
   rank(new int[]{2,2,2},new int[]{0,0,0},new int[]{50,50,100});
   rank(new int[]{2,2,2},new int[]{1,2,0},new int[]{25,200,100});
   rank(new int[]{2,1,1},new int[]{1,2,1},new int[]{100,200,10});
   rank(new int[]{2,2,2},new int[]{1,2,2},new int[]{10,200000000,20});
   rank(new int[]{2,2},new int[]{0,0},new int[]{1,268435456});
 }
}
