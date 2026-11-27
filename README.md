# Maquete EOR — Digital Twin 3D + ESP32 (Vercel)

```
maquete-eor-esp32/
├── api/                      # Funções serverless (Node 18+)
│   ├── _lib.js               # Redis (Upstash REST) + autenticação
│   ├── state.js              # GET  /api/state   -> interface web
│   ├── command.js            # POST /api/command -> botões (PIN)
│   └── device.js             # GET  /api/device  -> ESP32 (chave)
├── simulador.html            # Simulador 3D e telemetria
├── public/                   # Recursos estáticos
├── firmware/esp32_maquete/
│   └── esp32_maquete.ino     # Firmware do ESP32
├── vercel.json  package.json  .env.example  .gitignore
```

## Como funciona
Interface web → `POST /api/command` (PIN) → Redis ← `GET /api/device` (ESP32, a cada 1 s) → GPIOs.
O ESP32 liga-se à Vercel por HTTPS (não precisa de IP público). Latência típica: ~1–2 s.
O ESP32 reporta o estado real, e a interface mostra ONLINE/OFFLINE e confirma o estado.

## Controlos de produção no simulador
Em `simulador.html`, a vazão de vapor é definida numericamente entre 0 e 200 t/d; a produção pode ser ajustada entre 0 e 2.400 bpd. O tempo de produção é ajustável entre 1 e 365 dias e aparece na telemetria.

A energia simulada mantém um valor estável para cada nível de produção e varia proporcionalmente à produção: `4,82 MW × produção (bpd) / 1.200`. Com as bombas dos poços desligadas, a produção e a energia reportadas são zero. Esta relação é uma regra do simulador, não uma previsão física calibrada do campo.

## Mapa de pinos (ESP32 DevKit V1)
| GPIO | Função | Ligação |
|------|--------|---------|
| 23 | Iluminação da maquete | Base do NPN (BC547/2N2222, resistor 1 kΩ) ou gate do MOSFET (IRLZ44N) → LEDs (cada LED com 220–330 Ω) |
| 22 | LEDs do poço | Igual ao GPIO 23, driver separado |
| 25 | Motor — ENA (PWM) | L298N ENA (retirar o jumper de ENA) |
| 26 | Motor — IN1 | L298N IN1 |
| 27 | Motor — IN2 | L298N IN2 |
| 2  | LED de estado | LED azul interno |
| GND | Massa comum | ESP32, L298N, fonte do motor e drivers de LED |
| 5V/VIN | Alimentação | USB ou 5 V estável |

Notas: um GPIO fornece só ~12 mA — use sempre transístor/MOSFET para grupos de LEDs.
Alimente o motor numa fonte própria (5–12 V conforme o motor), ligada ao L298N (+12V/GND), com GND comum ao ESP32.
Saída do L298N: OUT1/OUT2 → motor (cavalo-de-pau). Todos estes GPIOs são seguros no arranque.

## Deploy na Vercel
1. Importe o repositório na Vercel; a configuração do projeto executa `npm run build` e publica `dist/`. A pasta `api/` contém as funções serverless.
2. Em *Storage / Marketplace*, adicione **Upstash Redis** ao projeto (cria `UPSTASH_REDIS_REST_URL` e `..._TOKEN`).
3. Em *Settings → Environment Variables* defina `CONTROL_PIN` e `DEVICE_KEY` (valores longos e secretos) e faça *Redeploy*.
4. Abra o site, escreva o PIN no painel "Maquete Física" e use os botões.
CLI alternativa: `npm i -g vercel && vercel --prod`.

## Firmware
1. Arduino IDE → instalar *esp32 by Espressif* (2.x ou 3.x). Placa: **ESP32 Dev Module**.
2. Editar no `.ino`: `WIFI_SSID`, `WIFI_PASS`, `API_HOST` (URL da Vercel) e `DEVICE_KEY` (igual à Vercel).
3. Carregar. O Monitor Série (115200) mostra `light=… pump=…` a cada comando.

Comportamento: **Ligar Iluminação** → GPIO 23 ON. **Ligar Bomba do Poço** → motor com rampa suave (GPIO 25/26/27) + LEDs do poço (GPIO 22).
Failsafe: sem contacto com o servidor durante 15 s o motor desliga. LED azul: fixo = OK; pisca rápido = sem servidor; pisca lento = sem Wi-Fi.

## Teste sem hardware
```
curl -X POST https://SEU.vercel.app/api/command -H "x-control-pin: SEU_PIN" -H "content-type: application/json" -d '{"pump":true}'
curl https://SEU.vercel.app/api/state
```

## Segurança
- Mantenha `CONTROL_PIN` e `DEVICE_KEY` secretos. Sem PIN, o site mostra o 3D mas não comanda o hardware.
- O firmware usa `setInsecure()` (não valida o certificado). Em produção, use `client.setCACert()` com o certificado raiz.
- Controlar um motor remotamente: mantenha a maquete à vista ao ligar a bomba.
