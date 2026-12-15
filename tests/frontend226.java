package org.openbw.androidtest;

import java.util.ArrayList;
import java.util.List;
import java.util.Arrays;

public final class frontend226 {
    static void verify(int[] slots, int[] types, int[] states, int[] score, int... expected) {
        List<int[]> rows = new ArrayList<>();
        List<Integer> difficulty = new ArrayList<>();
        List<String> names = new ArrayList<>();
        for (int j=0; j<slots.length; j++) {
            int[] r = new int[19];
            r[16]=slots[j]; r[17]=states[j]; r[18]=types[j]; r[12]=score[j];
            rows.add(r);
            names.add("slot-" + slots[j]);
            difficulty.add(slots[j]);
        }
        for (int tab : new int[]{1,2,1,3,0,1}) {
            ResultTally224.rank226(rows, names, difficulty, tab);
            for (int i=0; i<slots.length; i++) {
                int slot = rows.get(i)[16];
                if (slot != difficulty.get(i) || !names.get(i).equals("slot-" + slot))
                    throw new AssertionError("metadata moved separately");
                if ((tab==1 || tab==0) && slot != expected[i])
                    throw new AssertionError(Arrays.toString(score) + " at " + i + " got " + slot);
            }
        }
    }
    public static void main(String[] args) {
        int[] slots = {0,1,2}, human={2,2,2}, none={0,0,0};
        verify(slots,human,none,new int[]{50,50,100},2,1,0);
        verify(slots,human,new int[]{3,2,0},new int[]{25,200,100},0,2,1);
        verify(slots,new int[]{2,1,11},new int[]{3,2,3},new int[]{100,200,10},0,1,2);
        verify(new int[]{0,1},new int[]{2,2},new int[]{0,0},new int[]{1,268435456},0,1);
        verify(new int[]{2,4,7},human,none,new int[]{50,50,100},7,2,4);
        verify(new int[]{7,4,2},human,none,new int[]{50,50,100},2,4,7);
        System.out.println("PASS #395-398 results across all tabs, sparse slots and metadata");
    }
}
