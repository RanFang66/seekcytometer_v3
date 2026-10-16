# ============================================================
# fpga/scripts/create_project.tcl
# 在 build/vivado/ 下生成 Vivado 工程，源码统一指向 fpga/。
#
# 用法（在仓库根目录执行）：
#   GUI  : vivado -source fpga/scripts/create_project.tcl
#   batch: vivado -mode batch -source fpga/scripts/create_project.tcl
# ============================================================

set prj_name "seekcytometer_v3"
set prj_dir  [file normalize "[file dirname [info script]]/../../build/vivado"]
set src_root [file normalize "[file dirname [info script]]/.."]

# ---- 器件（TODO: 按实际板卡修改） ----
set part "xczu7ev-ffvc1156-2-e"
# set_property board_part <board> [current_project]   ;# 若用官方开发板

# ---- 1. 建工程 ----
create_project -force $prj_name $prj_dir -part $part

# ---- 2. RTL 源码（按模块引入，清晰可维护） ----
# 模块拆分后可精确列出：
#   add_files -norecurse [glob [file join $src_root rtl common *.v]]
#   add_files -norecurse [glob [file join $src_root rtl adc *.v]]
#   add_files -norecurse [glob [file join $src_root rtl filter *.v]]
#   add_files -norecurse [glob [file join $src_root rtl analysis *.v]]
#   add_files -norecurse [glob [file join $src_root rtl speed *.v]]
#   add_files -norecurse [glob [file join $src_root rtl gating *.v]]
#   add_files -norecurse [glob [file join $src_root rtl drive *.v]]
# 起步阶段先全量引入：
add_files -scan_for_includes [file join $src_root rtl]

# ---- 3. 约束 ----
add_files -fileset constrs_1 [glob [file join $src_root constraints *.xdc]]

# ---- 4. IP ----
# add_files -norecurse [glob [file join $src_root ip * *.xci]]

# ---- 5. 接口契约生成头文件的 include 路径（改进点1：单一事实来源） ----
set_property include_dirs [file normalize "[file join $src_root .. contracts generated]"] \
    [get_filesets sources_1]

# ---- 6. 顶层模块 ----
# set_property top <top_module> [current_fileset]

puts "INFO: project '$prj_name' created at $prj_dir"
puts "INFO: sources from $src_root"
