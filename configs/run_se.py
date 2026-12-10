"""One benchmark, one L2 replacement policy, syscall-emulation mode.

gem5.opt --outdir=DIR configs/run_se.py --binary PATH --policy NAME
"""
import argparse

import m5
from m5.objects import *

# the vector from the paper, and the two textbook vectors from its section 2.4
IPV = {
    "ipv-paper": [0, 0, 1, 0, 3, 0, 1, 2, 1, 0, 5, 1, 0, 0, 1, 11, 13],
    "ipv-zeros": [0] * 17,           # identical to LRU by definition
    "ipv-lip": [0] * 16 + [15],      # LRU-insertion policy
}

ap = argparse.ArgumentParser()
ap.add_argument("--binary", required=True)
ap.add_argument("--policy", required=True, choices=["lru", "random", "treeplru"] + list(IPV))
ap.add_argument("--l2-size", default="256KiB")
args = ap.parse_args()


def l2_policy():
    if args.policy == "lru":
        return LRURP()
    if args.policy == "random":
        return RandomRP()
    if args.policy == "treeplru":
        return TreePLRURP()
    return LRUIPVRP(ipv=IPV[args.policy])


class L1(Cache):
    size = "32KiB"
    assoc = 8
    tag_latency = 2
    data_latency = 2
    response_latency = 2
    mshrs = 4
    tgts_per_mshr = 20


system = System()
system.clk_domain = SrcClockDomain(clock="2GHz", voltage_domain=VoltageDomain())
system.mem_mode = "timing"
system.mem_ranges = [AddrRange("512MiB")]

system.cpu = X86TimingSimpleCPU()
system.cpu.icache = L1()
system.cpu.dcache = L1()
system.cpu.icache_port = system.cpu.icache.cpu_side
system.cpu.dcache_port = system.cpu.dcache.cpu_side

system.l2bus = L2XBar()
system.cpu.icache.mem_side = system.l2bus.cpu_side_ports
system.cpu.dcache.mem_side = system.l2bus.cpu_side_ports

system.l2 = Cache(
    size=args.l2_size,
    assoc=16,
    tag_latency=10,
    data_latency=10,
    response_latency=10,
    mshrs=20,
    tgts_per_mshr=12,
    replacement_policy=l2_policy(),
)
system.l2.cpu_side = system.l2bus.mem_side_ports

system.membus = SystemXBar()
system.l2.mem_side = system.membus.cpu_side_ports

system.cpu.createInterruptController()
system.cpu.interrupts[0].pio = system.membus.mem_side_ports
system.cpu.interrupts[0].int_requestor = system.membus.cpu_side_ports
system.cpu.interrupts[0].int_responder = system.membus.mem_side_ports
system.system_port = system.membus.cpu_side_ports

system.mem_ctrl = MemCtrl()
system.mem_ctrl.dram = DDR3_1600_8x8()
system.mem_ctrl.dram.range = system.mem_ranges[0]
system.mem_ctrl.port = system.membus.mem_side_ports

system.workload = SEWorkload.init_compatible(args.binary)
system.cpu.workload = Process(cmd=[args.binary])
system.cpu.createThreads()

root = Root(full_system=False, system=system)
m5.instantiate()
event = m5.simulate()
print("exit:", event.getCause())
if "exiting with last active thread context" not in event.getCause():
    raise SystemExit("simulation did not finish normally")
