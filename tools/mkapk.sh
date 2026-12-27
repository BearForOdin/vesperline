# mkapk.sh: package, align, sign and verify dist/VESPERLINE.apk   (run mkso.sh arm64 and mkso.sh arm first: the APK holds both, because many cheap phones run a 32-bit Android)
cd "$(dirname "${BASH_SOURCE[0]}")/.."; R=$(pwd -W); S=${ANDROID_HOME:-$(cygpath -m "$LOCALAPPDATA")/Android/Sdk}; B=$S/build-tools/36.0.0; J=$(ls -d android/dl/jre/x/*/bin); O=obj/apk; export TMP=$(pwd -W)/obj TEMP=$(pwd -W)/obj
rm -rf $O; mkdir -p $O dist; $B/aapt2.exe compile --dir android/app/res -o $O/res.zip || exit 1
$B/aapt2.exe link -o $O/base.apk -I $S/platforms/android-36/android.jar --manifest android/app/AndroidManifest.xml -A android/assets --min-sdk-version 29 --target-sdk-version 34 $O/res.zip || exit 1
python - "$@" <<'P'
import zipfile,sys,os
src=zipfile.ZipFile('obj/apk/base.apk'); z=zipfile.ZipFile('obj/apk/full.apk','w')
def put(n,d,store):
    i=zipfile.ZipInfo(n,(2026,1,1,0,0,0)); i.compress_type=zipfile.ZIP_STORED if store else zipfile.ZIP_DEFLATED; z.writestr(i,d,compresslevel=None if store else 9)
for n in src.namelist(): put(n,src.read(n),n=='resources.arsc' or n.endswith('.png'))
for abi,d in (('arm64-v8a','arm64'),('armeabi-v7a','arm'),('x86_64','x64')):
    f=f'obj/{d}/libvesperline.so'
    if d!='x64' or ('x64' in sys.argv[1:] and os.path.exists(f)): put(f'lib/{abi}/libvesperline.so',open(f,'rb').read(),True)
z.close()
P
$B/zipalign.exe -f -P 16 4 $O/full.apk $O/aligned.apk || exit 1
K=android/key/vesperline.p12; if [ ! -f $K ]; then P=$(python -c "import secrets;print(secrets.token_hex(16))"); echo "$P" > android/key/password.txt; $J/keytool.exe -genkeypair -keystore $K -storetype PKCS12 -storepass:file android/key/password.txt -alias vesperline -keyalg RSA -keysize 3072 -validity 10950 -dname "CN=Vesperline" || exit 1; fi
OUT=${OUT:-dist/VESPERLINE.apk}; $J/java.exe -Xmx384m -jar $B/lib/apksigner.jar sign --ks $K --ks-pass file:android/key/password.txt --ks-key-alias vesperline --v1-signing-enabled false --out $OUT $O/aligned.apk || exit 1; rm -f $OUT.idsig
$J/java.exe -Xmx384m -jar $B/lib/apksigner.jar verify -v --min-sdk-version 29 $OUT | head -8; $B/zipalign.exe -c -P 16 4 $OUT && echo aligned; ls -la $OUT; $B/aapt2.exe dump badging $OUT | head -14
