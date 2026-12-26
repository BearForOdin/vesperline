# tgl.sh script [w h]: run a test script on the phone renderer
cd "$(dirname "${BASH_SOURCE[0]}")/.."; timeout 170 android/test/vespgl.exe --root $(pwd -W)/android/ --test $1 --size ${2:-1600} ${3:-720} 2>&1 | grep -v "WARN\|fakepath\|^.\?$"; cat $1.log
