# ============================================================
# ps/test/bringup/create_vitis_project.tcl
# Create the Vitis 2023.1 workspace, platform (from the bring-up XSA),
# application and build it via xsct.
#
# Prerequisite:
#   vivado -mode batch -source fpga/scripts/bringup/create_ps_test_project.tcl
#   -> build/vivado_bringup/seekcytometer_v3_bringup.xsa
#
# Usage (from repo root):
#   xsct ps/test/bringup/create_vitis_project.tcl
# Output:
#   build/vitis_bringup/bringup_test/Debug/bringup_test.elf
# ============================================================

set script_dir [file normalize [file dirname [info script]]]
set repo_root  [file normalize [file join $script_dir .. .. ..]]
set xsa_path   [file join $repo_root build vivado_bringup seekcytometer_v3_bringup.xsa]
set ws_dir     [file join $repo_root build vitis_bringup]
set app_name   "bringup_test"
set plat_name  "ps_bringup"
set domain     "standalone_domain"

if {![file exists $xsa_path]} {
    error "XSA not found: $xsa_path. Run fpga/scripts/bringup/create_ps_test_project.tcl first."
}

# Recreate the workspace so the platform is always in a known-good state.
file delete -force $ws_dir
file mkdir $ws_dir
setws $ws_dir

platform create -name $plat_name -hw $xsa_path -proc psu_cortexa53_0 -os standalone
platform active $plat_name
domain active $domain

# Add FatFs library used by the SD FAT32 file test.
bsp setlib -name xilffs
bsp write

puts "INFO: generating platform/BSP/FSBL..."
platform generate

puts "INFO: creating application..."
app create -name $app_name -platform $plat_name -domain $domain \
    -template "Empty Application" -lang C

# Copy bring-up sources into the generated app.
set app_src [file join $ws_dir $app_name src]
foreach f [glob -nocomplain [file join $script_dir *.c]] {
    file copy -force $f $app_src
}
foreach f [glob -nocomplain [file join $script_dir *.h]] {
    file copy -force $f $app_src
}

puts "INFO: building application..."
app build -name $app_name

set elf_path [file join $ws_dir $app_name Debug "${app_name}.elf"]
if {![file exists $elf_path]} {
    error "Build failed: ELF not found at $elf_path"
}
puts "INFO: build OK -> $elf_path"
puts "INFO: DONE"
