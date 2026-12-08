#!/bin/sh
set -e

ROOT="$(pwd)"
SITE="$ROOT/www/tester"

# 1. Directory structure required by the tester
mkdir -p "$SITE/YoupiBanane/nop" "$SITE/YoupiBanane/Yeah"

echo "youpi bad extension" > "$SITE/YoupiBanane/youpi.bad_extension"
echo "youpi bla"           > "$SITE/YoupiBanane/youpi.bla"
echo "nop youpi"           > "$SITE/YoupiBanane/nop/youpi.bad_extension"
echo "other pouic"         > "$SITE/YoupiBanane/nop/other.pouic"
echo "not happy"           > "$SITE/YoupiBanane/Yeah/not_happy.bad_extension"

# 2. "/" must answer GET with 200, so it needs an index file
echo "<h1>webserv tester</h1>" > "$SITE/index.html"

# 3. Directory for POST bodies
mkdir -p "$SITE/post_body"  

# 4. The two binaries come from the 42 subject page
for bin in tester cgi_tester; do
    if [ -f "$ROOT/$bin" ]; then
        chmod +x "$ROOT/$bin"
        echo "found: $ROOT/$bin"
    else
        echo "WARNING: $bin not found in $ROOT"
    fi
done

echo "Done. Files under $SITE"
