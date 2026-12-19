 
set -euo pipefail
cd "$(dirname "$0")/.."

make -s

./bin/knockd -c config/vaultgate.conf 127.0.0.1 &
KP=$!
trap 'kill "$KP" 2>/dev/null || true' EXIT
sleep 0.6

echo
echo "=== knocking: 10042 10017 10073 10001 (udp, loopback) ==="
./bin/knock 127.0.0.1 10042 10017 10073 10001
sleep 0.5

echo
echo "=== reading the door (tcp/31337) ==="
timeout 3 bash -c 'exec 3<>/dev/tcp/127.0.0.1/31337 && cat <&3' || true

echo
echo "=== demo finished ==="
