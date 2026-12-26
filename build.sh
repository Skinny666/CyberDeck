#!/bin/bash
set -e
cd "$(dirname "$0")"
cat shell/head.html parts/a.js parts/b.js parts/c.js shell/tail.html > index.html
# extrai o bloco <script type="module"> e checa sintaxe
python3 - <<'PY'
import re
s=open('index.html').read()
m=re.search(r'<script type="module">(.*?)</script>', s, re.S)
open('/tmp/_check.mjs','w').write(m.group(1))
PY
node --check /tmp/_check.mjs && echo "SYNTAX_OK  $(wc -l < index.html) linhas"
