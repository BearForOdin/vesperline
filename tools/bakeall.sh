cd "$(dirname "${BASH_SOURCE[0]}")/.."
ALL="terrain sky:0 sky:1 sky:2 kade rook sorel arms_kade arms_rook arms_sorel harrow breaker longfall kestrel tempest hammerfall thornlance skitter warden bulwark seer cantor pod rock0 rock1 rock2 rock3 barrier crate container wall bunker tower lamp pipes generator fabricator platform ramp spire spire2 wreck"
for m in ${@:-$ALL}; do s=$(date +%s%N); case $m in terrain|tex) ./tools/bake.exe $m;; sky:*) ./tools/bake.exe sky ${m#sky:};; *) ./tools/bake.exe model $m;; esac; echo "   [$m $(( ($(date +%s%N)-s)/1000000 )) ms]"; done; echo ALLDONE
