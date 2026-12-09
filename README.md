## Requirements:
- gcc, OpenSSL (libssl-dev)
- Python 3.10+ with: pip install cryptography "qrcode[pil]" opencv-python

## Activity 1: bankersalgo.c

-   Compile:
            gcc -std=c11 -Wall -Wextra bankersalgo.c -o bankersalgo -lssl -lcrypto

./bankersalgo

TLS server (Terminal 1):
export OSLAND_TOKEN=osland-coursework-2026
export OSLAND_CLIENT_ID=student01
./bankersalgo server 8443 cert.pem key.pem


TLS client (Terminal 2):
export OSLAND_TOKEN=osland-coursework-2026
./bankersalgo client localhost 8443 cert.pem student01 1 1 0 2
./bankersalgo client localhost 8443 cert.pem student01 0 9 9 9
./bankersalgo client localhost 8443 cert.pem wronguser 1 1 0 2
./bankersalgo client localhost 8443 cert.pem student01 99 1 0 2

## Activity 2: summer_ball_gate.py

- python3 summer_ball_gate.py
