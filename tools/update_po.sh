#!/bin/sh
# Collects all screen texts into po/sedum.pot and merges them into every translation. Needs gettext.
set -eu
cd "$(dirname "$0")/.."
names=$(mktemp --suffix=.c)
trap 'rm -f "$names"' EXIT
python3 tools/gen_faces.py ui/faces --texts "$names"
xgettext --from-code=UTF-8 --language=C --keyword=_ --keyword=N_ --keyword=C_:1c,2 --keyword=NC_:1c,2 \
    --add-location=file --sort-by-file --package-name=Sedum --copyright-holder="Sedum contributors" \
    -o po/sedum.pot core/src/alarm.c core/src/alert.c core/src/fields.c core/src/view.c core/src/tz_data.c "$names"
# No creation date: it would change the file each time.
sed -i -e '/^"POT-Creation-Date/d' -e 's/charset=CHARSET/charset=UTF-8/' po/sedum.pot
for po in po/*.po; do
    msgmerge --quiet --update --backup=none --no-wrap --add-location=file "$po" po/sedum.pot
    msgfmt --check --statistics -o /dev/null "$po"
done
