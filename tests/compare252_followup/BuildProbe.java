import java.util.*;
import javax.tools.*;
class BuildProbe {
    public static void main(String[] args) throws Exception {
        JavaCompiler compiler = ToolProvider.getSystemJavaCompiler();
        StandardJavaFileManager files = compiler.getStandardFileManager(null, null, null);
        var inputs = files.getJavaFileObjectsFromStrings(Arrays.asList(args).subList(2,args.length));
        var options = List.of("-proc:none","-encoding","UTF-8","-cp",args[0],"-d",args[1]);
        boolean ok = compiler.getTask(null,files,null,options,null,inputs).call();
        System.exit(ok ? 0 : 1);
    }
}
