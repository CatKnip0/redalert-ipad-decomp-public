// Runs before the auto-analysis of the import (build.ps1). The switch analyser decompiles each function that has a
// jump table and gives up after 60 seconds; LoadLevelStage, which jumps into the 44 KB LoadMeshes, needs longer on
// a slower PC, and everything behind its switch then stays unanalysed.
//@category RedAlertDecomp
import java.util.Map;

import ghidra.app.script.GhidraScript;

public class ImportOptions extends GhidraScript {
    @Override
    protected void run() throws Exception {
        int set = 0;
        for (Map.Entry<String, String> e : getCurrentAnalysisOptionsAndValues(currentProgram).entrySet()) {
            String k = e.getKey();
            if (k.startsWith("Decompiler Switch Analysis") && k.contains("Timeout")) {
                setAnalysisOption(currentProgram, k, "600");
                println("ImportOptions: " + k + ": " + e.getValue() + " -> 600");
                set++;
            }
        }
        if (set == 0) throw new Exception("the switch analyser's time limit was not found in this Ghidra version");
    }
}