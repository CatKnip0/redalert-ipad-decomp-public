#!/bin/bash
# Unpacks the headers of the iOS 4.2 SDK (build 8C134, the one named in the game's Info.plist) for the Objective-C part
# of the game. Needs your own copy of Apple's xcode_3.2.5_and_ios_sdk_4.2_final.dmg. Nothing in it is run, and the
# headers are Apple's: they stay in ~/ra-match and are never committed. Run setup.sh first.
#   wsl bash tools/matching/sdk.sh <xcode_3.2.5_and_ios_sdk_4.2_final.dmg>
#
# iPhoneOS4.2.sdk         for the game code
# iPhoneOS4.2-old.sdk     the same without declarations that use blocks, which the engine library's compiler cannot read
#                         (the library was built with an older SDK, but the image has headers for 4.2 only)
set -u
ulimit -v 6000000
B=${RA_MATCH:-$HOME/ra-match}; export LD_LIBRARY_PATH=$B/hostlibs
Z=$B/root/usr/lib/7zip/7z; W=$B/sdk-work; OUT=$B/iPhoneOS4.2.sdk; OLD=$B/iPhoneOS4.2-old.sdk
die() { echo "sdk: $*" >&2; exit 1; }
if [ ! -f $OUT/usr/include/c++/4.2.1/vector ]; then
    [ -f "${1:-}" ] || die "give the path of xcode_3.2.5_and_ios_sdk_4.2_final.dmg"
    [ -x $Z ] || die "run setup.sh first"
    echo "ff0b976cc991264dc0df571d01881cd39e112c1f  $1" | sha1sum -c --quiet || die "not the expected file"
    s=Platforms/iPhoneOS.platform/Developer/SDKs/iPhoneOS4.2.sdk
    rm -rf $W; mkdir -p $W && cd $W || die $W
    $Z e -y "$1" "Xcode and iOS SDK/Packages/iPhoneSDK4_2.pkg" > dmg.log 2>&1
    $Z x -y iPhoneSDK4_2.pkg > pkg.log 2>&1; [ -f Payload~ ] || die "no payload, see $W/pkg.log"
    # all of usr/include: the C++ library's headers have no file extension
    $Z x -y -snl -otree Payload~ '-ir!*.h' '-ir!*.plist' '-ir!Headers' "-i!./$s/usr/include" "-i!./$s/usr/lib/crt1.3.1.o" > cpio.log 2>&1
    grep -q 8C134 tree/$s/System/Library/CoreServices/SystemVersion.plist || die "wrong SDK build"
    rm -rf $OUT; mv tree/$s $OUT; cd /; rm -rf $W
fi
if [ ! -d $OLD ]; then
    cp -a $OUT $OLD.tmp
    grep -rlE '\(\^|CompletionHandler' $OLD.tmp/System/Library/Frameworks --include='*.h' | xargs sed -i -E '/\(\^|CompletionHandler/d'
    mv $OLD.tmp $OLD
fi
echo "ready: $OUT, $(find $OUT -type f | wc -l) files"
