// Synchronous FIFO, depth must be a power of two (2**AW).
module sync_fifo #(parameter DW = 8, parameter AW = 4) (
    input  wire          clk, rst, wr_en, rd_en,
    input  wire [DW-1:0] din,
    output reg  [DW-1:0] dout,
    output wire          full, empty
);
    reg [DW-1:0] mem [0:(1<<AW)-1];
    reg [AW:0] wptr, rptr;   // extra bit tells full from empty

    assign empty = (wptr == rptr);
    assign full  = (wptr[AW] != rptr[AW]) && (wptr[AW-1:0] == rptr[AW-1:0]);

    always @(posedge clk) begin
        if (rst) begin
            wptr <= 0; rptr <= 0; dout <= 0;
        end else begin
            if (wr_en && !full)  begin mem[wptr[AW-1:0]] <= din; wptr <= wptr + 1'b1; end
            if (rd_en && !empty) begin dout <= mem[rptr[AW-1:0]]; rptr <= rptr + 1'b1; end
        end
    end
endmodule
