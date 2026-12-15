package org.openbw.androidtest;

import android.app.*;
import android.content.*;
import android.text.InputType;
import android.widget.*;
import java.net.*;
import java.util.*;

final class InternetSettings204 {
    final String seeds,relay,credential;
    private InternetSettings204(String seeds,String relay,String credential){
        this.seeds=seeds.trim();this.relay=relay.trim();this.credential=credential.trim();
    }
    static InternetSettings204 read(Context context){
        SharedPreferences p=context.getSharedPreferences("internet-room204",Context.MODE_PRIVATE);
        return new InternetSettings204(p.getString("seeds",""),p.getString("relay",""),p.getString("credential",""));
    }
    private static final class Endpoint {
        String name;int port;
        Endpoint(String text,int defaultPort){
            if(text==null||text.isEmpty()||text.length()>270)throw new IllegalArgumentException("Enter a host name or IP address.");
            String s=text.trim(),portText=null;name=s;
            if(s.startsWith("[")){
                int end=s.indexOf(']');if(end<2||(end+1<s.length()&&s.charAt(end+1)!=':'))throw new IllegalArgumentException("Use [IPv6]:port.");
                name=s.substring(1,end);if(end+1<s.length())portText=s.substring(end+2);
            }else if(s.indexOf(':')>=0&&s.indexOf(':')==s.lastIndexOf(':')){
                int at=s.indexOf(':');name=s.substring(0,at);portText=s.substring(at+1);
            }
            if(name.length()>253||!name.matches("[a-zA-Z0-9.:%_-]+"))throw new IllegalArgumentException("Invalid host name or IP address.");
            try{port=portText==null?defaultPort:Integer.parseInt(portText);}catch(NumberFormatException e){throw new IllegalArgumentException("Invalid UDP port.");}
            if(port<1||port>65535)throw new IllegalArgumentException("Enter a UDP port from 1 to 65535.");
        }
        InetSocketAddress resolve()throws UnknownHostException{
            for(InetAddress a:InetAddress.getAllByName(name)){InetSocketAddress ep=new InetSocketAddress(a,port);if(Directory204.valid(ep))return ep;}
            throw new UnknownHostException("No usable address for "+name);
        }
    }
    private List<Endpoint> endpoints(){
        List<Endpoint> out=new ArrayList<>();if(seeds.isEmpty())return out;
        for(String part:seeds.split("[,;\\s]+"))if(!part.isEmpty()){
            if(out.size()>=8)throw new IllegalArgumentException("Use up to eight seed addresses.");
            out.add(new Endpoint(part,Directory204.PORT));
        }
        return out;
    }
    List<InetSocketAddress> seeds()throws UnknownHostException{
        List<InetSocketAddress> out=new ArrayList<>();UnknownHostException last=null;
        for(Endpoint ep:endpoints())try{out.add(ep.resolve());}catch(UnknownHostException e){last=e;}
        if(last!=null&&out.isEmpty())throw last;
        return out;
    }
    InetSocketAddress relay()throws UnknownHostException{return relay.isEmpty()?null:new Endpoint(relay,34789).resolve();}
    private void validate(){
        endpoints();if(relay.isEmpty()&&credential.isEmpty())return;
        if(relay.isEmpty()||!credential.matches("(?i)[a-f0-9]{64}\\.[a-f0-9]{64}"))
            throw new IllegalArgumentException("Enter both the relay address and its access token.");
        new Endpoint(relay,34789);
    }
    private static EditText field(Activity a,LinearLayout parent,String title,String value,boolean secret){
        TextView label=new TextView(a);label.setText(title);parent.addView(label);
        EditText input=new EditText(a);input.setSingleLine(true);input.setSaveEnabled(false);
        input.setInputType(InputType.TYPE_CLASS_TEXT|(secret?InputType.TYPE_TEXT_VARIATION_PASSWORD:InputType.TYPE_TEXT_VARIATION_URI));
        input.setText(value);parent.addView(input);return input;
    }
    static void show(Activity a){
        a.runOnUiThread(()->{
            if(a.isFinishing()||a.isDestroyed())return;
            InternetSettings204 settings=read(a);
            LinearLayout fields=new LinearLayout(a);fields.setOrientation(LinearLayout.VERTICAL);
            int pad=(int)(16*a.getResources().getDisplayMetrics().density);fields.setPadding(pad,pad,pad,0);
            EditText seeds=field(a,fields,"Friend or seed addresses (host:port, separated by commas)",settings.seeds,false);
            EditText relay=field(a,fields,"Relay address (optional)",settings.relay,false);
            EditText credential=field(a,fields,"Relay access token",settings.credential,true);
            ScrollView scroll=new ScrollView(a);scroll.addView(fields);
            AlertDialog dialog=new AlertDialog.Builder(a).setTitle("Internet rooms").setView(scroll)
                .setPositiveButton(PortText.text("Save"),null).setNegativeButton(PortText.text("Cancel"),null).create();
            dialog.setOnShowListener(d->dialog.getButton(AlertDialog.BUTTON_POSITIVE).setOnClickListener(v->{
                InternetSettings204 opts=new InternetSettings204(seeds.getText().toString(),relay.getText().toString(),credential.getText().toString());
                try{opts.validate();}catch(IllegalArgumentException e){Toast.makeText(a,e.getMessage(),Toast.LENGTH_LONG).show();return;}
                a.getSharedPreferences("internet-room204",Context.MODE_PRIVATE).edit().putString("seeds",opts.seeds)
                    .putString("relay",opts.relay).putString("credential",opts.credential).apply();dialog.dismiss();
            }));dialog.show();
        });
    }
}
