// Export function table (CSV) and raw Ghidra decompilation for every function.
// Args: <output dir>
//@category LR2
import java.io.File;
import java.io.PrintWriter;

import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.FunctionIterator;

public class ExportAll extends GhidraScript {
	@Override
	public void run() throws Exception {
		String[] args = getScriptArgs();
		File outDir = new File(args.length > 0 ? args[0] : "ghidra_out");
		outDir.mkdirs();
		DecompInterface dec = new DecompInterface();
		dec.openProgram(currentProgram);
		try (PrintWriter csv = new PrintWriter(new File(outDir, "functions.csv"), "UTF-8");
				PrintWriter c = new PrintWriter(new File(outDir, "decomp.c"), "UTF-8")) {
			csv.println("address,size,name,callconv,callers,callees,thunk");
			FunctionIterator it = currentProgram.getFunctionManager().getFunctions(true);
			int n = 0;
			while (it.hasNext() && !monitor.isCancelled()) {
				Function f = it.next();
				if (f.isExternal()) {
					continue;
				}
				long size = f.getBody().getNumAddresses();
				csv.printf("%s,%d,%s,%s,%d,%d,%b%n", f.getEntryPoint(), size, f.getName(true),
					f.getCallingConventionName(), f.getCallingFunctions(monitor).size(),
					f.getCalledFunctions(monitor).size(), f.isThunk());
				DecompileResults r = dec.decompileFunction(f, 60, monitor);
				c.printf("%n// ===== FUNCTION %s %s size=%d =====%n", f.getEntryPoint(), f.getName(true), size);
				if (r != null && r.decompileCompleted()) {
					c.print(r.getDecompiledFunction().getC());
				}
				else {
					c.println("// DECOMPILE FAILED: " + (r == null ? "null" : r.getErrorMessage()));
				}
				if (++n % 500 == 0) {
					println("exported " + n);
				}
			}
			println("exported " + n + " functions to " + outDir);
		}
		dec.dispose();
	}
}
