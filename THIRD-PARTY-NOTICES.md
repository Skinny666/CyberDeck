# Avisos de terceiros

O firmware do CyberDeck incorpora os componentes de terceiros abaixo. Cada um mantém a
sua própria licença e aviso de copyright. Como parte deles está sob **GPLv2+**, o
binário combinado é uma obra derivada e deve ser distribuído sob **GPLv2 ou posterior**.

| Componente | Arquivos | Autor(es) | Licença |
| --- | --- | --- | --- |
| crapto1 / crypto1 | `firmware/src/crapto1.c`, `crapto1.h`, `crypto1.c` | bla `<blapost@gmail.com>` | GPLv2+ |
| Recuperação darkside (crapto1 / mfcuk) | `firmware/src/darkside_recover.c` | derivado de crapto1 / mfcuk | GPLv2+ |
| FatFs (exFAT/FAT) | `firmware/src/fatfs_exfat/ff.c`, `ffunicode.c` e headers | ChaN | BSD de 1 cláusula (licença FatFs) |
| pngle | `firmware/src/pngle/pngle.c`, `pngle.h` | kikuchan (2019) | MIT |
| miniz | `firmware/src/pngle/miniz.c` | Rich Geldreich e colaboradores | Domínio público (unlicense) |

Bibliotecas de plataforma (ESP-IDF, framework Arduino-ESP32, NimBLE, PSA Crypto/Mbed TLS)
são fornecidas pelo PlatformIO/Espressif sob as suas próprias licenças e não são
redistribuídas neste repositório.

Os textos completos de copyright e licença de cada componente estão nos cabeçalhos dos
respectivos arquivos-fonte.
