APP_PORT=8081 INSTANCE_ID=backend-1 ./backend/build/wishlist_backend > /tmp/b1.log 2>&1 &
APP_PORT=8082 INSTANCE_ID=backend-2 ./backend/build/wishlist_backend > /tmp/b2.log 2>&1 &

echo "=== 1. HTTP -> HTTPS redirect"
curl -s -I http://wishlist.local/ | head -n 1

echo;
echo "=== 2. API health check"
for i in {1..6}; do curl -ks -D- -o/dev/null https://wishlist.local/api/health | grep -i x-inst; done

echo;
echo "=== 3. API health check with invalid certificate"
kill $(lsof -ti :8081)      
for i in {1..4}; do curl -ks -D- -o/dev/null https://wishlist.local/api/items | grep -iE "HTTP/|x-inst"; done
APP_PORT=8081 INSTANCE_ID=backend-1 ./backend/build/wishlist_backend > /tmp/b1.log 2>&1 &

echo; echo "=== 4. /admin without password"
curl -s -I http://wishlist.local/admin/ | head -n 1

echo; echo "=== 5. Rate limit (flood)"
for i in $(seq 1 10); do curl -ks -o /dev/null -w "%{http_code} " https://wishlist.local/api/health; done; echo

echo; echo "=== 6. Virtual hosts"
echo "localhost:";     curl -ks https://localhost/ | head -n 6
echo "second.local:";  curl -ks $S https://second.local/ 

echo; echo "=== 7. Custom 404"
curl -ks -I https://wishlist.local/abacaba | head -n 1


kill $(lsof -ti :8081)  
kill $(lsof -ti :8082)  

