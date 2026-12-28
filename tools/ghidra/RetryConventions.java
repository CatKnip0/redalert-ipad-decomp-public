// Repeats the calling-convention analysis for the functions where the import failed (build.ps1, before ApplyTypes).
// The import runs that analysis on many threads, and now and then one of them trips over a name that another is
// just changing. Ghidra then skips the function and leaves a warning bookmark, and `this` is missing there and in
// every caller. One function after the other, it cannot happen.
//@category RedAlertDecomp
import java.util.*;

import ghidra.app.cmd.function.DecompilerParallelConventionAnalysisCmd;
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.*;

public class RetryConventions extends GhidraScript {

    private static final String CATEGORY = "Could not recover calling convention";

    @Override
    protected void run() throws Exception {
        BookmarkManager marks = currentProgram.getBookmarkManager();
        List<Bookmark> failed = new ArrayList<>();
        for (Iterator<Bookmark> it = marks.getBookmarksIterator(BookmarkType.WARNING); it.hasNext();) {
            Bookmark b = it.next();
            if (CATEGORY.equals(b.getCategory())) failed.add(b);
        }
        failed.sort(Comparator.comparing(Bookmark::getAddress));
        int fixed = 0;
        if (!failed.isEmpty()) {
            DecompInterface ifc = DecompilerParallelConventionAnalysisCmd.createDecompilerInterface(currentProgram);
            try {
                for (Bookmark b : failed) {
                    Function f = currentProgram.getFunctionManager().getFunctionAt(b.getAddress());
                    if (f == null) continue;
                    var cmd = new DecompilerParallelConventionAnalysisCmd(f, ifc, 600);
                    boolean ok = cmd.applyTo(currentProgram, monitor);
                    println("RetryConventions: " + f.getEntryPoint() + " " + f.getName(true) + " -> "
                            + (ok ? f.getCallingConventionName() : "failed again: " + cmd.getStatusMsg()));
                    if (ok) { marks.removeBookmark(b); fixed++; }
                }
            }
            finally { ifc.dispose(); }
        }
        println("RetryConventions: " + fixed + " of " + failed.size() + " skipped functions repaired");
    }
}