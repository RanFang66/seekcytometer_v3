# ============================================================
# fpga/scripts/bringup/create_ps_test_project.tcl
# Core-board bring-up PS-only project (UART / SD / GEM3 / USB).
#
# Target board: XCZU2CG-2SFVC784I core board
#   - PS reference clock 33.333 MHz
#   - DDR4 MT40A512M16LY-062E: 16-bit, single 8Gb device, row 16
#   - UART0 on MIO42/43 (to be verified on hardware; see hardware doc)
#   - SD1 4-bit on MIO46..51 (no CD/WP), SD0 eMMC on MIO13..23
#   - GEM3 RGMII on MIO64..75, MDIO on MIO76/77, PHY reset MIO41
#   - USB0 ULPI on MIO52..63 (reset MIO39), USB3 on GTR Lane0
#   - PS_LED on MIO40
#
# Usage (from repo root, with Vivado 2023.1 in PATH or full path):
#   vivado -mode batch -source fpga/scripts/bringup/create_ps_test_project.tcl
# Output:
#   build/vivado_bringup/project/seekcytometer_v3_bringup.xpr
#   build/vivado_bringup/seekcytometer_v3_bringup.xsa
#   build/vivado_bringup/ps_config_summary.txt
# ============================================================

set script_dir [file normalize [file dirname [info script]]]
set repo_root  [file normalize [file join $script_dir .. .. ..]]
set out_dir    [file join $repo_root build vivado_bringup]
set prj_dir    [file join $out_dir project]
set prj_name   "seekcytometer_v3_bringup"
set bd_name    "ps_bd"
set xsa_path   [file join $out_dir "${prj_name}.xsa"]
set summary_path [file join $out_dir "ps_config_summary.txt"]

# Confirmed from Vivado 2023.1 part list. The ordering-code style
# "xczu2cg-2sfvc784i" is NOT a valid Vivado part name.
set part "xczu2cg-sfvc784-2-i"

file mkdir $out_dir
file mkdir $prj_dir
set_param general.maxThreads 4

create_project -force $prj_name $prj_dir -part $part

# ------------------------------------------------------------------
# Block design with a single Zynq UltraScale+ MPSoC PS instance.
# All tested peripherals are on PS MIO, so no PL logic is required.
# ------------------------------------------------------------------
create_bd_design $bd_name
create_bd_cell -type ip -vlnv xilinx.com:ip:zynq_ultra_ps_e:3.5 zynq_ultra_ps_e_0
set ps_cell [get_bd_cells zynq_ultra_ps_e_0]
set ps_ip   $ps_cell

proc ps_set {ps_ip name value} {
    if {[catch {set_property CONFIG.$name $value $ps_ip} err]} {
        puts "ERROR: failed to set CONFIG.$name = {$value}: $err"
        error "PS configuration failed at $name"
    }
}

proc ps_expect {ps_ip name expected} {
    set actual [get_property CONFIG.$name $ps_ip]
    if {$actual ne $expected} {
        puts "ERROR: CONFIG.$name expected {$expected}, got {$actual}"
        error "PS configuration verification failed at $name"
    }
    puts "INFO: CONFIG.$name = {$actual}"
}

# ---- 1. Reference clock, DDR, PLLs and clock rates ----
ps_set $ps_ip PSU__PSS_REF_CLK__FREQMHZ          {33.333}

ps_set $ps_ip PSU__DDRC__MEMORY_TYPE             {DDR 4}
ps_set $ps_ip PSU__DDRC__SPEED_BIN               {DDR4_2400R}
ps_set $ps_ip PSU__DDRC__BUS_WIDTH               {16 Bit}
ps_set $ps_ip PSU__DDRC__DRAM_WIDTH              {16 Bits}
ps_set $ps_ip PSU__DDRC__DEVICE_CAPACITY         {8192 MBits}
ps_set $ps_ip PSU__DDRC__ROW_ADDR_COUNT          {16}
ps_set $ps_ip PSU__DDRC__BG_ADDR_COUNT           {1}
ps_set $ps_ip PSU__CRF_APB__DDR_CTRL__FREQMHZ    {1200}

ps_set $ps_ip PSU__CRF_APB__ACPU_CTRL__FREQMHZ   {1200}
# IOPLL FBDIV is auto-derived to 90 from the requested GEM3/SDIO1/USB0
# reference clocks below.
ps_set $ps_ip PSU__CRL_APB__GEM3_REF_CTRL__FREQMHZ  {125}
ps_set $ps_ip PSU__CRL_APB__SDIO1_REF_CTRL__FREQMHZ {187.5}
ps_set $ps_ip PSU__CRL_APB__USB0_BUS_REF_CTRL__FREQMHZ {250}

