set -e
sudo mkdir -p /etc/nginx/certs
sudo openssl req -x509 -nodes -newkey rsa:2048 -days 365 \
  -keyout /etc/nginx/certs/wishlist.key \
  -out /etc/nginx/certs/wishlist.crt \
  -subj "/CN=localhost" \
  -addext "subjectAltName=DNS:localhost,IP:127.0.0.1"
sudo chmod 600 /etc/nginx/certs/wishlist.key