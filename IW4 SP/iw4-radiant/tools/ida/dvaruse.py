# IW4R_STRS=hex,hex (string eas of dvar names): find the global each dvar handle is stored into
# (first "mov [rip+x], rax" after the string is referenced), then decompile every function that
# reads that global (IW4R_DEPTH callers up, default 0).
import idautils, idc, ida_funcs, ida_auto, ida_hexrays, ida_ua, os
ida_auto.auto_wait()
out = os.environ["IW4R_OUT"]
strs = [int(x, 16) for x in os.environ["IW4R_STRS"].split(",")]
depth = int(os.environ.get("IW4R_DEPTH", "0"))
ida_hexrays.init_hexrays_plugin()
done = set()
def dec(ea, f, why):
    if ea in done: return
    done.add(ea)
    try:
        f.write("\n===== FUNC %x (%s)\n%s\n" % (ea, why, str(ida_hexrays.decompile(ea))))
    except Exception as e:
        f.write("\n===== FUNC %x decompile failed %s\n" % (ea, e))
with open(out, "w", encoding="utf-8") as f:
    for s in strs:
        for x in idautils.XrefsTo(s):
            ea = x.frm
            glob = None
            for _ in range(40):
                ea = idc.next_head(ea)
                if idc.print_insn_mnem(ea) == "mov" and idc.get_operand_type(ea, 0) == idc.o_mem and idc.print_operand(ea, 1) == "rax":
                    glob = idc.get_operand_value(ea, 0)
                    break
            f.write("STR %x ref %x -> dvar global %s\n" % (s, x.frm, "%x" % glob if glob else "?"))
            if not glob: continue
            users = set()
            for r in idautils.XrefsTo(glob):
                fn = ida_funcs.get_func(r.frm)
                if fn and fn.start_ea != ida_funcs.get_func(x.frm).start_ea: users.add(fn.start_ea)
            f.write("  users: %s\n" % ",".join("%x" % u for u in sorted(users)))
            frontier = set(users)
            for u in sorted(users): dec(u, f, "reads dvar %x" % glob)
            for d in range(depth):
                nxt = set()
                for u in frontier:
                    for r in idautils.XrefsTo(u):
                        fn = ida_funcs.get_func(r.frm)
                        if fn: nxt.add(fn.start_ea)
                f.write("  callers depth %d: %s\n" % (d + 1, ",".join("%x" % u for u in sorted(nxt))))
                for u in sorted(nxt): dec(u, f, "caller depth %d" % (d + 1))
                frontier = nxt
idc.qexit(0)