# ---- 2. MIO bank voltages ----
ps_set $ps_ip PSU_BANK_0_IO_STANDARD {LVCMOS18}   ;# MIO0..25, 1.8V
ps_set $ps_ip PSU_BANK_1_IO_STANDARD {LVCMOS33}   ;# MIO26..51, 3.3V
ps_set $ps_ip PSU_BANK_2_IO_STANDARD {LVCMOS33}   ;# MIO52..77, 3.3V

# ---- 3. SD1: SD card, 4-bit, MIO46..51, no CD/WP ----
# NOTE: In Vivado 2023.1, slot type "SD 3.0" forces an 8-bit MIO39..51
# interface and conflicts with UART0 on MIO42/43. Slot type "SD 2.0"
# selects the 4-bit MIO46..51 pin set needed by this board.
# In a block design, dependent parameters are only enabled after the
# peripheral itself is enabled, so enable first then select the mode/IO.
ps_set $ps_ip PSU__SD1__PERIPHERAL__ENABLE   {1}
ps_set $ps_ip PSU__SD1__SLOT_TYPE            {SD 2.0}
ps_set $ps_ip PSU__SD1__DATA_TRANSFER_MODE   {4Bit}
ps_set $ps_ip PSU__SD1__PERIPHERAL__IO       {MIO 46 .. 51}
ps_set $ps_ip PSU__SD1__GRP_CD__ENABLE       {0}
ps_set $ps_ip PSU__SD1__GRP_WP__ENABLE       {0}
ps_set $ps_ip PSU_SD1_INTERNAL_BUS_WIDTH     {4}

# ---- 4. UART0: MIO42..43, 115200 ----
# Direction (which MIO is TX/RX) will be verified on hardware.
ps_set $ps_ip PSU__UART0__PERIPHERAL__ENABLE {1}
ps_set $ps_ip PSU__UART0__PERIPHERAL__IO     {MIO 42 .. 43}
ps_set $ps_ip PSU__UART0__BAUD_RATE          {115200}
ps_set $ps_ip PSU__UART1__PERIPHERAL__ENABLE {0}

# ---- 5. SD0: onboard eMMC, 8-bit, MIO13..22, reset MIO23 ----
# Enabled for completeness; this bring-up test app does not test eMMC.
ps_set $ps_ip PSU__SD0__PERIPHERAL__ENABLE   {1}
ps_set $ps_ip PSU__SD0__SLOT_TYPE            {eMMC}
ps_set $ps_ip PSU__SD0__DATA_TRANSFER_MODE   {8Bit}
ps_set $ps_ip PSU__SD0__PERIPHERAL__IO       {MIO 13 .. 22}
ps_set $ps_ip PSU__SD0__RESET__ENABLE        {1}
ps_set $ps_ip PSU_SD0_INTERNAL_BUS_WIDTH     {8}

# ---- 6. GEM3: RGMII MIO64..75, MDIO MIO76..77, KSZ9031 @ addr 5 (measured) ----
ps_set $ps_ip PSU__ENET3__PERIPHERAL__ENABLE {1}
ps_set $ps_ip PSU__ENET3__PERIPHERAL__IO     {MIO 64 .. 75}
ps_set $ps_ip PSU__ENET3__GRP_MDIO__ENABLE   {1}
ps_set $ps_ip PSU__ENET3__GRP_MDIO__IO       {MIO 76 .. 77}

# ---- 7. USB0 ULPI + USB3 GTR Lane0 ----
# USB3_0 must be enabled before selecting the USB0 GTR reference clock.
ps_set $ps_ip PSU__USB0__PERIPHERAL__ENABLE  {1}
ps_set $ps_ip PSU__USB0__PERIPHERAL__IO      {MIO 52 .. 63}
ps_set $ps_ip PSU__USB3_0__PERIPHERAL__ENABLE {1}
ps_set $ps_ip PSU__USB3_0__PERIPHERAL__IO    {GT Lane0}
ps_set $ps_ip PSU__USB0__REF_CLK_SEL         {Ref Clk0}
ps_set $ps_ip PSU__USB0__REF_CLK_FREQ        {100}

# ---- 8. GPIO for reset/LED control ----
# MIO39 = USB0 reset (active low), MIO40 = PS_LED, MIO41 = PHY reset (active low)
# MIO direction/pullup are configured by software through XGpioPs at runtime;
# the PS init code only needs the GPIO controller MIO banks enabled.
ps_set $ps_ip PSU__GPIO0_MIO__PERIPHERAL__ENABLE {1}
ps_set $ps_ip PSU__GPIO1_MIO__PERIPHERAL__ENABLE {1}
ps_set $ps_ip PSU__GPIO2_MIO__PERIPHERAL__ENABLE {1}

