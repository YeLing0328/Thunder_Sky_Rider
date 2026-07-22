#!/usr/bin/env bash
# Standalone armclang build for project "2".
# Uses the locally installed TI MSPM0 SDK at D:\ti\mspm0_sdk_2_10_00_04.
set -u
BIN="/d/keil5/ARM/ARMCLANG/Bin"
CC="$BIN/armclang.exe"
ASM="$BIN/armasm.exe"
LD="$BIN/armlink.exe"
FE="$BIN/fromelf.exe"
PROJ="/d/intelligent vehicle/wuque/3"
KEIL="$PROJ/keil"
OBJ="$PROJ/tmp/build/obj"
rm -rf "$OBJ"; mkdir -p "$OBJ"
cd "$KEIL" || exit 9

INCS=(
 -I"D:/ti/mspm0_sdk_2_10_00_04/source/third_party/CMSIS/Core/Include"
 -I"D:/ti/mspm0_sdk_2_10_00_04/source"
 -I"$PROJ"
 -I"$PROJ/ndrivers"
 -I"$KEIL/Hal" -I"$KEIL/App" -I"$KEIL/Mt" -I"$KEIL/OS"
 -I"$KEIL/Hal/st2315" -I"$KEIL/Duty" -I"$KEIL/ZF_IMU"
)
CFLAGS=(--target=arm-arm-none-eabi -mcpu=cortex-m0plus -mthumb -c -O2 -g -funsigned-char -D__MSPM0G3507__ -D__MICROLIB -ffunction-sections -fdata-sections)

fail=0; ok=0
while IFS= read -r line; do
  line="${line%$'\r'}"
  line="${line#$'\xef\xbb\xbf'}"           # strip UTF-8 BOM if present
  [ -z "$line" ] && continue
  src="${line//\\//}"                      # backslash -> forward slash
  case "$src" in
    ./*)  src="$KEIL/${src#./}";;
    ../*) src="$PROJ/${src#../}";;
  esac
  base="$(basename "${src%.c}")"
  o="$OBJ/$base.o"
  if "$CC" "${CFLAGS[@]}" "${INCS[@]}" "$src" -o "$o" 2> "$OBJ/$base.err"; then
    ok=$((ok+1))
  else
    fail=$((fail+1)); echo "FAIL: $base"; sed -n '1,4p' "$OBJ/$base.err"
  fi
done < "$PROJ/tmp/srclist.txt"

echo "=== compiled ok=$ok fail=$fail ==="
[ "$fail" -ne 0 ] && { echo "ABORT: compile errors"; exit 1; }

"$ASM" --cpu=Cortex-M0+ --predefine "__MICROLIB SETA 1" "$KEIL/startup_mspm0g350x_uvision.s" -o "$OBJ/startup.o" || { echo "ASM FAIL"; exit 2; }

"$LD" --cpu=Cortex-M0+ --library_type=microlib --scatter="$KEIL/mspm0g3507.sct" --entry=Reset_Handler \
   "$OBJ"/*.o -o "$PROJ/tmp/build/ncontroller.axf" \
   --map --list="$PROJ/tmp/build/link.map" || { echo "LINK FAIL"; exit 3; }

"$FE" --i32 --output="$PROJ/tmp/build/ncontroller.hex" "$PROJ/tmp/build/ncontroller.axf" || { echo "FROMELF FAIL"; exit 4; }
cp "$PROJ/tmp/build/ncontroller.hex" "$KEIL/Objects/ncontroller.hex"
cp "$PROJ/tmp/build/ncontroller.axf" "$KEIL/Objects/ncontroller.axf"
echo "=== HEX OK -> keil/Objects/ncontroller.hex (+.axf) ==="
ls -l "$KEIL/Objects/ncontroller.hex"

