#!/bin/zsh
set -euo pipefail
cd "$(dirname "$0")/../.."
source production/scripts/env.sh
exe=production/cache/build/painter
source_audio='music/bustling-life-piano-v3.2.0.wav'
film='releases/bustling-life-4k120-master.mov'
view='releases/bustling-life-widescreen-60fps.mp4'
temp=production/cache/encode
tone=(-color_range tv -colorspace bt709 -color_primaries bt709 -color_trc bt709)
function encode_movie() {
   local first=$1 last=$2 quality=$3 out=$4
   local -a audio_args
   audio_args=(-c:a copy)
   if [[ $first != 0 || $last != 35570 ]]; then
      audio_args=(-af "atrim=start_sample=$((first*800)):end_sample=$((last*800)),asetpts=PTS-STARTPTS" -c:a pcm_f32le)
   fi
   "$exe" frames 4032 "$first" "$last" 1 | ffmpeg -nostdin -hide_banner -y -loglevel warning -xerror \
     -f rawvideo -pixel_format p010le -video_size 4032x1728 -framerate 120 "${tone[@]}" -i pipe:0 -i "$source_audio" \
     -map 0:v -map 1:a -map_metadata -1 -vf setsar=1 -fps_mode passthrough \
     -c:v hevc_videotoolbox -profile:v main10 -pix_fmt p010le -q:v "$quality" -g 240 -bsf:v hevc_metadata=level=5.2 -tag:v hvc1 \
     "${tone[@]}" "${audio_args[@]}" -video_track_timescale 96000 -movie_timescale 96000 \
     -metadata title='烟火闹 · Bustling Life' "$out"
   ffprobe -v error -show_entries 'stream=codec_name,codec_tag_string,profile,pix_fmt,avg_frame_rate,width,height,duration_ts,nb_frames,duration,bit_rate:format=size' -of compact "$out"
}
mode=$1
shift
case $mode in
 build)
   clang++ -std=c++17 -O3 -Wall -Wno-c++11-narrowing -fobjc-arc -I/opt/homebrew/include -L/opt/homebrew/lib -lpng -framework Foundation -framework Metal -framework CoreGraphics -framework CoreText production/src/render.mm -o "$exe"
   ;;
 test)
   clang++ -std=c++17 -Wall -O3 -Wno-c++11-narrowing -I/opt/homebrew/include -L/opt/homebrew/lib -lpng production/src/motion_test.cpp -o production/cache/build/motion_test
   production/cache/build/motion_test | tee production/checks/motion-check.txt
   ;;
 proof)
   size=$1
   dir=production/cache/tests/$2
   shift 2
   mkdir -p "$dir"
   "$exe" proof "$size" "$dir" "$@"
   ;;
 gait)
   "$exe" proof 2016 production/checks 13772 13683 13953
   "$exe" frames 2016 13548 14081 1 | ffmpeg -nostdin -hide_banner -y -loglevel error -xerror \
     -f rawvideo -pixel_format p010le -video_size 2016x864 -framerate 120 "${tone[@]}" -i pipe:0 -i "$source_audio" \
     -map 0:v -map 1:a -map_metadata -1 -vf 'select=not(mod(n\,2)),setpts=N/60/TB,format=yuv420p,setsar=1' -r 60 \
     -af 'atrim=start_sample=10838400:end_sample=11264800,asetpts=PTS-STARTPTS,aresample=48000' \
     -c:v libx264 -preset fast -crf 15 -g 120 "${tone[@]}" -c:a aac -b:a 320k -movflags +faststart production/checks/patrol-motion-review.mp4
   ;;
 trial)
   encode_movie 4908 5148 76 "$temp/quality-trial-portrait.mov"
   encode_movie 31570 32290 76 "$temp/quality-trial-finale.mov"
   ;;
 master)
   if [[ -f "$film" ]]; then
       ffprobe -v error -show_entries 'stream=codec_name,width,height,avg_frame_rate,nb_frames' -of compact "$film"
       exit 0
   fi
   encode_movie 0 35570 76 "$temp/bustling-life-rendering.mov"
   activate_yanhuonao_python
   python production/scripts/tier.py encode
   mv -n "$temp/bustling-life-rendering.mov" "$film"
   ;;
 stills)
   dir=production/checks
   ffmpeg -nostdin -v error -xerror -y -hwaccel videotoolbox -ss 114 -i "$film" -an \
     -vf 'select=eq(n\,92),scale=in_color_matrix=bt709:out_range=pc,format=rgb24' -frames:v 1 -update 1 "$dir/master-frame-13772.png"
   ffmpeg -nostdin -v error -xerror -y -hwaccel videotoolbox -ss 215 -i "$film" -an \
     -vf 'select=eq(n\,9)+eq(n\,10)+eq(n\,56)+eq(n\,116)+eq(n\,175),scale=1176:504:flags=lanczos:in_color_matrix=bt709:out_range=pc,format=rgb24,tile=1x5:padding=4:margin=4:color=0x0b1524' \
     -frames:v 1 -update 1 "$dir/master-frame-liftoff.png"
   ffmpeg -nostdin -v error -xerror -y -hwaccel videotoolbox -i "$film" -an \
     -vf 'select=eq(n\,1028)+eq(n\,4161)+eq(n\,5228)+eq(n\,7148)+eq(n\,9281)+eq(n\,12346)+eq(n\,12961)+eq(n\,13772)+eq(n\,15040)+eq(n\,15931)+eq(n\,16691)+eq(n\,17610)+eq(n\,18533)+eq(n\,19343)+eq(n\,21411)+eq(n\,26983)+eq(n\,29223)+eq(n\,31823)+eq(n\,32774)+eq(n\,33391)+eq(n\,35080),scale=700:300:flags=lanczos:in_color_matrix=bt709:out_color_matrix=bt601:out_range=pc,format=yuvj444p,tile=3x7:padding=8:margin=8:color=0x101926' \
     -frames:v 1 -q:v 2 -update 1 "$dir/master-frame-grid.jpg"
   ;;
 verify)
   activate_yanhuonao_python
   python production/scripts/verify.py "$1" metal
   ;;
 portable)
   if [[ -f "$view" ]]; then
       ffprobe -v error -show_entries 'stream=codec_name,width,height,avg_frame_rate,nb_frames' -of compact "$view"
       exit 0
   fi
   ffmpeg -nostdin -hide_banner -y -loglevel warning -xerror -hwaccel videotoolbox -i "$film" \
     -map 0:v -map 0:a -vf 'select=not(mod(n\,2)),setpts=N/60/TB,scale=2520:1080:flags=lanczos:out_color_matrix=bt709,format=yuv420p,setsar=1' -r 60 \
     -c:v libx264 -preset fast -crf 15.5 -g 120 -profile:v high -level 5.1 "${tone[@]}" \
     -c:a aac -b:a 320k -ar 48000 -video_track_timescale 48000 -movie_timescale 48000 \
     -movflags +faststart -progress production/cache/encode/portable-progress.txt -metadata title='烟火闹 · Bustling Life' "$temp/bustling-life-portable-rendering.mp4"
   mv -n "$temp/bustling-life-portable-rendering.mp4" "$view"
   ;;
 *) exit 2 ;;
esac