# ---- 9. TTC0 timer (useful for lwIP periodic timers / software timing) ----
ps_set $ps_ip PSU__TTC0__PERIPHERAL__ENABLE {1}

# ---- 10. Explicitly disable unused peripherals ----
foreach prop {
    PSU__QSPI__PERIPHERAL__ENABLE
    PSU__PCIE__PERIPHERAL__ENABLE
    PSU__I2C0__PERIPHERAL__ENABLE
    PSU__I2C1__PERIPHERAL__ENABLE
    PSU__ENET0__PERIPHERAL__ENABLE
    PSU__ENET1__PERIPHERAL__ENABLE
    PSU__ENET2__PERIPHERAL__ENABLE
    PSU__SATA__PERIPHERAL__ENABLE
    PSU__NAND__PERIPHERAL__ENABLE
    PSU__CAN0__PERIPHERAL__ENABLE
    PSU__CAN1__PERIPHERAL__ENABLE
    PSU__SPI0__PERIPHERAL__ENABLE
    PSU__SPI1__PERIPHERAL__ENABLE
} {
    ps_set $ps_ip $prop {0}
}

# ---- 11. Verify critical settings ----
ps_expect $ps_ip PSU__DDRC__BUS_WIDTH            {16 Bit}
ps_expect $ps_ip PSU__DDRC__DRAM_WIDTH           {16 Bits}
ps_expect $ps_ip PSU__DDRC__DEVICE_CAPACITY      {8192 MBits}
ps_expect $ps_ip PSU__DDRC__ROW_ADDR_COUNT       {16}
ps_expect $ps_ip PSU__DDRC__BG_ADDR_COUNT        {1}
ps_expect $ps_ip PSU__CRF_APB__DDR_CTRL__FREQMHZ {1200}
ps_expect $ps_ip PSU__CRF_APB__DDR_CTRL__ACT_FREQMHZ {599.994019}
ps_expect $ps_ip PSU__CRF_APB__ACPU_CTRL__FREQMHZ {1200}
ps_expect $ps_ip PSU__CRL_APB__IOPLL_CTRL__FBDIV  {90}
ps_expect $ps_ip PSU__CRL_APB__GEM3_REF_CTRL__FREQMHZ {125}
ps_expect $ps_ip PSU_BANK_0_IO_STANDARD          {LVCMOS18}
ps_expect $ps_ip PSU_BANK_1_IO_STANDARD          {LVCMOS33}
ps_expect $ps_ip PSU_BANK_2_IO_STANDARD          {LVCMOS33}
ps_expect $ps_ip PSU__SD1__PERIPHERAL__ENABLE    {1}
ps_expect $ps_ip PSU__SD1__PERIPHERAL__IO        {MIO 46 .. 51}
ps_expect $ps_ip PSU__SD1__DATA_TRANSFER_MODE    {4Bit}
ps_expect $ps_ip PSU__SD1__SLOT_TYPE             {SD 2.0}
ps_expect $ps_ip PSU__SD0__PERIPHERAL__IO        {MIO 13 .. 22}
ps_expect $ps_ip PSU__UART0__PERIPHERAL__ENABLE  {1}
ps_expect $ps_ip PSU__UART0__PERIPHERAL__IO      {MIO 42 .. 43}
ps_expect $ps_ip PSU__ENET3__PERIPHERAL__ENABLE  {1}
ps_expect $ps_ip PSU__ENET3__PERIPHERAL__IO      {MIO 64 .. 75}
ps_expect $ps_ip PSU__ENET3__GRP_MDIO__IO        {MIO 76 .. 77}
ps_expect $ps_ip PSU__USB0__PERIPHERAL__ENABLE   {1}
ps_expect $ps_ip PSU__USB0__PERIPHERAL__IO       {MIO 52 .. 63}
ps_expect $ps_ip PSU__USB0__REF_CLK_FREQ         {100}
ps_expect $ps_ip PSU__USB3_0__PERIPHERAL__ENABLE {1}
ps_expect $ps_ip PSU__USB3_0__PERIPHERAL__IO     {GT Lane0}
ps_expect $ps_ip PSU__TTC0__PERIPHERAL__ENABLE   {1}
ps_expect $ps_ip PSU__QSPI__PERIPHERAL__ENABLE   {0}
ps_expect $ps_ip PSU__PCIE__PERIPHERAL__ENABLE   {0}

