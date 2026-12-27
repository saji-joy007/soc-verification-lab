`timescale 1ns/1ns
module fifo_tb;
    reg clk = 0, rst = 1, wr_en = 0, rd_en = 0;
    reg [7:0] din = 0;
    wire [7:0] dout;
    wire full, empty;
    reg [7:0] model [0:4095];
    integer head = 0, tail = 0, errors = 0, i;
    reg do_rd, do_wr;

    sync_fifo dut (.clk(clk), .rst(rst), .wr_en(wr_en), .rd_en(rd_en),
                   .din(din), .dout(dout), .full(full), .empty(empty));
    always #5 clk = ~clk;

    initial begin
        repeat (2) @(negedge clk);
        rst = 0;
        for (i = 0; i < 2000; i = i + 1) begin
            // write-heavy, then read-heavy, so both full and empty are reached
            wr_en = ($urandom % 10) < ((i / 100) % 2 ? 3 : 8);
            rd_en = ($urandom % 10) < ((i / 100) % 2 ? 8 : 3);
            din = $urandom;
            do_wr = wr_en && !full;
            do_rd = rd_en && !empty;
            @(negedge clk);
            if (do_rd) begin
                if (dout !== model[head]) errors = errors + 1;
                head = head + 1;
            end
            if (do_wr) begin model[tail] = din; tail = tail + 1; end
            if (empty !== (tail == head) || full !== (tail - head == 16)) errors = errors + 1;
        end
        $display("errors=%0d -> %s", errors, errors ? "FAIL" : "PASS");
        $finish;
    end
endmodule
