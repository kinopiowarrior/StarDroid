package android.net;
public final class Uri {
 private final String value;private Uri(String value){this.value=value;}
 public static Uri parse(String value){return new Uri(value);}
 public String getLastPathSegment(){int at=value.lastIndexOf('/');return at<0?value:value.substring(at+1);}
 public String toString(){return value;}
 public int hashCode(){return value.hashCode();}
 public boolean equals(Object other){return other instanceof Uri&&value.equals(((Uri)other).value);}
}