# Save the effective PS configuration for review/logs.
set sf [open $summary_path w]
puts $sf "Board: xczu2cg-sfvc784-2-i bring-up PS-only platform"
foreach p {
    PSU__PSS_REF_CLK__FREQMHZ
    PSU__DDRC__MEMORY_TYPE PSU__DDRC__SPEED_BIN PSU__DDRC__BUS_WIDTH
    PSU__DDRC__DRAM_WIDTH PSU__DDRC__DEVICE_CAPACITY
    PSU__DDRC__ROW_ADDR_COUNT PSU__DDRC__BG_ADDR_COUNT PSU__DDRC__ECC
    PSU__CRF_APB__DDR_CTRL__FREQMHZ PSU__CRF_APB__DDR_CTRL__ACT_FREQMHZ
    PSU__DDR__INTERFACE__FREQMHZ PSU__CRF_APB__ACPU_CTRL__FREQMHZ
    PSU__CRF_APB__ACPU_CTRL__ACT_FREQMHZ
    PSU__CRL_APB__IOPLL_CTRL__FBDIV
    PSU__CRL_APB__GEM3_REF_CTRL__FREQMHZ
    PSU__CRL_APB__SDIO1_REF_CTRL__FREQMHZ
    PSU__CRL_APB__USB0_BUS_REF_CTRL__FREQMHZ
    PSU_BANK_0_IO_STANDARD PSU_BANK_1_IO_STANDARD PSU_BANK_2_IO_STANDARD
    PSU__UART0__PERIPHERAL__ENABLE PSU__UART0__PERIPHERAL__IO PSU__UART0__BAUD_RATE
    PSU__SD0__PERIPHERAL__ENABLE PSU__SD0__PERIPHERAL__IO PSU__SD0__SLOT_TYPE PSU__SD0__DATA_TRANSFER_MODE
    PSU__SD1__PERIPHERAL__ENABLE PSU__SD1__PERIPHERAL__IO PSU__SD1__SLOT_TYPE PSU__SD1__DATA_TRANSFER_MODE
    PSU__SD1__GRP_CD__ENABLE PSU__SD1__GRP_WP__ENABLE
    PSU__GEM3__REF_CLK_FREQ PSU__ENET3__PERIPHERAL__ENABLE PSU__ENET3__PERIPHERAL__IO
    PSU__ENET3__GRP_MDIO__ENABLE PSU__ENET3__GRP_MDIO__IO
    PSU__USB0__PERIPHERAL__ENABLE PSU__USB0__PERIPHERAL__IO
    PSU__USB0__REF_CLK_SEL PSU__USB0__REF_CLK_FREQ
    PSU__USB3_0__PERIPHERAL__ENABLE PSU__USB3_0__PERIPHERAL__IO
    PSU__QSPI__PERIPHERAL__ENABLE PSU__PCIE__PERIPHERAL__ENABLE
    PSU__I2C0__PERIPHERAL__ENABLE PSU__I2C1__PERIPHERAL__ENABLE
    PSU__GPIO0_MIO__PERIPHERAL__ENABLE PSU__GPIO1_MIO__PERIPHERAL__ENABLE
    PSU__GPIO2_MIO__PERIPHERAL__ENABLE
    PSU__TTC0__PERIPHERAL__ENABLE
} {
    if {[catch {get_property CONFIG.$p $ps_ip} v]} {
        puts $sf [format "%-45s = <n/a>" $p]
    } else {
        puts $sf [format "%-45s = %s" $p $v]
    }
}
close $sf
puts "INFO: PS config summary written to $summary_path"

# The PS AXI HPM0 LPD master has a free-running clock input; tie it to
# PS PL clock 0 even though no PL logic is instantiated.
connect_bd_net [get_bd_pins zynq_ultra_ps_e_0/pl_clk0]                [get_bd_pins zynq_ultra_ps_e_0/maxihpm0_lpd_aclk]

validate_bd_design
save_bd_design

# ---- 12. Wrapper, constraints, implementation, bitstream ----
set bd_file [get_files ${bd_name}.bd]
set wrapper [make_wrapper -files $bd_file -top]
add_files -norecurse $wrapper
set_property top ${bd_name}_wrapper [current_fileset]

set xdc_file [file join $repo_root fpga constraints bringup.xdc]
if {[file exists $xdc_file]} {
    add_files -fileset constrs_1 -norecurse $xdc_file
}

update_compile_order -fileset sources_1

launch_runs impl_1 -to_step write_bitstream -jobs 4
wait_on_run impl_1
if {[get_property PROGRESS [get_runs impl_1]] ne "100%"} {
    error "Implementation failed, check build/vivado_bringup/project/${prj_name}.runs/impl_1"
}

# ---- 13. Export XSA (with bitstream) for Vitis ----
write_hw_platform -fixed -include_bit -force -file $xsa_path
puts "INFO: XSA exported: $xsa_path"
puts "INFO: DONE"
