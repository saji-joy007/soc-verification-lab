CXXFLAGS = -std=c++17 -Wall -Wextra -Werror -Iinclude

test: dma_tb
	./dma_tb 1 && ./dma_tb 2 && ./dma_tb 3

dma_tb: tb/dma_tb.cpp include/dma.hpp
	$(CXX) $(CXXFLAGS) $< -o $@

fifo:
	iverilog -g2012 -o fifo_sim rtl/sync_fifo.v tb/fifo_tb.v && vvp fifo_sim

clean:
	rm -f dma_tb fifo_sim
