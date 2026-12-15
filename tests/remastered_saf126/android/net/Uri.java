package android.net;
public final class Uri {
  public final String id;
  private final String authority;
  public String getAuthority(){return authority;}
  public final boolean children;
  public Uri(String id, boolean children) { this(id,children,"fixture"); }
  public Uri(String id, boolean children,String authority){this.id=id;this.children=children;this.authority=authority;}
}
