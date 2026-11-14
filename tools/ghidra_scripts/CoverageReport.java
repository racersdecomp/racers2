// Measure how much of the executable code block(s) is covered by functions, and classify every
// byte that is NOT inside a function body. Also checks for overlapping function bodies.
//
// Classes for non-function bytes:
//   padding            0x90 / 0xCC filler (undefined bytes)
//   zero_fill          runs of >= 4 zero bytes (undefined)
//   jump_table         defined pointer data, or undefined 4-aligned runs of >= 2 dwords pointing
//                      into executable memory (switch tables embedded in code)
//   data_other         other defined data (e.g. switch index byte tables, strings)
//   instr_no_function  disassembled instructions that belong to no function
//   code_like          undefined bytes that linearly decode as valid x86 up to a ret/jmp
//   other              anything else
//
// Read-only: does not modify the program. Run headless with -readOnly.
// Args: [output dir]  (writes coverage.txt and gaps.csv there if given)
//@category LR2
import java.io.File;
import java.io.PrintWriter;
import java.util.LinkedHashMap;
import java.util.Map;

import ghidra.app.script.GhidraScript;
import ghidra.app.util.PseudoDisassembler;
import ghidra.app.util.PseudoInstruction;
import ghidra.program.model.address.Address;
import ghidra.program.model.address.AddressRange;
import ghidra.program.model.address.AddressSet;
import ghidra.program.model.address.AddressSetView;
import ghidra.program.model.data.Array;
import ghidra.program.model.data.DataType;
import ghidra.program.model.data.Pointer;
import ghidra.program.model.data.TypeDef;
import ghidra.program.model.listing.CodeUnit;
import ghidra.program.model.listing.Data;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.FunctionIterator;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.listing.Listing;
import ghidra.program.model.mem.Memory;
import ghidra.program.model.mem.MemoryBlock;

public class CoverageReport extends GhidraScript {

	private static final String[] CLASSES = { "padding", "zero_fill", "jump_table", "data_other",
		"instr_no_function", "code_like", "other" };

	private Memory mem;
	private Listing listing;
	private AddressSet exec;
	private PseudoDisassembler pdis;
	private final Map<String, Long> totals = new LinkedHashMap<>();
	private PrintWriter gapsCsv;

	@Override
	public void run() throws Exception {
		String[] args = getScriptArgs();
		File outDir = args.length > 0 ? new File(args[0]) : null;
		mem = currentProgram.getMemory();
		listing = currentProgram.getListing();
		pdis = new PseudoDisassembler(currentProgram);
		for (String c : CLASSES) {
			totals.put(c, 0L);
		}

		exec = new AddressSet();
		for (MemoryBlock b : mem.getBlocks()) {
			if (b.isExecute() && b.isInitialized()) {
				exec.addRange(b.getStart(), b.getEnd());
			}
		}

		// Function coverage and overlap check.
		AddressSet covered = new AddressSet();
		long overlapBytes = 0;
		int overlapFuncs = 0;
		int nFuncs = 0;
		StringBuilder overlapList = new StringBuilder();
		FunctionIterator it = currentProgram.getFunctionManager().getFunctions(true);
		while (it.hasNext()) {
			Function f = it.next();
			if (f.isExternal()) {
				continue;
			}
			nFuncs++;
			AddressSetView body = f.getBody();
			AddressSet ov = covered.intersect(body);
			if (!ov.isEmpty()) {
				overlapBytes += ov.getNumAddresses();
				overlapFuncs++;
				if (overlapFuncs <= 50) {
					overlapList.append("  overlap: ").append(f.getEntryPoint()).append(' ')
						.append(ov.getNumAddresses()).append(" bytes\n");
				}
			}
			covered.add(body);
		}
		AddressSet execCovered = covered.intersect(exec);
		long execSize = exec.getNumAddresses();
		long cov = execCovered.getNumAddresses();

		if (outDir != null) {
			outDir.mkdirs();
			gapsCsv = new PrintWriter(new File(outDir, "gaps.csv"), "UTF-8");
			gapsCsv.println("start,length,class");
		}
		AddressSet gaps = exec.subtract(covered);
		for (AddressRange r : gaps.getAddressRanges()) {
			if (monitor.isCancelled()) {
				break;
			}
			classifyRange(r.getMinAddress(), r.getMaxAddress());
		}
		if (gapsCsv != null) {
			flushRow();
			gapsCsv.close();
		}

		StringBuilder sb = new StringBuilder();
		sb.append(String.format("functions: %d%n", nFuncs));
		sb.append(String.format("executable bytes: %d%n", execSize));
		sb.append(String.format("in functions: %d (%.2f%%)%n", cov, 100.0 * cov / execSize));
		sb.append(String.format("not in functions: %d (%.2f%%)%n", execSize - cov,
			100.0 * (execSize - cov) / execSize));
		for (Map.Entry<String, Long> e : totals.entrySet()) {
			sb.append(String.format("  %-18s %9d (%.2f%% of exec)%n", e.getKey(), e.getValue(),
				100.0 * e.getValue() / execSize));
		}
		sb.append(String.format("overlapping function bodies: %d functions, %d bytes%n",
			overlapFuncs, overlapBytes));
		sb.append(overlapList);
		println("\n" + sb);
		if (outDir != null) {
			try (PrintWriter w = new PrintWriter(new File(outDir, "coverage.txt"), "UTF-8")) {
				w.print(sb);
			}
		}
	}

