## Requirements:
- gcc, OpenSSL (libssl-dev)
- Python 3.10 and above with: pip install cryptography "qrcode[pil]" opencv-python

## Activity 1: bankersalgo.c

-   Compile:
            gcc -std=c11 -Wall -Wextra bankersalgo.c -o bankersalgo -lssl -lcrypto

In local mode: ./bankersalgo

Generate self-signed TLS certificate for localhost:
    openssl req -x509 -newkey rsa:2048 -keyout key.pem -out cert.pem -days 365 -nodes -subj "/CN=localhost" -addext "subjectAltName=DNS:localhost"

TLS server (Terminal 1):
export OSLAND_TOKEN=osland-coursework-2026
export OSLAND_CLIENT_ID=student01
./bankersalgo server 8443 cert.pem key.pem


TLS client (Terminal 2):
export OSLAND_TOKEN=osland-coursework-2026

#valid request
./bankersalgo client localhost 8443 cert.pem student01 1 1 0 2

#unsafe request
./bankersalgo client localhost 8443 cert.pem student01 0 9 9 9

#failed authentication 
./bankersalgo client localhost 8443 cert.pem wronguser 1 1 0 2

#Invalid PID
./bankersalgo client localhost 8443 cert.pem student01 99 1 0 2

## Activity 2: summer_ball_gate.py
- python3 summer_ball_gate.py
