#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p .re/034/album-qa034full
for i in {1..60};do mkdir -p .re/034/album-qa034full/$i.unlocked;done
sed 's/if(frames==9)/if(frames>=9 \&\& frames<=17)/;s/frames==11/frames==19/;s/frames==13/frames==21/;s/qa034menu-\$lang/qa034full/;s/034\/\$lang/034\/all-$lang/;s/034\/menu-/034\/gallery-/;s@^cd .*@:@;s@/panel\.@/gallery.@g' strumenti/catture034.sh |bash -s -- "${1:-it}"
