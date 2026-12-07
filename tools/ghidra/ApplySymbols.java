// Apply STM32 peripheral register names (tools/svd/regs.csv) and IRQ names
// (tools/svd/irqs.csv) to the program. Run after SetupVolca.java.
//@category volca
import java.io.BufferedReader;
import java.io.File;
import java.io.FileReader;

import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.data.*;
import ghidra.program.model.listing.Function;
import ghidra.program.model.symbol.SourceType;

public class ApplySymbols extends GhidraScript {
    @Override
    protected void run() throws Exception {
        File dir = new File(getSourceFile().getParentFile().getParentFile().getAbsolutePath(), "svd");
        int nr = 0, ni = 0;
        try (BufferedReader r = new BufferedReader(new FileReader(new File(dir, "regs.csv")))) {
            String line;
            while ((line = r.readLine()) != null) {
                String[] f = line.trim().split(",");
                if (f.length < 3) continue;
                Address a = toAddr(Long.decode(f[1]));
                if (currentProgram.getMemory().getBlock(a) == null) continue;
                int bits = Integer.parseInt(f[2]);
                DataType dt = bits == 8 ? ByteDataType.dataType
                        : bits == 16 ? WordDataType.dataType : DWordDataType.dataType;
                try {
                    clearListing(a, a.add(dt.getLength() - 1));
                    createData(a, dt);
                } catch (Exception e) { /* overlapping register, keep label only */ }
                createLabel(a, f[0], true, SourceType.IMPORTED);
                nr++;
            }
        }
        try (BufferedReader r = new BufferedReader(new FileReader(new File(dir, "irqs.csv")))) {
            String line;
            while ((line = r.readLine()) != null) {
                String[] f = line.trim().split(",");
                if (f.length < 2) continue;
                int irq = Integer.parseInt(f[0]);
                Address slot = toAddr(0x08000000L + 4L * (16 + irq));
                createLabel(slot, "vec_" + f[1], true, SourceType.IMPORTED);
                long v = getInt(slot) & 0xffffffffL;
                if ((v & 1) == 1 && v >= 0x08000000L && v < 0x08020000L) {
                    Function fn = getFunctionAt(toAddr(v & ~1L));
                    if (fn != null && fn.getName().startsWith("IRQ")) {
                        fn.setName(f[1] + "_IRQHandler", SourceType.IMPORTED);
                        ni++;
                    } else if (fn != null) {
                        println("IRQ " + f[1] + " shares handler " + fn.getName());
                    }
                }
            }
        }
        println("Applied " + nr + " register labels, " + ni + " IRQ handler names");
    }
}
