// Decompiles every function (except thunks and externals) into one stream that tools/split.py lays out
// as src/. Thunks are only listed (@@THUNK <addr>\t<name>\t<bytes>) for the progress count. Each function
// is written as:
//   @@FUNC <addr>\t<full name>\t<body bytes>\t<signature source>\t<calling convention>\t<callers>
//   <C text>
//   @@END
// Args: <output file> [timeout seconds per function, default 60] [workers, default 4]
// The functions are decompiled by several decompiler processes at once and written in address order, so
// the output does not depend on the number of workers.
//@category RedAlertDecomp
import java.io.PrintWriter;
import java.util.*;
import java.util.concurrent.*;

import ghidra.app.decompiler.*;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.*;

public class ExportC extends GhidraScript {
    private int timeout;
    private final ThreadLocal<DecompInterface> local = new ThreadLocal<>();
    private final List<DecompInterface> all = Collections.synchronizedList(new ArrayList<>());

    private DecompInterface decompiler() {
        DecompInterface di = local.get();
        if (di == null) {
            di = new DecompInterface();
            DecompileOptions opt = new DecompileOptions();
            opt.grabFromProgram(currentProgram);
            opt.setMaxPayloadMBytes(256);
            di.setOptions(opt);
            di.toggleCCode(true);
            di.toggleSyntaxTree(false);
            di.openProgram(currentProgram);
            local.set(di);
            all.add(di);
        }
        return di;
    }

    /** One record; the first character is '!' when the decompilation failed. */
    private String export(Function f) throws Exception {
        monitor.checkCancelled();
        List<String> callers = new ArrayList<>();
        for (Function c : f.getCallingFunctions(monitor)) callers.add(c.getName(true));
        Collections.sort(callers);
        if (callers.size() > 12) {
            int more = callers.size() - 12;
            callers = new ArrayList<>(callers.subList(0, 12));
            callers.add("+" + more + " more");
        }
        DecompileResults r = decompiler().decompileFunction(f, timeout, monitor);
        String nl = System.lineSeparator();
        StringBuilder b = new StringBuilder(r.decompileCompleted() ? " " : "!");
        b.append("@@FUNC " + f.getEntryPoint() + "\t" + f.getName(true) + "\t" + f.getBody().getNumAddresses()
            + "\t" + f.getSignatureSource() + "\t" + f.getCallingConventionName() + "\t" + String.join(";", callers) + nl);
        if (r.decompileCompleted()) b.append(r.getDecompiledFunction().getC());
        else b.append("/* decompilation failed: " + r.getErrorMessage() + " */" + nl);
        return b.append("@@END" + nl).toString();
    }

    @Override
    protected void run() throws Exception {
        String[] args = getScriptArgs();
        timeout = args.length > 1 ? Integer.parseInt(args[1]) : 60;
        int workers = args.length > 2 ? Math.max(1, Integer.parseInt(args[2])) : 4;
        ExecutorService pool = Executors.newFixedThreadPool(workers);
        int n = 0, failed = 0;
        try (PrintWriter out = new PrintWriter(args[0], "UTF-8")) {
            List<Object> items = new ArrayList<>();   // String (a thunk line) or Future<String>, in address order
            for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
                if (f.isExternal()) continue;
                if (f.isThunk()) items.add("@@THUNK " + f.getEntryPoint() + "\t" + f.getName(true) + "\t" + f.getBody().getNumAddresses());
                else items.add(pool.submit(() -> export(f)));
            }
            for (Object o : items) {
                if (o instanceof String) { out.println(o); continue; }
                String rec = (String) ((Future<?>) o).get();
                if (rec.charAt(0) == '!') failed++;
                out.print(rec.substring(1));
                if (++n % 500 == 0) println("ExportC: " + n + " functions");
            }
        } finally {
            pool.shutdownNow();
            pool.awaitTermination(30, TimeUnit.SECONDS);
            for (DecompInterface di : all) di.dispose();
        }
        println("ExportC: " + n + " functions written, " + failed + " failed (" + workers + " workers)");
    }
}
