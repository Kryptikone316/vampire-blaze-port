#!/bin/bash
# tools/sheet.sh out.png cols  files... : contact sheet of pictures (ppm/png), each scaled to 256 wide
out=$1; cols=$2; shift 2
n=$#; rows=$(( (n + cols - 1) / cols ))
args=(); filt=""; i=0
for f in "$@"; do args+=(-i "$f"); filt+="[$i:v]scale=256:-1[v$i];"; i=$((i+1)); done
inputs=""; for ((k=0;k<n;k++)); do inputs+="[v$k]"; done
ffmpeg -loglevel error -y "${args[@]}" -filter_complex "${filt}${inputs}xstack=inputs=$n:layout=$(for ((k=0;k<n;k++)); do printf '%d_%d|' $(( (k%cols)*256 )) $(( (k/cols)*192 )); done | sed 's/|$//')" -frames:v 1 "$out"
