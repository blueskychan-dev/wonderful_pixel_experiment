### AnyKernel3 Ramdisk Mod Script
## osm0sis @ xda-developers

properties() { '
kernel.string=Wonderful Kernel for Pixel 9 / Pro / Pro XL / Fold
do.devicecheck=1
do.modules=0
do.systemless=1
do.cleanup=1
do.cleanuponabort=0
device.name1=komodo
device.name2=caiman
device.name3=tokay
device.name4=comet
supported.versions=16 - 17.9
supported.patchlevels=
'; }

# Boot image (Image.lz4) — leaves init_boot, vendor_dlkm, and dm-verity intact.
block=boot;
is_slot_device=1;
. tools/ak3-core.sh;
split_boot;
flash_boot;

rm -f "$AKHOME/Image.lz4"

# vendor_kernel_boot (zumapro DTBs)
block=vendor_kernel_boot;
is_slot_device=1;
reset_ak;
split_boot;
flash_boot;