	private void add(String cls, Address start, long len) {
		if (len <= 0) {
			return;
		}
		totals.put(cls, totals.get(cls) + len);
		if (gapsCsv == null) {
			return;
		}
		// merge with the previous row when contiguous and of the same class
		if (rowStart != null && cls.equals(rowCls) && rowStart.add(rowLen).equals(start)) {
			rowLen += len;
			return;
		}
		flushRow();
		rowStart = start;
		rowLen = len;
		rowCls = cls;
	}

	private Address rowStart;
	private long rowLen;
	private String rowCls;

	private void flushRow() {
		if (rowStart != null) {
			gapsCsv.printf("%s,%d,%s%n", rowStart, rowLen, rowCls);
			rowStart = null;
		}
	}

	private void classifyRange(Address start, Address end) throws Exception {
		Address a = start;
		while (a != null && a.compareTo(end) <= 0) {
			CodeUnit cu = listing.getCodeUnitContaining(a);
			if (cu instanceof Instruction) {
				Address last = min(cu.getMaxAddress(), end);
				add("instr_no_function", a, last.subtract(a) + 1);
				a = next(last);
				continue;
			}
			if (cu instanceof Data && ((Data) cu).isDefined()) {
				Address last = min(cu.getMaxAddress(), end);
				add(isPointerData((Data) cu) ? "jump_table" : "data_other", a,
					last.subtract(a) + 1);
				a = next(last);
				continue;
			}
			// collect a stretch of undefined bytes
			Address u = a;
			Address uEnd = a;
			while (true) {
				Address n = next(uEnd);
				if (n == null || n.compareTo(end) > 0) {
					break;
				}
				CodeUnit c = listing.getCodeUnitContaining(n);
				if (c instanceof Instruction || (c instanceof Data && ((Data) c).isDefined())) {
					break;
				}
				uEnd = n;
			}
			classifyUndefined(u, uEnd);
			a = next(uEnd);
		}
	}

	private void classifyUndefined(Address start, Address end) throws Exception {
		Address a = start;
		while (a != null && a.compareTo(end) <= 0) {
			int b = mem.getByte(a) & 0xff;
			if (b == 0x90 || b == 0xcc) {
				Address r = a;
				while (next(r) != null && next(r).compareTo(end) <= 0 &&
					((mem.getByte(next(r)) & 0xff) == b)) {
					r = next(r);
				}
				add("padding", a, r.subtract(a) + 1);
				a = next(r);
				continue;
			}
			if (b == 0) {
				Address r = a;
				while (next(r) != null && next(r).compareTo(end) <= 0 && mem.getByte(next(r)) == 0) {
					r = next(r);
				}
				if (r.subtract(a) + 1 >= 4) {
					add("zero_fill", a, r.subtract(a) + 1);
					a = next(r);
					continue;
				}
			}
			int ptrs = pointerRun(a, end);
			if (ptrs >= 2) {
				add("jump_table", a, 4L * ptrs);
				a = a.add(4L * ptrs);
				continue;
			}
			long codeLen = linearCodeLength(a, end);
			if (codeLen > 0) {
				add("code_like", a, codeLen);
				a = a.add(codeLen);
				continue;
			}
			add("other", a, 1);
			a = next(a);
		}
	}

	/** Number of consecutive 4-aligned dwords at a (within end) that point into executable memory. */
	private int pointerRun(Address a, Address end) throws Exception {
		if (a.getOffset() % 4 != 0) {
			return 0;
		}
		int n = 0;
		Address p = a;
		while (p.add(3).compareTo(end) <= 0) {
			long v = mem.getInt(p) & 0xffffffffL;
			Address t = p.getNewAddress(v);
			if (!exec.contains(t)) {
				break;
			}
			n++;
			p = p.add(4);
		}
		return n;
	}

	/**
	 * Linear decode from a; returns the number of bytes up to and including the last
	 * ret/unconditional jmp reached before an invalid instruction or the end of the stretch,
	 * or 0 if no terminator is reached.
	 */
	private long linearCodeLength(Address a, Address end) {
		Address p = a;
		long best = 0;
		try {
			while (p.compareTo(end) <= 0) {
				PseudoInstruction in = pdis.disassemble(p);
				if (in == null || in.getMaxAddress().compareTo(end) > 0) {
					break;
				}
				if (!in.hasFallthrough()) {
					best = in.getMaxAddress().subtract(a) + 1;
					int nb = mem.getByte(in.getMaxAddress().next()) & 0xff;
					if (nb == 0x90 || nb == 0xcc) {
						break; // padding follows: the code run ends here
					}
				}
				p = in.getMaxAddress().next();
			}
		}
		catch (Exception e) {
			// invalid instruction: stop
		}
		return best;
	}

	private boolean isPointerData(Data d) {
		DataType dt = d.getDataType();
		while (dt instanceof TypeDef) {
			dt = ((TypeDef) dt).getBaseDataType();
		}
		if (dt instanceof Array) {
			dt = ((Array) dt).getDataType();
		}
		return dt instanceof Pointer || d.isPointer();
	}

	private static Address min(Address x, Address y) {
		return x.compareTo(y) <= 0 ? x : y;
	}

	private static Address next(Address a) {
		return a.next();
	}
}
