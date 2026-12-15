package org.openbw.androidtest;
import java.io.*;
import java.net.*;
import java.nio.file.*;
import java.util.*;
import java.util.concurrent.TimeUnit;

/** Exercise precisely the operator CLI, including private key persistence and printed client configuration. */
final class InternetOperator204Test {
    private static Process operator(String... args)throws IOException{
        List<String> command=new ArrayList<>(Arrays.asList(System.getProperty("java.home")+"/bin/java","-Xmx96m","-cp",
            System.getProperty("java.class.path"),GameRelayServer204.class.getName()));
        command.addAll(Arrays.asList(args));return new ProcessBuilder(command).redirectErrorStream(true).start();
    }
    public static void main(String[] args)throws Exception{
        Path folder=Files.createTempDirectory("game-relay204-"),config=folder.resolve("server.properties");
        try{
            Process init=operator("init",config.toString());String token=null;
            try(BufferedReader lines=new BufferedReader(new InputStreamReader(init.getInputStream()))){
                String text;while((text=lines.readLine())!=null)if(text.matches("[0-9a-f]{64}\\.[0-9a-f]{64}"))token=text;
            }
            InternetRoutes204Test.check(init.waitFor()==0&&token!=null,"operator initialized config");
            InternetRoutes204Test.check(java.nio.file.attribute.PosixFilePermissions.toString(Files.getPosixFilePermissions(config)).equals("rw-------"),"private file permissions");
            int port;try(DatagramSocket reserve=InternetRoutes204Test.socket()){port=reserve.getLocalPort();}
            InetSocketAddress endpoint=new InetSocketAddress(InternetRoutes204Test.loop(),port);
            Process server=operator("serve",config.toString(),"127.0.0.1",String.valueOf(port));
            try(BufferedReader lines=new BufferedReader(new InputStreamReader(server.getInputStream()));
                InternetRoutes204Test.Client host=new InternetRoutes204Test.Client(true,"Host",endpoint,token);
                InternetRoutes204Test.Client guest=new InternetRoutes204Test.Client(false,"Guest",endpoint,token);
                DatagramSocket silent=InternetRoutes204Test.socket()){
                String startup;do{startup=lines.readLine();}while(startup!=null&&!startup.contains("listening on"));
                InternetRoutes204Test.check(startup!=null,"operator CLI exits at startup");
                InetSocketAddress bad=InternetRoutes204Test.address(silent);
                host.target(host,guest,bad,Collections.emptyMap());guest.target(host,host,bad,Collections.emptyMap());
                guest.join(bad,host);
                InternetRoutes204Test.until(()->host.peers.containsKey("Guest")&&!guest.peers.isEmpty(),"cross-process cold relay join",16);
                InternetRoutes204Test.exchange(guest,0,host,"daemon guest-to-host");
                InternetRoutes204Test.exchange(host,host.peers.get("Guest"),guest,"daemon host-to-guest");
            }finally{server.destroy();if(!server.waitFor(4,TimeUnit.SECONDS))server.destroyForcibly();}
        }finally{Files.deleteIfExists(config);Files.deleteIfExists(folder);}
        System.out.println("PASS standalone operator init/serve, private config and end-to-end encrypted two-way game payloads via separate relay process");
    }
}
