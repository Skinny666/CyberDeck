#!/bin/bash
# Regenera os artefatos versionados a partir das fontes/assets.
# index.html (modelo 3D) NAO entra aqui: e gerado separadamente por ../build.sh.
set -e
cd "$(dirname "$0")"          # firmware/
if [[ ! -d "${CYBERDECK_USB:-}/cyberdeck/templates" ]]; then
  echo "Defina CYBERDECK_USB com a raiz montada do pendrive para regenerar os portais." >&2
  exit 1
fi

# graficos.h: gera_graficos.py le ../previa/desenho.js e src/*, escreve src/graficos.h (cwd-relativo)
python3 gera_graficos.py
echo "graficos.h OK"

# portal_gerado.h: HTML vem de $CYBERDECK_USB/cyberdeck/templates; so metadados ficam na flash
cd ../previa
python3 gera_portal.py "$CYBERDECK_USB"
echo "portal_gerado.h OK"

# previa.html: gera.py junta modelo.html + desenho.js (cwd-relativo), escreve previa/previa.html
python3 gera.py
echo "previa.html OK"
