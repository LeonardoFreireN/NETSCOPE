# NETSCOPE — M5Stack Cardputer (ESP32-S3)

Agora o Cardputer tem uma interface local no LCD e no teclado para escolher a rede Wi-Fi e digitar a senha, sem editar SSID/senha no código.

## Uso no Cardputer
1. Ligue o Cardputer.
2. Ele faz uma busca de redes Wi-Fi 2,4 GHz e lista até 5 redes na tela.
3. Digite o número da rede e pressione ENTER.
4. Digite a senha no teclado e pressione ENTER.
5. Ao conectar, o IP aparece na tela.
6. No celular/PC conectado à mesma rede, abra `http://IP-DO-CARDPUTER`.

Tecla R: nova busca. DEL: apagar caractere. Redes abertas podem ser selecionadas e basta pressionar ENTER com a senha vazia.

## Painel web
Mostra SSID, BSSID/MAC do ponto de acesso, canal, RSSI e tipo geral de segurança. Atualiza automaticamente.

## Segurança e limitações
- Varredura passiva de pontos de acesso, sem desautenticação, interferência ou injeção.
- A varredura normal não revela a lista completa de clientes associados a cada rede.
- Não exponha o servidor web à internet; use apenas sua rede local.
- Senhas Wi-Fi são mantidas em RAM durante a execução e não são gravadas em arquivo.

## Compilar
A configuração PlatformIO segue o guia oficial M5Stack Cardputer:
- `platform = espressif32@6.7.0`
- `board = esp32-s3-devkitc-1`
- biblioteca M5Cardputer.

No VS Code com PlatformIO, abra esta pasta e execute Build. O BIN será gerado em:
`.pio/build/m5stack-cardputer/firmware.bin`

Esta entrega é código-fonte; não inclui BIN pré-compilado. O compilador ESP32 não estava disponível neste ambiente para produzir e validar o arquivo.

## M5Launcher
Use o firmware BIN gerado no build conforme o procedimento de instalação por SD/OTA da versão do M5Launcher que você tem. Mantenha uma forma de restaurar o Launcher antes de substituir o firmware.


## Gerar BIN automaticamente na nuvem
O workflow em `.github/workflows/build.yml` usa GitHub Actions para instalar PlatformIO, compilar e publicar o `firmware.bin` como artefato. Envie o conteúdo do projeto para um repositório GitHub, abra Actions, execute `Build NETSCOPE Cardputer` e baixe `NETSCOPE-Cardputer-BIN` quando a execução terminar com sucesso.
