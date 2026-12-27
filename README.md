# SoC Verification Lab

A small learning project. Both designs are simulations, not silicon or FPGA work.

- **DMA controller model (C++17):** registers, busy/done/error status, interrupt line.
  Testbench with seeded random stimulus, a driver, a reference-model check and corner cases.
- **Synchronous FIFO (Verilog):** RTL with a self-checking randomized testbench.

## Run
    make test    # C++ DMA testbench (g++)
    make fifo    # Verilog FIFO testbench (Icarus Verilog)
