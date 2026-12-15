package org.openbw.androidtest;

import java.text.Normalizer;
import java.util.ArrayList;
import java.util.List;

/** Player attribution is kept outside the display text and never sent to the simulation. */
final class GameChat203 {
  static final class Line {
    final String text;
    final int slot,start,end;

    private Line(int slot,String text,int start,int end){
      this.slot=slot;this.text=text;this.start=start;this.end=end;
    }
    static Line player(int slot,String prefix,String name,String body){
      String lead=literal(prefix),sender=literal(name);
      if(slot<0||slot>=8||sender.isEmpty())return plain(lead+(sender.isEmpty()?"":sender+": ")+literal(body));
      return new Line(slot,lead+sender+": "+literal(body),lead.length(),lead.length()+sender.length());
    }
    static Line plain(String text){return new Line(-1,normalize(text),0,0);}
    static Line scenario(int slot,String row){
      // The canonical chat formatter inserts ':' and the viewer's body color.
      // Map display strings with the very same bytes have no authenticated slot.
      if(slot<0||slot>=8)return plain(row);
      for(int i=1;i+2<row.length();i++)if(row.charAt(i)==':' && (row.charAt(i+1)==2||row.charAt(i+1)==7) && row.charAt(i+2)==' '){
        String sender=literal(row.substring(0,i));
        return new Line(slot,sender+row.substring(i,i+3)+literal(row.substring(i+3)),0,sender.length());
      }
      return plain(row);
    }
    private static String literal(String s){
      StringBuilder clean=new StringBuilder(s.length());
      for(int i=0;i<s.length();i++){char ch=s.charAt(i);clean.append(Character.isISOControl(ch)?' ':ch);}
      return normalize(clean.toString());
    }
    private static String normalize(String value){return Normalizer.normalize(value,Normalizer.Form.NFC).replace("\r","");}
  }

  private static final class Span {
    final int slot,start,end;
    Span(int slot,int start,int end){this.slot=slot;this.start=start;this.end=end;}
  }
  final String text;
  private final ArrayList<Span> spans=new ArrayList<>();
  GameChat203(String base,String[] rows,String senders,List<Line> recent){
    StringBuilder result=new StringBuilder();
    if(!base.isEmpty() && rows!=null && rows.length>=11 && senders!=null && senders.length()==11){
      for(int i=0;i<11;i++){if(i>0)result.append('\n');append(result,Line.scenario(senders.charAt(i)-'1',rows[i]));}
    }else result.append(Line.normalize(base));
    for(Line line:recent){if(result.length()>0)result.append('\n');append(result,line);}
    text=result.toString();
  }
  private void append(StringBuilder output,Line line){
    if(line.slot>=0&&line.start<line.end)spans.add(new Span(line.slot,output.length()+line.start,output.length()+line.end));
    output.append(line.text);
  }
  int slotAt(int at){
    for(Span span:spans){if(at<span.start)break;if(at<span.end)return span.slot;}
    return -1;
  }
  boolean needsColor(int slot){for(Span span:spans)if(span.slot==slot)return true;return false;}
}
