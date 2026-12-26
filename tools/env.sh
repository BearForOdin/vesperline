VSV="C:/Program Files (x86)/Microsoft Visual Studio/18/BuildTools/VC/Tools/MSVC/14.51.36231"
K="C:/Program Files (x86)/Windows Kits/10"; KV=10.0.26100.0
export INCLUDE="$VSV/include;$K/Include/$KV/ucrt;$K/Include/$KV/um;$K/Include/$KV/shared;$K/Include/$KV/winrt"
export LIB="$VSV/lib/x64;$K/Lib/$KV/ucrt/x64;$K/Lib/$KV/um/x64"
export PATH="/c/Program Files (x86)/Microsoft Visual Studio/18/BuildTools/VC/Tools/MSVC/14.51.36231/bin/Hostx64/x64:/c/Program Files (x86)/Windows Kits/10/bin/$KV/x64:$PATH"
export TMP=$(pwd -W)/obj TEMP=$(pwd -W)/obj
export MSYS2_ARG_CONV_EXCL="*" MSYS_NO_PATHCONV=1
